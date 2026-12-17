// brahma version; any difference invalidates previous.bin and the cached lib/pkg dll (forcing a full rebuild of both)
// bump it whenever a change would make either of them stale or incompatible:
//   - layout or meaning of any type visible to lib/pkg files (Brahma_Package, Brahma_Library, the paged/array lists, ...)
//   - signature or behaviour of any function visible to lib/pkg files
//   - the format or meaning of anything stored in previous.bin or brahma_libs_pkgs_previous.bin
//   - how build outputs are produced from the same inputs (flags, defines, generated files)
// changes internal to the build tool that touch none of the above don't need a bump
// major = year (16 bits), minor = month (8 bits), patch = rolls up with every update, resets to 0 when major/minor change (8 bits)
#define BRAHMA_MAKE_VERSION(major, minor, patch) ((uint32_t) (((uint32_t) (major) << 16) | ((uint32_t) (minor) << 8) | (uint32_t) (patch)))
#define BRAHMA_VERSION BRAHMA_MAKE_VERSION(2026, 12, 3)

// =============================================================================================================================
// Warnings
#ifndef BRAHMA_NO_WARNINGS

#ifdef _MSC_VER
    #pragma warning(disable: 4100) // unreferenced formal parameter
    #pragma warning(disable: 5045) // spectre mitigation
    #pragma warning(disable: 4324) // structure was padded due to alignment specifier
    #pragma warning(disable: 4820) // bytes padding added after data member
    #pragma warning(disable: 4127) // conditional expression is constant
    #pragma warning(disable: 4514) // unreferenced inline function has been removed
    #pragma warning(disable: 4710) // function not inlined
    #pragma warning(disable: 4711) // function selected for automatic inline expansion
    #pragma warning(disable: 4464) // relative include path contains '..'
    #pragma warning(disable: 5038) // data member will be initialized after base class
    #pragma warning(disable: 4577) // 'noexcept' used with no exception handling mode specified

    #define BRAHMA_SUPPRESS_WARN \
        __pragma(warning(push, 0))

    #define BRAHMA_UNSUPPRESS_WARN \
        __pragma(warning(pop))
#endif

#ifdef __GNUC__
    #pragma GCC diagnostic error   "-Wall"
    #pragma GCC diagnostic error   "-Wextra"
    #pragma GCC diagnostic error   "-Wshadow"
    #pragma GCC diagnostic error   "-Wconversion"
    #pragma GCC diagnostic error   "-Wdouble-promotion"
    #pragma GCC diagnostic error   "-Wfloat-equal"
    #pragma GCC diagnostic error   "-Wundef"
    #pragma GCC diagnostic error   "-Wswitch-enum"
    #ifndef __cplusplus
        #pragma GCC diagnostic error   "-Wstrict-prototypes"
    #endif
    #pragma GCC diagnostic ignored "-Wunused-parameter"
    #pragma GCC diagnostic ignored "-Wunused-result"
    #pragma GCC diagnostic ignored "-Wuninitialized"
    #pragma GCC diagnostic ignored "-Wsign-conversion"
    #pragma GCC diagnostic ignored "-Wmissing-braces"

    #define BRAHMA_SUPPRESS_WARN \
        _Pragma("GCC diagnostic push")  \
        _Pragma("GCC diagnostic ignored \"-Wall\"") \
        _Pragma("GCC diagnostic ignored \"-Wextra\"") \
        _Pragma("GCC diagnostic ignored \"-Wpedantic\"") \

    #define BRAHMA_UNSUPPRESS_WARN \
        _Pragma("GCC diagnostic pop")
#endif

#if defined(__clang__) && !defined(_MSC_VER) && !defined(__GNUC__)
    #pragma clang diagnostic error   "-Wall"
    #pragma clang diagnostic error   "-Wextra"
    #pragma clang diagnostic error   "-Wshadow"
    #pragma clang diagnostic error   "-Wconversion"
    #pragma clang diagnostic error   "-Wdouble-promotion"
    #pragma clang diagnostic error   "-Wfloat-equal"
    #pragma clang diagnostic error   "-Wundef"
    #pragma clang diagnostic error   "-Wswitch-enum"
    #ifndef __cplusplus
        #pragma clang diagnostic error   "-Wstrict-prototypes"
    #endif
    #pragma clang diagnostic ignored "-Wunused-parameter"
    #pragma clang diagnostic ignored "-Wunused-result"
    #pragma clang diagnostic ignored "-Wuninitialized"
    #pragma clang diagnostic ignored "-Wsign-conversion"
    #pragma clang diagnostic ignored "-Wmissing-braces"

    // could've come from msvc; like when using clangd
    #undef BRAHMA_SUPPRESS_WARN
    #undef BRAHMA_UNSUPPRESS_WARN

    #define BRAHMA_SUPPRESS_WARN \
        _Pragma("clang diagnostic push")  \
        _Pragma("clang diagnostic ignored \"-Weverything\"")

    #define BRAHMA_UNSUPPRESS_WARN \
        _Pragma("clang diagnostic pop")
#endif

#endif//BRAHMA_NO_WARNINGS

// =============================================================================================================================
// Includes / Links
#ifndef BRAHMA_INCLUDES
#define BRAHMA_INCLUDES

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #define VC_EXTRALEAN
    #define NOMINMAX
    #define _CRT_SECURE_NO_WARNINGS
    #pragma comment(lib, "advapi32.lib") // for registry access
#endif

#ifdef __linux__
    #ifndef __cplusplus
        #define _GNU_SOURCE
    #endif
    #define _POSIX_C_SOURCE 200809L
    #define _XOPEN_SOURCE 700
#endif

#ifdef __APPLE__
    #define _DARWIN_C_SOURCE
#endif

BRAHMA_SUPPRESS_WARN
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdarg.h>
#ifdef _WIN32
    #include <windows.h>
    #include <malloc.h>
    #include <intrin.h>
#elif defined(__linux__) || defined(__APPLE__)
    #include <pthread.h>
    #include <stdlib.h>
    #include <dirent.h>
    #include <sys/stat.h>
    #include <unistd.h>
    #include <time.h>
    #include <errno.h>
    #include <sys/types.h>
    #include <sys/wait.h>
    #include <dlfcn.h>
    #include <fcntl.h>
#endif
BRAHMA_UNSUPPRESS_WARN

#endif//BRAHMA_INCLUDES

// =============================================================================================================================
// Main header file.
#ifndef BRAHMA_H
#define BRAHMA_H

#ifdef __cplusplus
extern "C" {
#endif

#ifndef __cplusplus
    #define static_assert _Static_assert

    #if defined(_MSC_VER)
        #define alignas(x) __declspec(align(x))
        #define alignof(x) __alignof(x)
        #define thread_local __declspec(thread)
        #define inline __inline
    #elif defined(__GNUC__) || defined(__clang__)
        #define alignas(x) __attribute__((aligned(x)))
        #define alignof(x) __alignof__(x)
        #define thread_local __thread
        #define inline __inline__
    #else
        #error "Unsupported compiler."
    #endif

    #ifndef bool
        #define bool _Bool
    #endif
    #ifndef true
        #define true ((bool) 1)
    #endif
    #ifndef false
        #define false ((bool) 0)
    #endif
#endif

// the list helpers below are static inline; clang warns about unused ones when this header is compiled as the main file
#if defined(__GNUC__) || defined(__clang__)
    #define BRAHMA_MAYBE_UNUSED __attribute__((unused))
#else
    #define BRAHMA_MAYBE_UNUSED
#endif

// marks the functions that lib/pkg files may call
// the build tool (BRAHMA_EXEC) exports them, and the lib/pkg dll (BRAHMA_LIBS_PKGS) imports them from the running executable
#if defined(BRAHMA_EXEC) && defined(_WIN32)
    #define BRAHMA_API __declspec(dllexport)
#elif defined(BRAHMA_EXEC)
    #define BRAHMA_API __attribute__((visibility("default")))
#elif defined(BRAHMA_LIBS_PKGS) && defined(_WIN32)
    #define BRAHMA_API __declspec(dllimport)
#else
    #define BRAHMA_API
#endif

/**
 * Brahma's linear allocator: nothing is freed until it shuts down. Every allocation is at least 64-byte aligned.
 * Thread-safe (one mutex).
 */
BRAHMA_API void* brahma_push_memory(size_t size, size_t alignment);

#define BRAHMA_PUSH_STRUCT(type) ((type*) brahma_push_memory(sizeof(type), alignof(type)))
#define BRAHMA_PUSH_STRUCT_ARRAY(type, count) ((type*) brahma_push_memory(sizeof(type) * (count), alignof(type)))

/**
 * Declares `Brahma_<convNameSt>_Array_List` (`data`, `count`, `capacity`) and its reserve/append helpers. The capacity starts
 * at 16 and doubles; growing copies into a new allocation and abandons the old one.
 */
#define BRAHMA_DECLARE_ARRAY_LIST(convNameSt, convNameFn, type) \
    typedef struct \
    { \
        type*  data; \
        size_t count; \
        size_t capacity; \
    } Brahma_##convNameSt##_Array_List; \
    BRAHMA_MAYBE_UNUSED static inline void brahma_reserve_##convNameFn##_array_list_capacity(Brahma_##convNameSt##_Array_List* list, size_t requiredCapacity) \
    { \
        if (requiredCapacity <= list->capacity) return; \
        size_t newCapacity = list->capacity ? list->capacity : 16; \
        while (newCapacity < requiredCapacity) newCapacity *= 2; \
        type* newData = BRAHMA_PUSH_STRUCT_ARRAY(type, newCapacity); \
        if (list->data) { memcpy(newData, list->data, sizeof(type) * list->count); } \
        list->data = newData; \
        list->capacity = newCapacity; \
    } \
    BRAHMA_MAYBE_UNUSED static inline void brahma_append_##convNameFn##_to_array_list(Brahma_##convNameSt##_Array_List* list, type item) \
    { \
        brahma_reserve_##convNameFn##_array_list_capacity(list, list->count + 1); \
        memcpy(&(list->data[list->count]), &item, sizeof(type)); \
        list->count++; \
    }

/**
 * Declares `Brahma_<convNameSt>_Paged_List` and its index/reserve/append helpers: a linked list of 64-byte aligned pages of
 * `itemsPerPage` items, so items never move when it grows. Indexing walks the pages from the first.
 */
#define BRAHMA_DECLARE_PAGED_LIST(convNameSt, convNameFn, type, itemsPerPage) \
    typedef struct Brahma_##convNameSt##_Paged_List_Page Brahma_##convNameSt##_Paged_List_Page; \
    struct alignas(64) Brahma_##convNameSt##_Paged_List_Page \
    { \
        Brahma_##convNameSt##_Paged_List_Page* nextPage; \
        type                                   items[itemsPerPage]; \
    }; \
    typedef struct \
    { \
        Brahma_##convNameSt##_Paged_List_Page* firstPage; \
        size_t                                 count; \
        size_t                                 numPages; \
    } Brahma_##convNameSt##_Paged_List; \
    BRAHMA_MAYBE_UNUSED static inline type* brahma_index_##convNameFn##_paged_list(const Brahma_##convNameSt##_Paged_List* list, size_t index) \
    { \
        if (index >= list->count) return NULL; \
        size_t pageIndex = index / itemsPerPage; \
        size_t itemIndex = index % itemsPerPage; \
        Brahma_##convNameSt##_Paged_List_Page* page = list->firstPage; \
        for (size_t i = 0; i < pageIndex; i++) { page = page->nextPage; } \
        return &(page->items[itemIndex]); \
    } \
    BRAHMA_MAYBE_UNUSED static inline void brahma_reserve_##convNameFn##_paged_list_capacity(Brahma_##convNameSt##_Paged_List* list, size_t capacity) \
    { \
        size_t requiredPages = (capacity + itemsPerPage - 1) / itemsPerPage; \
        if (requiredPages <= list->numPages) return; \
        Brahma_##convNameSt##_Paged_List_Page* pageIt = NULL; \
        for (pageIt = list->firstPage; pageIt && pageIt->nextPage; pageIt = pageIt->nextPage) { } \
        size_t pagesToCreate = requiredPages - list->numPages; \
        Brahma_##convNameSt##_Paged_List_Page* createdPages = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_##convNameSt##_Paged_List_Page, pagesToCreate); \
        for (size_t i = 0; i < pagesToCreate; i++) \
        { \
            Brahma_##convNameSt##_Paged_List_Page* newPage = &(createdPages[i]); \
            *(pageIt ? &(pageIt->nextPage) : &(list->firstPage)) = newPage; \
            pageIt = newPage; \
            pageIt->nextPage = NULL; \
        } \
        list->numPages += pagesToCreate; \
    } \
    BRAHMA_MAYBE_UNUSED static inline void brahma_append_##convNameFn##_to_paged_list(Brahma_##convNameSt##_Paged_List* list, type item) \
    { \
        brahma_reserve_##convNameFn##_paged_list_capacity(list, list->count + 1); \
        size_t pageIndex = list->count / itemsPerPage; \
        size_t itemIndex = list->count % itemsPerPage; \
        Brahma_##convNameSt##_Paged_List_Page* page = list->firstPage; \
        for (size_t i = 0; i < pageIndex; i++) { page = page->nextPage; } \
        memcpy(&(page->items[itemIndex]), &item, sizeof(type)); \
        list->count++; \
    }

BRAHMA_DECLARE_ARRAY_LIST(String, string, const char*)
BRAHMA_DECLARE_PAGED_LIST(String, string, const char*, 15)

/**
 * printf into the internal allocator. Formats into a 4 KiB stack buffer first, and formats a second time, straight into the
 * allocation, only if the result doesn't fit.
 */
BRAHMA_API char* brahma_sprintf(const char* format, ...);

typedef struct
{
    const char* key;
    const char* value;
} Brahma_String_KVP;

/**
 * Definitions of a library or a package: key = macro name, value = its replacement text. A value spanning lines needs
 * backslash continuations.
 */
BRAHMA_DECLARE_PAGED_LIST(Definition, definition, Brahma_String_KVP, 7)

/**
 * Files copied next to the output: key = source path, relative to the library's dir; value = destination path, relative to
 * the output dir.
 */
BRAHMA_DECLARE_PAGED_LIST(Files_To_Copy, files_to_copy, Brahma_String_KVP, 7)

enum Brahma_Platforms
{
    BRAHMA_PLATFORM_UNKNOWN,
    BRAHMA_PLATFORM_WINDOWS,
    BRAHMA_PLATFORM_LINUX,
    BRAHMA_PLATFORM_OSX,
    BRAHMA_PLATFORM_ANDROID,
    BRAHMA_PLATFORM_IOS,

    BRAHMA_PLATFORM__COUNT,
};

enum Brahma_Architectures
{
    BRAHMA_ARCHITECTURE_UNKNOWN,
    BRAHMA_ARCHITECTURE_X86,
    BRAHMA_ARCHITECTURE_X64,
    BRAHMA_ARCHITECTURE_ARM32,
    BRAHMA_ARCHITECTURE_ARM64,

    BRAHMA_ARCHITECTURE__COUNT,
};

// used in logs and in the output/intermediate dir names
static const char* BRAHMA_PLATFORM_NAMES[BRAHMA_PLATFORM__COUNT] =
{
    "unknown",
    "windows",
    "linux",
    "osx",
    "android",
    "ios",
};

// used in logs, in the output/intermediate dir names, and in the windows sdk/msvc lib paths
static const char* BRAHMA_ARCHITECTURE_NAMES[BRAHMA_ARCHITECTURE__COUNT] =
{
    "unknown",
    "x86",
    "x64",
    "arm32",
    "arm64",
};

typedef uint8_t Brahma_Platform;     // Brahma_Platforms
typedef uint8_t Brahma_Architecture; // Brahma_Architectures

typedef enum
{
    BRAHMA_PACKAGE_OUTPUT_TYPE_EXECUTABLE,
    BRAHMA_PACKAGE_OUTPUT_TYPE_DYNAMIC_LIBRARY,
    BRAHMA_PACKAGE_OUTPUT_TYPE_STATIC_LIBRARY,
} Brahma_Package_Output_Types;

typedef uint8_t Brahma_Package_Output_Type; // Brahma_Package_Output_Types

/**
 * A primary library of a package, and the type of the output that it is linked into.
 */
typedef struct
{
    const char*                name;
    Brahma_Package_Output_Type outputType;
} Brahma_Primary_Library;

BRAHMA_DECLARE_PAGED_LIST(Primary_Library, primary_library, Brahma_Primary_Library, 3)

/**
 * Package definition.
 *
 * A package is one or more outputs, one per primary library. Each output could be an executable, a dynamic library, or a
 * static library.
 *
 * A package must declare at least one primary library. Every library in the dependency closures of the primary libraries is
 * compiled once, with the package's definitions. Each output is then linked from the object files and the static libraries of
 * its own primary library's closure.
 *
 * `name`, `owningFile`, `platform`, `architecture` and `includeDebugInfo` are filled by BRAHMA_ADD_PACKAGE.
 */
typedef struct
{
    const char*         name;
    const char*         owningFile; // the ._pkg.h that declared this package
    Brahma_Platform     platform;
    Brahma_Architecture architecture;
    bool                includeDebugInfo;

    /**
     * Definitions for every compiled library of the package, in `<Package>PkgDef.h`; part of the incremental quick check.
     */
    Brahma_Definition_Paged_List definitions;

    /**
     * The primary libraries of this package; at least one. Each one is linked into its own output, named `<Package>.<ext>` for the
     * first one and `<Package>-<PrimaryLibrary>.<ext>` for the others. `-run` runs the first one.
     */
    Brahma_Primary_Library_Paged_List primaryLibraries;

    /**
     * If this package fails to be created, for whatever reason, this should be filled with the error message.
     * Otherwise, it should be null. This will fail the build process.
     */
    const char* error;
} Brahma_Package;

BRAHMA_DECLARE_ARRAY_LIST(Package, package, Brahma_Package)

/**
 * Library definition.
 *
 * A library is one directory: `Interface/` holds its headers, on the include path of the library and of its dependents;
 * every `.c`/`.cpp` file under `Internal/` goes into one unity file per language.
 *
 * `name`, `owningFile` and `owningDir` are filled by BRAHMA_ADD_LIBRARY.
 */
typedef struct
{
    const char* name;
    const char* owningFile; // the ._lib.h that declared this library
    const char* owningDir;  // everything under it belongs to this library
    const char* quickSource; // -quick: its one source file, or owningDir for every file directly in it (all internal); else NULL

    /**
     * The libraries that this library depends on for its implementation, as well as its interface (headers).
     */
    Brahma_String_Paged_List interfaceDependencies;

    /**
     * The libraries that this library depends on for its implementation, and not its interface (headers).
     */
    Brahma_String_Paged_List internalDependencies;

    /**
     * Library-level definitions to use for compilation. These definitions will be used when compiling the source files in this
     * library, as well as the source files in the libraries that depend on this library (recursively).
     */
    Brahma_Definition_Paged_List interfaceDefinitions;

    /**
     * Library-level definitions to use for compilation. These definitions will be used when compiling the source files in this
     * library, but not the source files in the libraries that depend on this library.
     */
    Brahma_Definition_Paged_List internalDefinitions;

    /**
     * Files copied next to every output whose closure holds this library, such as prebuilt dynamic libraries or tools.
     * Key: the path relative to the owning directory; value: the destination, relative to the output directory.
     */
    Brahma_Files_To_Copy_Paged_List filesToCopyNextToOutput;

    /**
     * Files to compile into the package. Key: a file path relative to the library's owning directory. Value: the name of the
     * global variable that holds the file, declared to the library and its dependents as
     * `extern const Brahma_Embedded_File <value>;` with `typedef struct { const unsigned char* data; int size; } Brahma_Embedded_File`.
     *
     * The data is 16-byte aligned. An empty file gives `data = 0, size = 0`. A missing file fails the build.
     */
    Brahma_Definition_Paged_List embeddedFiles;

    /**
     * Libraries linked into every output whose closure holds this library. Each entry needs a prefix: `relpath:` (relative to
     * the owning directory) or `abspath:` (copied into the intermediate dir and linked from there), `global:` (passed to the
     * linker by name, e.g. `global:user32.lib`, `global:m`), or `framework:` (apple frameworks, e.g. `framework:Metal`).
     */
    Brahma_String_Paged_List externalDependencies;

    /**
     * If this library fails to be created, for whatever reason, this should be filled with the error message.
     * Otherwise, it should be null. This will fail the build process.
     */
    const char* error;
} Brahma_Library;

BRAHMA_DECLARE_ARRAY_LIST(Library, library, Brahma_Library)

/**
 * Implement a package.
 *
 * Usage:
```
BRAHMA_IMPLEMENT_PACKAGE(packageName)
{
    package->someVariable = "my_package";
}
```
 */
#define BRAHMA_IMPLEMENT_PACKAGE(packageName) \
    void brahma_implement_package_##packageName(Brahma_Package* package)

/**
 * Implement a library.
 *
 * Usage:
```
BRAHMA_IMPLEMENT_LIBRARY(libraryName)
{
    library->someVariable = "my_library";
}
```
 */
#define BRAHMA_IMPLEMENT_LIBRARY(libraryName) \
    void brahma_implement_library_##libraryName(const Brahma_Package* package, Brahma_Library* library)

// =============================================================================================================================
// Library interface
#if defined(BRAHMA_LIBRARY) || defined(BRAHMA_LIBRARY_IMPL) || defined(BRAHMA_EXEC)

typedef void (*Brahma_Log_Delegate)(const char* fmt, va_list args);

typedef enum
{
    BRAHMA_ARGS_FLAG_NONE                =       0,
    BRAHMA_ARGS_FLAG_DEBUG               = 1 <<  0,
    BRAHMA_ARGS_FLAG_OPTIMISED           = 1 <<  1,
    BRAHMA_ARGS_FLAG_SHOW_WARNINGS       = 1 <<  2,
    BRAHMA_ARGS_FLAG_WARNINGS_ARE_ERRORS = 1 <<  3,
    BRAHMA_ARGS_FLAG_RUN                 = 1 <<  4,
    BRAHMA_ARGS_FLAG_SINGLE_THREADED     = 1 <<  5,
    BRAHMA_ARGS_FLAG_REPORT_JOB_TIMINGS  = 1 <<  6,
    BRAHMA_ARGS_FLAG_INCREMENTAL         = 1 <<  7,
} Brahma_Args_Flags_Bits;

typedef uint16_t Brahma_Args_Flags; // Brahma_Args_Flags_Bits

typedef struct
{
    Brahma_Args_Flags   flags;
    Brahma_Platform     platform;
    Brahma_Architecture architecture;
    char*               packageToBuild;
    const char*         quickSource; // -quick: an absolute source file or dir, built alone as an executable named after it

    size_t pkgCount, libCount; // capacities reserved before the create callbacks run

    Brahma_Log_Delegate log;

    void (*createPackages)(Brahma_Platform platform, Brahma_Architecture architecture, bool includeDebugInfo, Brahma_Package_Array_List* packages);
    void (*createLibraries)(Brahma_Library_Array_List* libraries, const Brahma_Package* package);

    char* intermediateOutputDir;
    char* outputDir;

    char* clangdOutputDir; // where .clangd is written; NULL doesn't write it

    // only used with BRAHMA_ARGS_FLAG_RUN
    // the entry point is required for (and only allowed with) dynamic library packages, as `int fn(char** argv, int argc)`
    char*  runEntryPoint;
    char** runArgs;     // forwarded to the program, after its own path as argv[0]
    int    runArgCount;
    int*   outRunExitCode; // optional; receives the program's exit code if it was run
} Brahma_Args;

// whether the key is defined; outValue (optional) receives its value
BRAHMA_API bool brahma_find_in_definitions(const Brahma_Definition_Paged_List* definitions, const char* key, const char** outValue);

// `1`/`true`/`yes`/`on` and `0`/`false`/`no`/`off`; false (outValue untouched) for anything else
BRAHMA_API bool brahma_bool_from_string(const char* str, bool* outValue);

// whether the package defines `key` as `1`/`true` (`0`/`false` gives false); defaultValue and error are optional
// missing key: *defaultValue if given, else false and an error; any other value: *defaultValue if given, else false, and an
// error either way
BRAHMA_API bool brahma_does_package_define_as_true(const Brahma_Package* pkg, const char* key, const bool* defaultValue, const char** error);

// the platform and architecture this code is compiled for
BRAHMA_API Brahma_Platform brahma_current_platform(void);
BRAHMA_API Brahma_Architecture brahma_current_arch(void);

typedef struct Brahma_Dynamic_Library_Impl* Brahma_Dynamic_Library;

// NULL on failure
BRAHMA_API Brahma_Dynamic_Library brahma_load_dynamic_library(const char* path);

// NULL if not found; to call a function, memcpy the result into a function pointer (casting trips some warnings)
BRAHMA_API void* brahma_find_dynamic_library_symbol(Brahma_Dynamic_Library library, const char* name);

BRAHMA_API void brahma_unload_dynamic_library(Brahma_Dynamic_Library library);

// builds the package; false if anything failed (after logging it)
BRAHMA_API bool brahma_execute(Brahma_Args ex);

#endif//defined(BRAHMA_LIBRARY) || defined(BRAHMA_LIBRARY_IMPL) || defined(BRAHMA_EXEC)

// =============================================================================================================================
// Library implementation
#if defined(BRAHMA_LIBRARY_IMPL) || defined(BRAHMA_EXEC)

#define BRAHMA_LOG_PROFILE "\033[35m[PRF]\033[0m " // magenta
#define BRAHMA_LOG_INFO    "\033[34m[INF]\033[0m " // blue
#define BRAHMA_LOG_WARNING "\033[33m[WRN]\033[0m " // yellow
#define BRAHMA_LOG_ERROR   "\033[31m[ERR]\033[0m " // red
#define BRAHMA_LOG_SUCCESS "\033[32m[SCS]\033[0m " // green

// logs the time since the last call; needs `int64_t time, lastTime` in scope
#define PROFILE_SECTION_END(sectionName) \
    do \
    { \
        time = brahma_get_time_monotonic(); \
        brahma_log(BRAHMA_LOG_PROFILE "'" sectionName "': DONE (%.2f ms).\n", (double) (time - lastTime) / 1000000.0); \
        lastTime = time; \
    } while (false)

#define BRAHMA_ARRAY_COUNT(array) (sizeof(array) / sizeof((array)[0]))

// gcc/clang flags for the instruction sets of msvc's /arch:AVX2 (x86-64-v3, minus movbe); the compile and .clangd share them
static const char* const BRAHMA_X86_AVX2_FLAGS[] = { "-mavx2", "-mfma", "-mf16c", "-mbmi", "-mbmi2", "-mlzcnt" };

// gcc/clang warnings for -warnings; the same set as the pragmas at the top of this file
static const char* const BRAHMA_GCC_WARNING_FLAGS[] =
    { "-Wall", "-Wextra", "-Wshadow", "-Wconversion", "-Wdouble-promotion", "-Wfloat-equal", "-Wundef", "-Wswitch-enum" };

bool brahma_find_in_definitions(const Brahma_Definition_Paged_List* definitions, const char* key, const char** outValue)
{
    for (size_t i = 0; i < definitions->count; i++)
    {
        Brahma_String_KVP* kvp = brahma_index_definition_paged_list(definitions, i);
        if (strcmp(kvp->key, key) == 0)
        {
            if (outValue) *outValue = kvp->value;
            return true;
        }
    }

    return false;
}

bool brahma_bool_from_string(const char* str, bool* outValue)
{
    if (!str)
        return false;

    bool isTrue = (!strcmp(str, "1")) || (!strcmp(str, "true")) ||
        (!strcmp(str, "yes")) || (!strcmp(str, "on"));
    bool isFalse = (!strcmp(str, "0")) || (!strcmp(str, "false")) ||
        (!strcmp(str, "no")) || (!strcmp(str, "off"));

    if (isTrue == isFalse) // both true or both false
        return false;

    if (outValue)
        *outValue = isTrue;

    return true;
}

bool brahma_does_package_define_as_true(const Brahma_Package* pkg, const char* key, const bool* defaultValue, const char** error)
{
    if (error)
        *error = NULL;

    if (!pkg || !key || !key[0])
    {
        if (error)
            *error = "invalid values passed to `brahma_does_package_define_as_true`";

        return defaultValue ? *defaultValue : false;
    }

    const char* value = NULL;
    if (!brahma_find_in_definitions(&(pkg->definitions), key, &value))
    {
        if (!defaultValue && error)
            *error = brahma_sprintf("Definition '%s' not found in package '%s'.", key, pkg->name);

        return defaultValue ? *defaultValue : false;
    }

    bool isTrueOr1  = value && (!strcmp(value, "true") || !strcmp(value, "1"));
    bool isFalseOr0 = value && (!strcmp(value, "false") || !strcmp(value, "0"));

    if (!isTrueOr1 && !isFalseOr0)
    {
        if (error)
            *error = brahma_sprintf(
                "Invalid value for definition '%s' in package '%s'. Expected `true`/`1`/`false`/`0`, got '%s'.",
                key, pkg->name, value ? value : "null");

        return defaultValue ? *defaultValue : false;
    }

    return isTrueOr1;
}

Brahma_Platform brahma_current_platform(void)
{
    #if defined(_WIN32)
        return BRAHMA_PLATFORM_WINDOWS;
    #elif defined(__linux__)
        return BRAHMA_PLATFORM_LINUX;
    #elif defined(__APPLE__)
        return BRAHMA_PLATFORM_OSX;
    #else
        #error "Unsupported platform."
    #endif
}

Brahma_Architecture brahma_current_arch(void)
{
    #if defined(_M_IX86) || defined(__i386__)
        return BRAHMA_ARCHITECTURE_X86;
    #elif defined(_M_X64) || defined(__x86_64__)
        return BRAHMA_ARCHITECTURE_X64;
    #elif defined(_M_ARM) || defined(__arm__)
        return BRAHMA_ARCHITECTURE_ARM32;
    #elif defined(_M_ARM64) || defined(__aarch64__)
        return BRAHMA_ARCHITECTURE_ARM64;
    #else
        #error "Unsupported architecture."
    #endif
}

Brahma_Dynamic_Library brahma_load_dynamic_library(const char* path)
{
    #if defined(_WIN32)
        return (Brahma_Dynamic_Library) LoadLibraryA(path);
    #elif defined(__linux__) || defined(__APPLE__)
        return (Brahma_Dynamic_Library) dlopen(path, RTLD_NOW | RTLD_LOCAL);
    #endif
}

void* brahma_find_dynamic_library_symbol(Brahma_Dynamic_Library library, const char* name)
{
    if (!library)
        return NULL;

    #if defined(_WIN32)
        FARPROC proc = GetProcAddress((HMODULE) library, name);

        // function to data pointer, without the cast warnings
        void* symbol = NULL;
        static_assert(sizeof(symbol) == sizeof(proc), "function and data pointers must be the same size");
        memcpy(&symbol, &proc, sizeof(symbol));
        return symbol;
    #elif defined(__linux__) || defined(__APPLE__)
        return dlsym((void*) library, name);
    #endif
}

void brahma_unload_dynamic_library(Brahma_Dynamic_Library library)
{
    if (!library)
        return;

    #if defined(_WIN32)
        FreeLibrary((HMODULE) library);
    #elif defined(__linux__) || defined(__APPLE__)
        dlclose((void*) library);
    #endif
}

// get a monotonic time in nanoseconds, from an unspecified starting point; only meaningful as a difference between two calls
int64_t brahma_get_time_monotonic(void);

void brahma_initialise_internal_allocator(void);

typedef struct
{
    size_t totalAllocated;
    size_t totalUsed;
    size_t totalUnused;
    size_t totalWasted; // because of fragmentation, page sizing, alignment, etc.
} Brahma_Memory_Usage_Report;

Brahma_Memory_Usage_Report brahma_shutdown_internal_allocator(void);

// NULL if not set
char* brahma_get_env_var(const char* name);

// a copy of the path with forward slashes only and no trailing slash
char* brahma_clean_dir(const char* path);

bool brahma_dir_exists(const char* path);

// creates every missing directory of the path; writes into `path` while it runs, so it must be mutable
bool brahma_ensure_dir(char* path);

// creates the destination's directory if it's missing; keeps the permission bits on linux/macos
bool brahma_copy_file(const char* srcPath, const char* dstPath);

// read a whole file into the internal allocator; outContents is NULL for an empty file; false if it can't be read
bool brahma_read_file(const char* path, const uint8_t** outContents, size_t* outSize);

// read up to maxSize bytes from the start of a file into the internal allocator; outContents is NULL if nothing was read
bool brahma_read_file_prefix(const char* path, size_t maxSize, const uint8_t** outContents, size_t* outSize);

// size and last modification time (platform-native units) of a file; false if it can't be queried
bool brahma_get_file_info(const char* path, uint64_t* outSize, uint64_t* outModificationTime);

// rename srcPath to dstPath, replacing dstPath if it exists
bool brahma_replace_file(const char* srcPath, const char* dstPath);

// whether the path ends with the extension (including the dot), case-insensitive
bool brahma_path_has_extension(const char* path, const char* extension);

// returning false stops the iteration; clearing *exploreCurrentDirectory skips a directory's children
typedef bool (*Brahma_Directory_Visitor_Delegate)(void* payload, const char* path, bool isDirectory, bool* exploreCurrentDirectory);

// paths given to the visitor use forward slashes
void brahma_iterate_directory(const char* path, bool recursive, void* visitorPayload, Brahma_Directory_Visitor_Delegate visitor);

// -1 if not found
int brahma_find_package_by_name(const Brahma_Package_Array_List* packages, const char* name);

// -1 if not found
int brahma_find_library_by_name(const Brahma_Library_Array_List* libraries, const char* name);

typedef struct Brahma_Process_Impl* Brahma_Process;

// stdout and stderr go to one pipe; NULL if the process can't be started
Brahma_Process brahma_start_process(Brahma_String_Array_List args, const char* workingDir);

// returns the exit code; outStdOut (optional) receives everything the process wrote, null-terminated
int brahma_wait_for_process(Brahma_Process process, char** outStdOut);

// windows: finds the newest msvc toolchain (vswhere) and windows sdk (registry) for `architecture`; reuses the result cached in
// `cachePath` while its directories (and cl.exe) still exist, otherwise looks them up again and rewrites the cache; the sdk ones
// are NULL if there is no sdk; false (after logging) if there is no toolchain
bool brahma_find_windows_toolchain(
    Brahma_Architecture architecture,
    const char* cachePath,
    const char** outToolchainPath,
    const char** outBinPath,
    const char** outKitPath,
    const char** outKitVersion);

BRAHMA_DECLARE_ARRAY_LIST(Library_Idx, library_idx, uint16_t)

// a range of indices into a shared list
typedef struct { uint16_t start, count; } Brahma_Data_Chunk;

// the libraries on the path from the root to the library being visited; a library already on it is a cycle
typedef struct Brahma_Library_Dep_Path Brahma_Library_Dep_Path;
struct Brahma_Library_Dep_Path
{
    const Brahma_Library_Dep_Path* parent;
    const Brahma_Library*          library;
};

// appends the library's dependencies, recursively and dependencies first, to allLibDeps; an index already at or after
// firstLibDepIdx isn't added again; `path` is NULL for the root
bool brahma_append_all_library_deps(
    const Brahma_Library_Array_List* allLibs,
    const Brahma_Library* library,
    Brahma_Library_Idx_Array_List* allLibDeps,
    size_t firstLibDepIdx,
    bool ignoreInternalDeps,
    bool ignoreInternalDepsOfInternalDeps,
    char** error,
    const Brahma_Library_Dep_Path* path);

#if defined(_MSC_VER)
    #define BRAHMA_TRAP() __debugbreak()
#elif defined(__GNUC__) || defined(__clang__)
    #define BRAHMA_TRAP() __builtin_trap()
#endif

// non-recursive mutex
typedef struct
{
    #if defined(_WIN32)
        SRWLOCK lock;
    #elif defined(__linux__) || defined(__APPLE__)
        pthread_mutex_t lock;
    #endif
} Brahma_Mutex;

void brahma_create_mutex(Brahma_Mutex* mutex);
void brahma_destroy_mutex(Brahma_Mutex* mutex);
void brahma_lock_mutex(Brahma_Mutex* mutex);
void brahma_unlock_mutex(Brahma_Mutex* mutex);

typedef struct
{
    #if defined(_WIN32)
        CONDITION_VARIABLE cv;
    #elif defined(__linux__) || defined(__APPLE__)
        pthread_cond_t cv;
    #endif
} Brahma_Condition_Variable;

void brahma_create_condition_variable(Brahma_Condition_Variable* cv);
void brahma_destroy_condition_variable(Brahma_Condition_Variable* cv);

// the mutex must be locked; it's unlocked while sleeping, and locked again before returning; can wake up spuriously
void brahma_sleep_on_condition_variable(Brahma_Condition_Variable* cv, Brahma_Mutex* mutex);
void brahma_wake_one_on_condition_variable(Brahma_Condition_Variable* cv);
void brahma_wake_all_on_condition_variable(Brahma_Condition_Variable* cv);

// number of logical cores available to this process
uint32_t brahma_get_logical_core_count(void);

// initialise the internal logger; `brahma_log` forwards to the delegate after this
void brahma_initialise_internal_logger(Brahma_Log_Delegate delegate);

void brahma_shutdown_internal_logger(void);

// thread-safe logging; each call is atomic
void brahma_log(const char* fmt, ...);

// handle to a queued job (or a combination of jobs); zero is invalid
typedef struct { uint64_t value; } Brahma_Job_Handle;

typedef struct
{
    bool singleThreaded;   // run every job inline, when it's queued
    bool reportJobTimings; // log the time taken by every job, after it's done running
} Brahma_Job_System_Args;

// starts (logical cores - 1) worker threads
void brahma_initialise_job_system(Brahma_Job_System_Args args);

// runs every job still queued, then joins all workers
void brahma_shutdown_job_system(void);

typedef void (*Brahma_Job_Fn_Delegate)(void* data);

// main thread only; copies `size` bytes of `data`; the job runs after `dependency` completes; `name` is not copied
Brahma_Job_Handle brahma_queue_job(Brahma_Job_Fn_Delegate fn, const char* name, const void* data, size_t size, Brahma_Job_Handle dependency);

// main thread only; the combined handle completes when all of the handles complete
Brahma_Job_Handle brahma_combine_job_handles(const Brahma_Job_Handle* handles, size_t count);

// main thread only; runs ready jobs while waiting
void brahma_wait_for_jobs(Brahma_Job_Handle handle);

// declares `brahma_queue_<fnName>_job`, so it can be used before the BRAHMA_IMPL_JOB that defines it
#define BRAHMA_DECLARE_JOB(fnName, strct) \
    static inline Brahma_Job_Handle brahma_queue_##fnName##_job(const strct* data, Brahma_Job_Handle dependency);

// the body following this macro is the body of `brahma_execute_<fnName>_job`
#define BRAHMA_IMPL_JOB(fnName, strct) \
    void brahma_execute_##fnName##_job(const strct* data); \
    static void brahma_execute_wrapped_##fnName##_job(void* rawData) \
    { \
        brahma_execute_##fnName##_job((const strct*) rawData); \
    } \
    static inline Brahma_Job_Handle brahma_queue_##fnName##_job(const strct* data, Brahma_Job_Handle dependency) \
    { \
        return brahma_queue_job(brahma_execute_wrapped_##fnName##_job, #fnName, data, sizeof(strct), dependency); \
    } \
    void brahma_execute_##fnName##_job(const strct* data)

// a file copied next to the output, as recorded in previous.bin
typedef struct
{
    const char*    srcPath;          // absolute
    const char*    dstPath;          // relative to the output dir
    const uint8_t* prefix;           // the first BRAHMA_COPIED_FILE_PREFIX_SIZE bytes, or the whole file if it's smaller
    size_t         prefixSize;
    uint64_t       size;
    uint64_t       modificationTime; // platform-native units
    bool           success;          // copied, or already up to date
    bool           copied;           // false: skipped, unchanged since the previous run
    bool           recorded;         // the fields above describe the file; written to previous.bin
} Brahma_Copied_File;

// an embedded file, as recorded in previous.bin
typedef struct
{
    const uint8_t* prefix;           // the first BRAHMA_COPIED_FILE_PREFIX_SIZE bytes (or all) of the file
    size_t         prefixSize;
    uint64_t       size;
    uint64_t       modificationTime; // platform-native units
    bool           success;          // generated, or up to date
    bool           changed;          // the previous run has no record of this library + variable, or its path, size, time or prefix differ
    bool           recorded;         // snapshotted (size, time, prefix) and successful
} Brahma_Embedded_File_Result;

typedef struct
{
    const char*                         path;
    const char*                         packageName;
    const Brahma_Definition_Paged_List* definitions;
    bool*                               success;
} Brahma_Write_Package_Definitions_Job;

// writes <package>PkgDef.h
BRAHMA_DECLARE_JOB(write_package_definitions, Brahma_Write_Package_Definitions_Job)

typedef struct
{
    const char* relPath;          // relative to the library's owning dir
    uint64_t    size;
    uint64_t    modificationTime; // platform-native units
} Brahma_File_Snapshot;

BRAHMA_DECLARE_ARRAY_LIST(File_Snapshot, file_snapshot, Brahma_File_Snapshot)

typedef struct
{
    const char*                     interfacePath;      // NULL if the library has no Interface dir
    Brahma_File_Snapshot_Array_List files;              // Interface/ files first, then Internal/, in walk order
    size_t                          interfaceFileCount;
    Brahma_String_Array_List        cFiles;             // Internal/**.c, in walk order
    Brahma_String_Array_List        cxxFiles;           // Internal/**.cpp, in walk order
    bool                            success;            // false if a file couldn't be read
} Brahma_Library_Scan;

// the libraries being built and their dependencies; read-only once built on the main thread, and shared by every job that
// works on one library (it carries a libIdx into this) or on all of them; scans[i] is written by library i's scan job, and
// read only by jobs that depend on it
typedef struct
{
    const Brahma_Library*      libs;
    size_t                     libCount;
    const uint16_t*            interfaceDeps;      // library indices, dependencies first
    const Brahma_Data_Chunk*   interfaceDepChunks; // per library, into interfaceDeps
    const uint16_t*            allDeps;            // interface + internal, dependencies first
    const Brahma_Data_Chunk*   allDepChunks;       // per library, into allDeps
    const Brahma_Library_Scan* scans;              // per library
} Brahma_Library_Graph;

typedef struct
{
    const char*                 intermediateDir;
    const char*                 packageDefinitionsPath;
    const Brahma_Library_Graph* graph;
    uint16_t                    libIdx;
    bool*                       success;
} Brahma_Write_Library_Definitions_Job;

// writes a library's interface and internal definitions headers
BRAHMA_DECLARE_JOB(write_library_definitions, Brahma_Write_Library_Definitions_Job)

typedef struct
{
    const char*                 clangdOutputDir;
    const char*                 intermediateDir;
    const Brahma_Library_Graph* graph;           // reads every scan's interfacePath
    Brahma_Platform             platform;
    bool*                       success;
} Brahma_Write_Clangd_Job;

// writes .clangd
BRAHMA_DECLARE_JOB(write_clangd, Brahma_Write_Clangd_Job)

typedef struct
{
    const char* cPath;   // NULL: no C unity file (no .c files and no embedded files)
    const char* cxxPath; // NULL: no C++ unity file
    bool        success;
} Brahma_Unity_Files;

typedef struct
{
    const char*                intermediateDir;
    const Brahma_Library*      lib;
    const Brahma_Library_Scan* scan;   // the library's own; read after its scan job
    Brahma_Unity_Files*        result;
} Brahma_Write_Unity_Files_Job;

// writes <Lib>Unity.c (the Internal/ .c files, then the embedded files' definitions) and <Lib>Unity.cpp
BRAHMA_DECLARE_JOB(write_unity_files, Brahma_Write_Unity_Files_Job)

typedef struct
{
    Brahma_Library_Scan* scan;
    size_t               owningDirLength;
    bool                 isInternal;
    const char*          onlySource; // NULL: every internal .c/.cpp file is a source
} Brahma_Scan_Library_Visitor_Payload;

// directory visitor for scan_library; stats every file (size, modification time), and lists the Internal/ c and c++ sources
bool brahma_scan_library_visitor(void* rawPayload, const char* path, bool isDirectory, bool* exploreCurrentDirectory);

typedef struct
{
    const Brahma_Library* lib;
    Brahma_Library_Scan*  scan;
} Brahma_Scan_Library_Job;

// stats every file under a library's Interface/ and Internal/
BRAHMA_DECLARE_JOB(scan_library, Brahma_Scan_Library_Job)

typedef enum
{
    BRAHMA_COMPILE_UNIT_KIND_C,
    BRAHMA_COMPILE_UNIT_KIND_CXX,
} Brahma_Compile_Unit_Kinds;

typedef uint8_t Brahma_Compile_Unit_Kind;

typedef struct
{
    const char*              objectPath;
    Brahma_Data_Chunk        args;       // into the list of all compile args
    Brahma_Process           process;    // NULL if skipped, or if it couldn't be started
    uint16_t                 libIdx;
    Brahma_Compile_Unit_Kind kind;
    bool                     rebuilt;    // false: skipped, its inputs match the previous successful compile
    bool                     succeeded;  // compiled now with exit code 0, or skipped
} Brahma_Compile_Unit;

BRAHMA_DECLARE_ARRAY_LIST(Compile_Unit, compile_unit, Brahma_Compile_Unit)

// appends the unit and its args, and starts the compiler if it's to be rebuilt
void brahma_add_compile_unit(
    Brahma_Compile_Unit_Array_List* units,
    Brahma_String_Array_List* allArgs,
    const Brahma_String_Array_List* args,
    const char* objectPath,
    uint16_t libIdx,
    Brahma_Compile_Unit_Kind kind,
    bool rebuild);

// one per primary library of the package, in the package's order
typedef struct
{
    uint16_t                   primaryLibIdx;
    Brahma_Package_Output_Type type;
    const bool*                closure;       // per library: whether it's in this output's closure
    const char*                path;          // set when the link args are built
    Brahma_String_Array_List   linkArgs;
    Brahma_Process             linkProcess;
    bool                       linkSkipped;   // its inputs match the previous successful link
    bool                       linkSucceeded;
} Brahma_Output;

typedef struct
{
    const char* path;             // absolute
    uint64_t    size;
    uint64_t    modificationTime; // platform-native units
    bool        exists;
} Brahma_External_Dep_Stat;

BRAHMA_DECLARE_ARRAY_LIST(External_Dep_Stat, external_dep_stat, Brahma_External_Dep_Stat)

// previous.bin: a header, then flat arrays of fixed-size records, each starting at an 8-byte aligned offset; little-endian
// records refer to each other by index, or by a range of indices; strings and file contents live in the text dumps, behind views
// layout: header, packageDefinitions, packageViews, packageTextDump, views, definitions, files, externalDeps, copiedFiles,
// embeddedFiles, libraries, compileUnits, links, textDump; the header + the package arrays are the prefix the quick check reads

#define BRAHMA_PREVIOUS_RUN_MAGIC          0x56505242u // "BRPV"
#define BRAHMA_PREVIOUS_RUN_FORMAT_VERSION 5u
#define BRAHMA_COPIED_FILE_PREFIX_SIZE     ((size_t) 4 * 1024 * 1024)
#define BRAHMA_ARGS_FLAGS_AFFECTING_OUTPUT \
    (BRAHMA_ARGS_FLAG_DEBUG | BRAHMA_ARGS_FLAG_OPTIMISED | BRAHMA_ARGS_FLAG_SHOW_WARNINGS | BRAHMA_ARGS_FLAG_WARNINGS_ARE_ERRORS)

typedef struct { uint32_t first, count; }           Brahma_Previous_Run_Range;
typedef struct { uint32_t offset, count; }          Brahma_Previous_Run_Array;      // file offset, element count
typedef struct { uint32_t offset, length; }         Brahma_Previous_Run_View;       // into a text dump
typedef struct { uint32_t keyView, valueView; }     Brahma_Previous_Run_Definition; // into views

typedef struct
{
    uint32_t pathView, reserved;      // into views; path relative to the owning dir; reserved is 0
    uint64_t size, modificationTime;  // platform-native time units
} Brahma_Previous_Run_File;

typedef struct
{
    uint32_t pathView, reserved;      // into views; absolute path; reserved is 0
    uint64_t size, modificationTime;  // platform-native time units
} Brahma_Previous_Run_External_Dep;

typedef struct
{
    uint32_t sourceView, destinationView; // into views; absolute source path, destination relative to the output dir
    uint32_t prefixView, reserved;        // into views; the first BRAHMA_COPIED_FILE_PREFIX_SIZE bytes (or all) of the file; reserved is 0
    uint64_t size, modificationTime;      // platform-native time units
} Brahma_Previous_Run_Copied_File;

typedef struct
{
    uint32_t pathView, variableView;  // into views; path relative to the owning dir
    uint32_t prefixView, reserved;    // into views; the first BRAHMA_COPIED_FILE_PREFIX_SIZE bytes (or all) of the file; reserved is 0
    uint64_t size, modificationTime;  // platform-native time units
} Brahma_Previous_Run_Embedded_File;

typedef struct
{
    uint32_t                  nameView, owningDirView;
    Brahma_Previous_Run_Range interfaceDefinitions, internalDefinitions; // into definitions
    Brahma_Previous_Run_Range allDeps, interfaceDeps;                    // into views (library names)
    Brahma_Previous_Run_Range files;                                     // into files; Interface/ files first
    uint32_t                  interfaceFileCount;
    Brahma_Previous_Run_Range embeddedFiles;                             // into embeddedFiles; recorded entries only
} Brahma_Previous_Run_Library;

typedef struct
{
    uint32_t                  libraryIndex, kind, objectPathView; // kind: Brahma_Compile_Unit_Kind
    Brahma_Previous_Run_Range args; // into views
    uint32_t                  succeeded;
} Brahma_Previous_Run_Compile_Unit;

// one per output, in the order of the package's primary libraries
typedef struct
{
    Brahma_Previous_Run_Range args; // into views
    uint32_t                  succeeded;
} Brahma_Previous_Run_Link;

typedef struct
{
    uint32_t                  magic, formatVersion, brahmaVersion;
    uint16_t                  flags; uint8_t platform, architecture;
    uint32_t                  packageNameView;                                   // into packageViews
    Brahma_Previous_Run_Array packageDefinitions, packageViews, packageTextDump; // the prefix, right after the header
    Brahma_Previous_Run_Array links;
    uint32_t                  reserved;                                          // 0
    Brahma_Previous_Run_Array views, definitions, files, externalDeps, copiedFiles, embeddedFiles, libraries, compileUnits, textDump;
} Brahma_Previous_Run_Header;

static_assert(sizeof(Brahma_Previous_Run_View)          ==   8, "previous.bin record layout");
static_assert(sizeof(Brahma_Previous_Run_Definition)    ==   8, "previous.bin record layout");
static_assert(sizeof(Brahma_Previous_Run_File)          ==  24, "previous.bin record layout");
static_assert(sizeof(Brahma_Previous_Run_External_Dep)  ==  24, "previous.bin record layout");
static_assert(sizeof(Brahma_Previous_Run_Copied_File)   ==  32, "previous.bin record layout");
static_assert(sizeof(Brahma_Previous_Run_Embedded_File) ==  32, "previous.bin record layout");
static_assert(sizeof(Brahma_Previous_Run_Library)       ==  60, "previous.bin record layout");
static_assert(sizeof(Brahma_Previous_Run_Compile_Unit)  ==  24, "previous.bin record layout");
static_assert(sizeof(Brahma_Previous_Run_Link)          ==  12, "previous.bin record layout");
static_assert(sizeof(Brahma_Previous_Run_Header)        == 128, "previous.bin record layout");

typedef struct
{
    Brahma_Previous_Run_View* views;   // NULL while counting
    const void**              sources; // NULL while counting
    size_t                    viewCount;
    uint64_t                  size;
} Brahma_Previous_Run_Text;

// the same pass runs twice: once to count (record arrays are NULL), once to fill
typedef struct
{
    Brahma_Previous_Run_Header        header;
    Brahma_Previous_Run_Text          packageText;
    Brahma_Previous_Run_Text          text;
    Brahma_Previous_Run_Definition*   packageDefinitions;
    Brahma_Previous_Run_Definition*   definitions;
    Brahma_Previous_Run_File*         files;
    Brahma_Previous_Run_External_Dep* externalDeps;
    Brahma_Previous_Run_Copied_File*   copiedFiles;
    Brahma_Previous_Run_Embedded_File* embeddedFiles;
    Brahma_Previous_Run_Library*       libraries;
    Brahma_Previous_Run_Compile_Unit*  compileUnits;
    Brahma_Previous_Run_Link*          links;
    size_t                             packageDefinitionCount, definitionCount, fileCount, externalDepCount, copiedFileCount, embeddedFileCount;
    size_t                             libraryCount, compileUnitCount, linkCount;
} Brahma_Previous_Run_Writer;

// appends a view of `length` bytes at `source`; only counts while the arrays are NULL
uint32_t brahma_add_previous_run_view(Brahma_Previous_Run_Text* text, const void* source, size_t length);

// appends a view of a null-terminated string
uint32_t brahma_add_previous_run_string(Brahma_Previous_Run_Text* text, const char* str);

// appends the definitions as records; returns their range
Brahma_Previous_Run_Range brahma_add_previous_run_definitions(Brahma_Previous_Run_Writer* writer, const Brahma_Definition_Paged_List* definitions);

// appends the names of the chunk's libraries as views; returns their range
Brahma_Previous_Run_Range brahma_add_previous_run_library_names(
    Brahma_Previous_Run_Writer* writer,
    const Brahma_Library* libs,
    const uint16_t* deps,
    Brahma_Data_Chunk chunk);

typedef struct
{
    const char*                         path;               // <intermediateDir>/previous.bin, written via previous.bin.tmp
    Brahma_Args_Flags                   flags;
    Brahma_Platform                     platform;
    Brahma_Architecture                 architecture;
    const char*                         packageName;
    const Brahma_Definition_Paged_List* packageDefinitions;
    const Brahma_Library_Graph*         graph;
    const Brahma_Compile_Unit*          compileUnits;
    size_t                              compileUnitCount;
    const char* const*                  compileArgs;        // indexed by the compile units' args chunks
    const Brahma_Output*                outputs;            // NULL if the links weren't reached
    size_t                              outputCount;
    const Brahma_External_Dep_Stat*     externalDeps;
    size_t                              externalDepCount;
    const Brahma_Copied_File*           copiedFiles;
    size_t                              copiedFileCount;
    const Brahma_Embedded_File_Result*  embeddedFiles;      // per library, then per entry
} Brahma_Write_Previous_Job;

// appends every record of this run; write_previous calls it twice, to count and then to fill
void brahma_add_previous_run(Brahma_Previous_Run_Writer* writer, const Brahma_Write_Previous_Job* data);

// places an array at the next 8-byte aligned offset, and grows the file size past it
Brahma_Previous_Run_Array brahma_place_previous_run_array(uint64_t* fileSize, size_t count, size_t recordSize);

// pads with zeroes up to `offset`, then writes the bytes
bool brahma_write_previous_run_bytes(FILE* file, uint64_t* position, uint32_t offset, const void* bytes, size_t size);

// pads with zeroes up to `offset`, then writes every view's bytes in order
bool brahma_write_previous_run_text(FILE* file, uint64_t* position, uint32_t offset, const Brahma_Previous_Run_Text* text);

// records this run in previous.bin (written to previous.bin.tmp, then renamed)
BRAHMA_DECLARE_JOB(write_previous, Brahma_Write_Previous_Job)

// the previous run, as read from previous.bin; pointers into the buffer read by read_previous
typedef struct
{
    bool                                    valid;  // false: no history (full rebuild, missing file, failed quick or detailed check)
    Brahma_Previous_Run_Header              header; // read by the quick check
    const char*                             textDump;
    const Brahma_Previous_Run_View*         views;
    const Brahma_Previous_Run_Definition*   definitions;
    const Brahma_Previous_Run_File*         files;
    const Brahma_Previous_Run_External_Dep* externalDeps;
    const Brahma_Previous_Run_Copied_File*  copiedFiles;
    const Brahma_Previous_Run_Embedded_File* embeddedFiles;
    const Brahma_Previous_Run_Library*      libraries;
    const Brahma_Previous_Run_Compile_Unit* compileUnits;
    const Brahma_Previous_Run_Link*         links;
} Brahma_Previous_Run;

// whether the array is 8-byte aligned, after the header, and inside the file
bool brahma_previous_run_array_fits(Brahma_Previous_Run_Array array, size_t recordSize, uint64_t fileSize);

// whether the range lies within `count` elements
bool brahma_previous_run_range_fits(Brahma_Previous_Run_Range range, uint32_t count);

// whether the view's bytes in `text` equal `bytes`
bool brahma_previous_run_text_equals(const char* text, Brahma_Previous_Run_View view, const void* bytes, size_t length);

// whether the previous run's view equals the null-terminated string
bool brahma_previous_run_string_equals(const Brahma_Previous_Run* previous, uint32_t viewIdx, const char* str);

// main thread; reads the header and the package prefix, and sets `valid` if they match this run
void brahma_quick_check_previous_run(
    Brahma_Previous_Run* previous,
    const char* path,
    Brahma_Args_Flags flags,
    Brahma_Platform platform,
    Brahma_Architecture architecture,
    const char* packageName,
    const Brahma_Definition_Paged_List* packageDefinitions);

typedef struct
{
    const char*          path;
    Brahma_Previous_Run* previous; // header already read by the quick check
} Brahma_Read_Previous_Job;

// reads and validates all of previous.bin, after the quick check passed
BRAHMA_DECLARE_JOB(read_previous, Brahma_Read_Previous_Job)

typedef struct
{
    const char*                libOwningDir;
    const char*                outputDir;
    Brahma_String_KVP          fileToCopy;
    const Brahma_Previous_Run* previous;
    Brahma_Copied_File*        result;
} Brahma_Copy_File_Job;

// copies one file next to the output, unless the previous run copied the same file (size, modification time, prefix)
BRAHMA_DECLARE_JOB(copy_file, Brahma_Copy_File_Job)

typedef struct
{
    const char*     path;
    const uint8_t** outContents; // NULL for an empty file
    size_t*         outSize;
    bool*           outRead;     // false if the file can't be read
} Brahma_Read_File_Job;

// reads a whole file into the internal allocator
BRAHMA_DECLARE_JOB(read_file, Brahma_Read_File_Job)

typedef struct
{
    const Brahma_Library*        lib;
    const char*                  intermediateDir;
    Brahma_String_KVP            entry;           // key: path relative to the library's owning dir, value: variable name
    const Brahma_Previous_Run*   previous;
    Brahma_Embedded_File_Result* result;
} Brahma_Embed_File_Job;

// writes `text`, `bytes` as hex lines, then `textAfterBytes` to `path` through `path.tmp`
bool brahma_write_embedded_file_text(const char* path, const char* text, const uint8_t* bytes, size_t byteCount, const char* textAfterBytes);

// writes <Lib>EmbeddedFile_<Var>.h/.c for one embedded file, unless the previous run recorded the same file (path, size,
// modification time, prefix) and both are still there
BRAHMA_DECLARE_JOB(embed_file, Brahma_Embed_File_Job)

typedef struct
{
    uint32_t previousIndex;               // into the previous run's libraries; UINT32_MAX if it's not there (or no history)
    bool     recordChanged;               // owning dir, internal definitions or the full dependency list differ (InternalLibDefinitions.h inputs)
    bool     interfaceDefinitionsChanged; // interface definitions or the interface dependency list differ (InterfaceLibDefinitions.h inputs)
    bool     interfaceChanged;            // a file under Interface/ was added, removed, or differs
    bool     internalChanged;             // a file under Internal/ was added, removed, or differs
    bool     embeddedFilesChanged;        // an embedded file's path, size, time or prefix differs; C unit only
} Brahma_Library_Changes;

// whether the definitions in the range equal the list, in order
bool brahma_previous_run_definitions_equal(
    const Brahma_Previous_Run* previous,
    Brahma_Previous_Run_Range range,
    const Brahma_Definition_Paged_List* definitions);

// whether the library names in the range equal the chunk's libraries, in order
bool brahma_previous_run_library_names_equal(
    const Brahma_Previous_Run* previous,
    Brahma_Previous_Run_Range range,
    const Brahma_Library* libs,
    const uint16_t* deps,
    Brahma_Data_Chunk chunk);

// whether the file records from `firstFile` equal the snapshots (paths, sizes and modification times), in order
bool brahma_previous_run_files_equal(const Brahma_Previous_Run* previous, uint32_t firstFile, size_t count, const Brahma_File_Snapshot* snapshots);

typedef struct
{
    const Brahma_Library_Graph*        graph;         // reads the library's own scan
    uint16_t                           libIdx;
    const Brahma_Previous_Run*         previous;
    const Brahma_Embedded_File_Result* embeddedFiles; // the library's own, one per embeddedFiles entry
    Brahma_Library_Changes*            changes;       // the library's own element
} Brahma_Compare_Library_Job;

// compares a library's definitions, dependency lists and files with the previous run; runs after the library's scan, its
// embedded files and read_previous; without history, everything counts as changed
BRAHMA_DECLARE_JOB(compare_library, Brahma_Compare_Library_Job)

// main thread, after every compare_library; whether a unit has no usable record, or its inputs, command or object changed
bool brahma_compile_unit_needs_rebuild(
    const Brahma_Previous_Run* previous,
    const Brahma_Library_Graph* graph,
    const Brahma_Library_Changes* libChanges,
    uint16_t libIdx,
    Brahma_Compile_Unit_Kind kind,
    const Brahma_String_Array_List* args,
    const char* objectPath);

// main thread, after read_previous; whether the dep exists with the size and modification time the previous run recorded
bool brahma_external_dep_unchanged(const Brahma_Previous_Run* previous, const Brahma_External_Dep_Stat* dep);

// main thread; whether anything the output's link consumes differs from its previous successful link
bool brahma_link_needs_rebuild(
    const Brahma_Previous_Run* previous,
    size_t outputIdx,
    bool anyUnitRebuilt,
    const Brahma_String_Array_List* linkArgs,
    const Brahma_External_Dep_Stat* externalDeps,
    size_t externalDepCount,
    const char* output);

// -quick's library, filled by brahma_execute, which gives this as createLibraries
static Brahma_Library brahma_quick_library;
static void brahma_quick_create_libraries(Brahma_Library_Array_List* libraries, const Brahma_Package* package)
{
    (void) package;
    brahma_append_library_to_array_list(libraries, brahma_quick_library);
}

bool brahma_execute(Brahma_Args ex)
{
    if (!ex.log)
        return false;

    brahma_initialise_internal_logger(ex.log);

    if (!ex.quickSource && (!ex.createLibraries || !ex.outputDir || !ex.outputDir[0]))
    {
        brahma_log(BRAHMA_LOG_ERROR "Invalid arguments passed to brahma_execute.\n");
        brahma_shutdown_internal_logger();
        return false;
    }

    if (!ex.platform)
    {
        ex.platform = brahma_current_platform();

        brahma_log(BRAHMA_LOG_WARNING "No target platform specified. Defaulting to the host platform: '%s'.\n",
            BRAHMA_PLATFORM_NAMES[ex.platform]);
    }

    if (!ex.architecture)
    {
        ex.architecture = brahma_current_arch();

        if (ex.platform == BRAHMA_PLATFORM_ANDROID || ex.platform == BRAHMA_PLATFORM_IOS)
            ex.architecture = BRAHMA_ARCHITECTURE_ARM64;

        brahma_log(BRAHMA_LOG_WARNING "No target architecture specified. Defaulting to the host architecture: '%s'.\n",
            BRAHMA_ARCHITECTURE_NAMES[ex.architecture]);
    }

    if ((ex.architecture == BRAHMA_ARCHITECTURE_ARM32 && ex.platform != BRAHMA_PLATFORM_ANDROID) // only android supports arm32
        || (ex.architecture == BRAHMA_ARCHITECTURE_X86 && (ex.platform == BRAHMA_PLATFORM_OSX || ex.platform == BRAHMA_PLATFORM_IOS)))
    {
        brahma_log(BRAHMA_LOG_ERROR "The architecture '%s' is not supported on the platform '%s'.\n",
            BRAHMA_ARCHITECTURE_NAMES[ex.architecture], BRAHMA_PLATFORM_NAMES[ex.platform]);
        brahma_shutdown_internal_logger();
        return false;
    }

    int64_t startTime = brahma_get_time_monotonic(), time = 0, lastTime = startTime;
    bool    failed    = false;

    brahma_initialise_internal_allocator();

    {
        Brahma_Job_System_Args jobSystemArgs;
        jobSystemArgs.singleThreaded   = !!(ex.flags & BRAHMA_ARGS_FLAG_SINGLE_THREADED);
        jobSystemArgs.reportJobTimings = !!(ex.flags & BRAHMA_ARGS_FLAG_REPORT_JOB_TIMINGS);
        brahma_initialise_job_system(jobSystemArgs);
    }

    PROFILE_SECTION_END("initialise");

    // -quick: one library, named after the file (without its extension) or the dir; outputs default next to its sources
    if (ex.quickSource)
    {
        char* source = brahma_clean_dir(ex.quickSource);
        char* name   = strrchr(source, '/') + 1;
        bool  isDir  = brahma_dir_exists(source);

        memset(&brahma_quick_library, 0, sizeof(brahma_quick_library));
        brahma_quick_library.name        = isDir ? name : brahma_sprintf("%.*s", (int) strcspn(name, "."), name);
        brahma_quick_library.owningDir   = isDir ? source : brahma_sprintf("%.*s", (int) (name - 1 - source), source);
        brahma_quick_library.quickSource = source;

        ex.createLibraries = brahma_quick_create_libraries;
        ex.libCount        = 1;
        if (!ex.outputDir)             ex.outputDir             = brahma_sprintf("%s/Binaries", brahma_quick_library.owningDir);
        if (!ex.intermediateOutputDir) ex.intermediateOutputDir = brahma_sprintf("%s/Intermediate/__Brahma", brahma_quick_library.owningDir);
    }

    ex.outputDir = brahma_clean_dir(ex.outputDir);

    if (!ex.intermediateOutputDir || !ex.intermediateOutputDir[0])
    {
        brahma_log(BRAHMA_LOG_WARNING "No intermediate output directory specified. Defaulting \"%s/Temp/\".\n", ex.outputDir);
        ex.intermediateOutputDir = brahma_sprintf("%s/Temp", ex.outputDir);
    }

    ex.intermediateOutputDir = brahma_clean_dir(ex.intermediateOutputDir);

    PROFILE_SECTION_END("input cleanup");

    const char* toolchainPath = NULL;
    const char* cCompilerPath = NULL;
    const char* cxxCompilerPath = NULL;
    const char* staticLinkerPath = NULL;
    const char* windowsKitPath = NULL;
    const char* windowsKitVersion = NULL;
    if (!failed && ex.platform == BRAHMA_PLATFORM_WINDOWS)
    {
        const char* vsBinaries = NULL;
        char*       cachePath  = brahma_sprintf("%s/toolchain-windows-%s.txt", ex.intermediateOutputDir, BRAHMA_ARCHITECTURE_NAMES[ex.architecture]);
        if (!brahma_find_windows_toolchain(ex.architecture, cachePath, &toolchainPath, &vsBinaries, &windowsKitPath, &windowsKitVersion))
        {
            failed = true;
        }
        else
        {
            cCompilerPath = brahma_sprintf("%s\\cl.exe", vsBinaries);
            cxxCompilerPath = cCompilerPath;
            staticLinkerPath = brahma_sprintf("%s\\lib.exe", vsBinaries);

            if (!windowsKitPath || !windowsKitVersion)
            {
                brahma_log(BRAHMA_LOG_WARNING "Failed to find Windows SDK installation path. Dependencies to it will not be resolved.");
            }

            #ifdef _WIN32
            // the linker runs the sdk's mt.exe to embed the manifest, found through PATH; the processes started from here inherit it
            if (windowsKitPath && windowsKitVersion)
            {
                char* path = brahma_get_env_var("PATH");
                SetEnvironmentVariableA("PATH", brahma_sprintf("%s/bin/%s/%s;%s", windowsKitPath, windowsKitVersion,
                    BRAHMA_ARCHITECTURE_NAMES[brahma_current_arch()], path ? path : ""));
            }
            #endif
        }
    }
    #if defined(__linux__)
    else if (ex.platform == BRAHMA_PLATFORM_LINUX)
    {
        toolchainPath    = "/usr/bin";
        cCompilerPath    = "gcc";
        cxxCompilerPath  = "g++";
        staticLinkerPath = "ar";
    }
    #elif defined(__APPLE__)
    else if (ex.platform == BRAHMA_PLATFORM_OSX)
    {
        toolchainPath    = "/usr/bin";
        cCompilerPath    = "clang";
        cxxCompilerPath  = "clang++";
        staticLinkerPath = "ar";
    }
    #endif

    // no cross compilation
    if (!failed && !cCompilerPath)
    {
        brahma_log(BRAHMA_LOG_ERROR "No toolchain for '%s' on this host.\n", BRAHMA_PLATFORM_NAMES[ex.platform]);
        failed = true;
    }

    PROFILE_SECTION_END("get toolchains");

    // find the package to build
    Brahma_Package* selectedPkg = NULL;
    if (!failed)
    {
        Brahma_Package_Array_List pkgDefs = { NULL, 0, 0 };
        brahma_reserve_package_array_list_capacity(&pkgDefs, ex.pkgCount);
        if (ex.createPackages)
            ex.createPackages(ex.platform, ex.architecture, !!(ex.flags & BRAHMA_ARGS_FLAG_DEBUG), &pkgDefs);

        // no package, none asked for, and one library; or no package by the asked name, but a library by it: a package of that
        // library alone, named after it, as an executable
        if (ex.packageToBuild ? brahma_find_package_by_name(&pkgDefs, ex.packageToBuild) < 0 : (pkgDefs.count == 0 && ex.libCount == 1))
        {
            Brahma_Package package;
            memset(&package, 0, sizeof(package));
            package.name             = ex.packageToBuild ? ex.packageToBuild : "";
            package.platform         = ex.platform;
            package.architecture     = ex.architecture;
            package.includeDebugInfo = !!(ex.flags & BRAHMA_ARGS_FLAG_DEBUG);

            Brahma_Library_Array_List libs = { NULL, 0, 0 };
            ex.createLibraries(&libs, &package);

            int libIdx = ex.packageToBuild ? brahma_find_library_by_name(&libs, ex.packageToBuild) : 0;
            if (libIdx >= 0)
            {
                if (ex.packageToBuild)
                    brahma_log(BRAHMA_LOG_WARNING "No package found with the name '%s'. Falling back to an implicit package with the library '%s' as its primary library.\n",
                        ex.packageToBuild, libs.data[libIdx].name);

                Brahma_Primary_Library primary;
                primary.name       = libs.data[libIdx].name;
                primary.outputType = BRAHMA_PACKAGE_OUTPUT_TYPE_EXECUTABLE;
                package.name       = primary.name;
                brahma_append_primary_library_to_paged_list(&package.primaryLibraries, primary);
                brahma_append_package_to_array_list(&pkgDefs, package);
            }
        }

        if (pkgDefs.count == 0)
        {
            brahma_log(BRAHMA_LOG_ERROR "No packages were created.\n");
            failed = true;
        }
        else if (!ex.packageToBuild)
        {
            brahma_log(BRAHMA_LOG_WARNING "No package specified. Defaulting to the first package: '%s'!\n", pkgDefs.data[0].name);
            selectedPkg = &pkgDefs.data[0];
        }
        else
        {
            int selectedPkgIdx = brahma_find_package_by_name(&pkgDefs, ex.packageToBuild);
            if (selectedPkgIdx >= 0) { selectedPkg = &pkgDefs.data[selectedPkgIdx]; }

            if (!selectedPkg)
            {
                brahma_log(BRAHMA_LOG_ERROR "No package found with the name '%s'.\n", ex.packageToBuild);
                failed = true;
            }
        }

        if (selectedPkg && selectedPkg->error && selectedPkg->error[0])
        {
            brahma_log(BRAHMA_LOG_ERROR "The package '%s' has an error: %s\n", selectedPkg->name, selectedPkg->error);
            failed = true;
        }

        if (selectedPkg && selectedPkg->primaryLibraries.count == 0)
        {
            brahma_log(BRAHMA_LOG_ERROR "The selected package '%s' does not have a primary library specified.\n", selectedPkg->name);
            failed = true;
        }

        // -run runs the first output
        if (!failed && selectedPkg && (ex.flags & BRAHMA_ARGS_FLAG_RUN))
        {
            if (ex.platform != brahma_current_platform() || ex.architecture != brahma_current_arch())
            {
                brahma_log(BRAHMA_LOG_ERROR "Cannot run the package '%s', because it targets '%s-%s', which is not the host.\n",
                    selectedPkg->name, BRAHMA_PLATFORM_NAMES[ex.platform], BRAHMA_ARCHITECTURE_NAMES[ex.architecture]);
                failed = true;
            }

            switch (brahma_index_primary_library_paged_list(&selectedPkg->primaryLibraries, 0)->outputType)
            {
                case BRAHMA_PACKAGE_OUTPUT_TYPE_EXECUTABLE:
                    if (ex.runEntryPoint)
                    {
                        brahma_log(BRAHMA_LOG_ERROR "An entry point ('%s') was specified with -run, but the package '%s' is an executable.\n",
                            ex.runEntryPoint, selectedPkg->name);
                        failed = true;
                    }
                    break;
                case BRAHMA_PACKAGE_OUTPUT_TYPE_DYNAMIC_LIBRARY:
                    if (!ex.runEntryPoint)
                    {
                        brahma_log(BRAHMA_LOG_ERROR "No entry point specified with -run, but the package '%s' is a dynamic library. Use as: *.exe -run entryPointName.\n",
                            selectedPkg->name);
                        failed = true;
                    }
                    break;
                default:
                    brahma_log(BRAHMA_LOG_ERROR "Cannot run the package '%s', because it is not an executable or a dynamic library.\n", selectedPkg->name);
                    failed = true;
                    break;
            }
        }

        PROFILE_SECTION_END("create packages");
    }

    // make output dirs
    char* previousRunPath = NULL;
    if (!failed)
    {
        ex.outputDir = brahma_sprintf("%s/%s-%s-%s",
            ex.outputDir,
            BRAHMA_PLATFORM_NAMES[selectedPkg->platform], BRAHMA_ARCHITECTURE_NAMES[selectedPkg->architecture],
            ((ex.flags & BRAHMA_ARGS_FLAG_DEBUG) ? "dbg" : "rel")
        );

        ex.intermediateOutputDir = brahma_sprintf("%s/%s-%s-%s-%s",
            ex.intermediateOutputDir, selectedPkg->name,
            BRAHMA_PLATFORM_NAMES[selectedPkg->platform], BRAHMA_ARCHITECTURE_NAMES[selectedPkg->architecture],
            ((ex.flags & BRAHMA_ARGS_FLAG_DEBUG) ? "dbg" : "rel")
        );

        if (!brahma_ensure_dir(brahma_sprintf("%s", ex.outputDir)))
        {
            brahma_log(BRAHMA_LOG_ERROR "Failed to create output directory at '%s'.\n", ex.outputDir);
            failed = true;
        }

        if (!brahma_ensure_dir(brahma_sprintf("%s", ex.intermediateOutputDir)))
        {
            brahma_log(BRAHMA_LOG_ERROR "Failed to create intermediate output directory at '%s'.\n", ex.intermediateOutputDir);
            failed = true;
        }

        previousRunPath = brahma_sprintf("%s/previous.bin", ex.intermediateOutputDir);

        // full rebuild: this run has no history; it's recorded again at the end
        if (!(ex.flags & BRAHMA_ARGS_FLAG_INCREMENTAL))
            remove(previousRunPath);

        PROFILE_SECTION_END("ensure output dirs");
    }

    // incremental: the quick check reads the header and the package; only if they match, read_previous reads the rest
    Brahma_Previous_Run* previousRun       = BRAHMA_PUSH_STRUCT(Brahma_Previous_Run);
    Brahma_Job_Handle    previousRunHandle = { 0 }; // previousRun's writer; every reader depends on it
    memset(previousRun, 0, sizeof(*previousRun));
    if (!failed && (ex.flags & BRAHMA_ARGS_FLAG_INCREMENTAL))
    {
        brahma_quick_check_previous_run(previousRun, previousRunPath, ex.flags, selectedPkg->platform, selectedPkg->architecture,
            selectedPkg->name, &selectedPkg->definitions);

        if (previousRun->valid)
        {
            Brahma_Read_Previous_Job job;
            job.path     = previousRunPath;
            job.previous = previousRun;

            Brahma_Job_Handle noDependency = { 0 };
            previousRunHandle = brahma_queue_read_previous_job(&job, noDependency);
        }

        PROFILE_SECTION_END("check previous run");
    }

    // find libraries to build: every primary library's closure, compiled once; each output links its own closure
    Brahma_Library_Array_List libDefs     = { NULL, 0, 0 };
    size_t                    outputCount = 0;
    Brahma_Output*            outputs     = NULL;
    if (!failed)
    {
        brahma_reserve_library_array_list_capacity(&libDefs, ex.libCount);
        ex.createLibraries(&libDefs, selectedPkg);

        outputCount = selectedPkg->primaryLibraries.count;

        // every primary library's closure (dependencies first, then itself), one after another
        Brahma_Library_Idx_Array_List closures = { NULL, 0, 0 };
        Brahma_Data_Chunk* closureChunks = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Data_Chunk, outputCount); // per output
        for (size_t outputIdx = 0; !failed && outputIdx < outputCount; outputIdx++)
        {
            const char* primaryLibName = brahma_index_primary_library_paged_list(&selectedPkg->primaryLibraries, outputIdx)->name;
            int         primaryLibIdx  = (primaryLibName && primaryLibName[0]) ? brahma_find_library_by_name(&libDefs, primaryLibName) : -1;
            if (primaryLibIdx < 0)
            {
                brahma_log(BRAHMA_LOG_ERROR "No library found with the name '%s', which is a primary library of the package '%s'.\n",
                    primaryLibName ? primaryLibName : "", selectedPkg->name);
                failed = true;
                break;
            }

            for (size_t i = 0; i < outputIdx; i++)
            {
                if (strcmp(brahma_index_primary_library_paged_list(&selectedPkg->primaryLibraries, i)->name, primaryLibName) == 0)
                {
                    brahma_log(BRAHMA_LOG_ERROR "The primary library '%s' is listed more than once in the package '%s'.\n", primaryLibName, selectedPkg->name);
                    failed = true;
                }
            }

            if (failed) break;

            Brahma_Library* primaryLib = &(libDefs.data[primaryLibIdx]);
            size_t          start      = closures.count;

            char* error = NULL;
            if (!brahma_append_all_library_deps(&libDefs, primaryLib, &closures, start, false, false, &error, NULL))
            {
                brahma_log(BRAHMA_LOG_ERROR "Failed to resolve dependencies for primary library '%s'.\n\tDetails: %s.\n", primaryLib->name, error ? error : "<unknown>");
                failed = true;
                break;
            }

            brahma_append_library_idx_to_array_list(&closures, (uint16_t) primaryLibIdx);

            closureChunks[outputIdx].start = (uint16_t) start;
            closureChunks[outputIdx].count = (uint16_t) (closures.count - start);
        }

        if (!failed)
        {
            // the union of the closures, in order of first appearance, so a library's dependencies still come before it
            uint16_t* newLibIdxs = BRAHMA_PUSH_STRUCT_ARRAY(uint16_t, libDefs.count); // per created library; UINT16_MAX if not built
            for (size_t i = 0; i < libDefs.count; i++)
                newLibIdxs[i] = UINT16_MAX;

            Brahma_Library_Array_List libsToProcess = { NULL, 0, 0 };
            brahma_reserve_library_array_list_capacity(&libsToProcess, libDefs.count);
            for (size_t i = 0; i < closures.count; i++)
            {
                uint16_t libIdx = closures.data[i];
                if (newLibIdxs[libIdx] != UINT16_MAX) continue;

                newLibIdxs[libIdx] = (uint16_t) libsToProcess.count;
                brahma_append_library_to_array_list(&libsToProcess, libDefs.data[libIdx]);
            }

            bool* closureFlags = BRAHMA_PUSH_STRUCT_ARRAY(bool, outputCount * libsToProcess.count); // per output, then per library
            memset(closureFlags, 0, outputCount * libsToProcess.count * sizeof(bool));

            outputs = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Output, outputCount);
            memset(outputs, 0, outputCount * sizeof(Brahma_Output));
            for (size_t outputIdx = 0; outputIdx < outputCount; outputIdx++)
            {
                Brahma_Data_Chunk chunk   = closureChunks[outputIdx];
                bool*             closure = &(closureFlags[outputIdx * libsToProcess.count]);
                for (size_t i = chunk.start; i < (size_t) (chunk.start + chunk.count); i++)
                    closure[newLibIdxs[closures.data[i]]] = true;

                outputs[outputIdx].primaryLibIdx = newLibIdxs[closures.data[chunk.start + chunk.count - 1]]; // the primary comes last
                outputs[outputIdx].type          = brahma_index_primary_library_paged_list(&selectedPkg->primaryLibraries, outputIdx)->outputType;
                outputs[outputIdx].closure       = closure;
            }

            // from here on, libDefs holds only the closures' libraries, dependencies first
            libDefs = libsToProcess;
        }

        if (!failed)
        {
            for (size_t i = 0; i < libDefs.count; i++)
            {
                Brahma_Library* lib = &(libDefs.data[i]);
                if (lib->error && lib->error[0])
                {
                    brahma_log(BRAHMA_LOG_ERROR "The library '%s' has an error: %s\n", lib->name, lib->error);
                    failed = true;
                }
            }
        }

        PROFILE_SECTION_END("create (& sort) libraries");
    }

    size_t              filesToCopyCount  = 0;
    Brahma_Copied_File* copiedFiles       = NULL;
    Brahma_Job_Handle   filesToCopyHandle = { 0 };
    if (!failed)
    {
        for (size_t libIdx = 0; libIdx < libDefs.count; libIdx++)
        {
            filesToCopyCount += libDefs.data[libIdx].filesToCopyNextToOutput.count;
        }

        Brahma_Job_Handle* handles = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Job_Handle, filesToCopyCount);
        copiedFiles                = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Copied_File, filesToCopyCount);

        size_t fileIdx = 0;
        for (size_t libIdx = 0; libIdx < libDefs.count; libIdx++)
        {
            Brahma_Library* lib = &(libDefs.data[libIdx]);
            for (size_t i = 0; i < lib->filesToCopyNextToOutput.count; i++)
            {
                Brahma_Copy_File_Job job;
                job.libOwningDir = lib->owningDir;
                job.outputDir    = ex.outputDir;
                job.fileToCopy   = *brahma_index_files_to_copy_paged_list(&lib->filesToCopyNextToOutput, i);
                job.previous     = previousRun;
                job.result       = &(copiedFiles[fileIdx]);

                handles[fileIdx] = brahma_queue_copy_file_job(&job, previousRunHandle);
                fileIdx++;
            }
        }

        filesToCopyHandle = brahma_combine_job_handles(handles, filesToCopyCount);

        PROFILE_SECTION_END("queue copy dependencies");
    }

    // generate the embedded files; each library's compare job depends on its own, the compiles on all of them
    size_t                       embeddedFileCount     = 0;
    Brahma_Embedded_File_Result* embeddedFiles         = NULL; // per library, then per entry
    size_t*                      libFirstEmbeddedFiles = NULL; // per library, into embeddedFiles
    Brahma_Job_Handle*           libEmbeddedHandles    = NULL; // per library
    Brahma_Job_Handle            embeddedFilesHandle   = { 0 };
    if (!failed)
    {
        libFirstEmbeddedFiles = BRAHMA_PUSH_STRUCT_ARRAY(size_t, libDefs.count);
        libEmbeddedHandles    = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Job_Handle, libDefs.count);
        for (size_t libIdx = 0; libIdx < libDefs.count; libIdx++)
        {
            libFirstEmbeddedFiles[libIdx] = embeddedFileCount;
            embeddedFileCount += libDefs.data[libIdx].embeddedFiles.count;
        }

        Brahma_Job_Handle* handles = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Job_Handle, embeddedFileCount);
        embeddedFiles              = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Embedded_File_Result, embeddedFileCount);

        size_t fileIdx = 0;
        for (size_t libIdx = 0; libIdx < libDefs.count; libIdx++)
        {
            Brahma_Library* lib = &(libDefs.data[libIdx]);
            for (size_t i = 0; i < lib->embeddedFiles.count; i++)
            {
                Brahma_Embed_File_Job job;
                job.lib             = lib;
                job.intermediateDir = ex.intermediateOutputDir;
                job.entry           = *brahma_index_definition_paged_list(&lib->embeddedFiles, i);
                job.previous        = previousRun;
                job.result          = &(embeddedFiles[fileIdx]);

                handles[fileIdx] = brahma_queue_embed_file_job(&job, previousRunHandle);
                fileIdx++;
            }

            libEmbeddedHandles[libIdx] = brahma_combine_job_handles(&(handles[libFirstEmbeddedFiles[libIdx]]), lib->embeddedFiles.count);
        }

        embeddedFilesHandle = brahma_combine_job_handles(libEmbeddedHandles, libDefs.count);

        PROFILE_SECTION_END("queue embedded files");
    }

    // scan every file of every library; the jobs that read a scan depend on its handle, the compile args on all of them
    Brahma_Library_Scan* libScans       = NULL;
    Brahma_Job_Handle*   libScanHandles = NULL; // per library
    Brahma_Job_Handle    libScansHandle = { 0 };
    if (!failed)
    {
        libScans       = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Library_Scan, libDefs.count);
        libScanHandles = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Job_Handle, libDefs.count);

        Brahma_Job_Handle noDependency = { 0 };
        for (size_t libIdx = 0; libIdx < libDefs.count; libIdx++)
        {
            Brahma_Scan_Library_Job job;
            job.lib  = &(libDefs.data[libIdx]);
            job.scan = &(libScans[libIdx]);

            libScanHandles[libIdx] = brahma_queue_scan_library_job(&job, noDependency);
        }

        libScansHandle = brahma_combine_job_handles(libScanHandles, libDefs.count);

        PROFILE_SECTION_END("queue scan libraries");
    }

    // unity files, each after its library's scan; waited on before compiling
    Brahma_Unity_Files* unityFiles       = NULL; // per library
    Brahma_Job_Handle   unityFilesHandle = { 0 };
    if (!failed)
    {
        unityFiles = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Unity_Files, libDefs.count);
        memset(unityFiles, 0, libDefs.count * sizeof(Brahma_Unity_Files));

        Brahma_Job_Handle* handles = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Job_Handle, libDefs.count);
        memset(handles, 0, libDefs.count * sizeof(Brahma_Job_Handle));
        for (size_t libIdx = 0; libIdx < libDefs.count; libIdx++)
        {
            unityFiles[libIdx].success = true;

            Brahma_Write_Unity_Files_Job job;
            job.intermediateDir = ex.intermediateOutputDir;
            job.lib             = &(libDefs.data[libIdx]);
            job.scan            = &(libScans[libIdx]);
            job.result          = &(unityFiles[libIdx]);

            handles[libIdx] = brahma_queue_write_unity_files_job(&job, libScanHandles[libIdx]);
        }

        unityFilesHandle = brahma_combine_job_handles(handles, libDefs.count);

        PROFILE_SECTION_END("queue unity files");
    }

    // print input summary
    if (!failed)
    {
        brahma_log(BRAHMA_LOG_INFO "-----------------------------------------\n");
        brahma_log(BRAHMA_LOG_INFO "Brahma Configuration:\n");
        brahma_log(BRAHMA_LOG_INFO "\tToolchain:        %s.\n", toolchainPath);
        brahma_log(BRAHMA_LOG_INFO "\tC compiler:       %s.\n", cCompilerPath);
        brahma_log(BRAHMA_LOG_INFO "\tC++ compiler:     %s.\n", cxxCompilerPath);
        brahma_log(BRAHMA_LOG_INFO "\tStatic linker:    %s.\n", staticLinkerPath);
        brahma_log(BRAHMA_LOG_INFO "\tSelected package: %s.\n", selectedPkg->name);
        brahma_log(BRAHMA_LOG_INFO "\tPlatform:         %s.\n", BRAHMA_PLATFORM_NAMES[selectedPkg->platform]);
        brahma_log(BRAHMA_LOG_INFO "\tArch:             %s.\n", BRAHMA_ARCHITECTURE_NAMES[selectedPkg->architecture]);
        brahma_log(BRAHMA_LOG_INFO "\tDebug info:       %s.\n", (ex.flags & BRAHMA_ARGS_FLAG_DEBUG)     ? "on" : "off");
        brahma_log(BRAHMA_LOG_INFO "\tOptimised:        %s.\n", (ex.flags & BRAHMA_ARGS_FLAG_OPTIMISED) ? "on" : "off");
        brahma_log(BRAHMA_LOG_INFO "\tOutput dir:       %s.\n", ex.outputDir);
        brahma_log(BRAHMA_LOG_INFO "\tIntermediate dir: %s.\n", ex.intermediateOutputDir);

        if (windowsKitPath)
            brahma_log(BRAHMA_LOG_INFO "\tWindows SDK:      %s.\n", windowsKitPath);

        if (windowsKitVersion)
            brahma_log(BRAHMA_LOG_INFO "\tWindows SDK ver:  %s.\n", windowsKitVersion);

        brahma_log(BRAHMA_LOG_INFO "-----------------------------------------\n");
        brahma_log(BRAHMA_LOG_INFO "Libraries to build (in order):\n");
        for (size_t libIdx = 0; libIdx < libDefs.count; libIdx++)
        {
            Brahma_Library* lib = &(libDefs.data[libIdx]);
            brahma_log(BRAHMA_LOG_INFO "\t- %s (owning dir: %s)\n", lib->name, lib->owningDir);
        }
        brahma_log(BRAHMA_LOG_INFO "-----------------------------------------\n");

        PROFILE_SECTION_END("input summary");
    }

    // every library's interface dependencies, and its interface + internal ones; the graph is read-only from here on
    Brahma_Library_Graph* graph = BRAHMA_PUSH_STRUCT(Brahma_Library_Graph);
    memset(graph, 0, sizeof(*graph));
    if (!failed)
    {
        Brahma_Library_Idx_Array_List interfaceDeps      = { NULL, 0, 0 };
        Brahma_Library_Idx_Array_List allDeps            = { NULL, 0, 0 };
        Brahma_Data_Chunk*            interfaceDepChunks = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Data_Chunk, libDefs.count);
        Brahma_Data_Chunk*            allDepChunks       = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Data_Chunk, libDefs.count);

        for (size_t libIdx = 0; libIdx < libDefs.count; libIdx++)
        {
            Brahma_Library* lib = &(libDefs.data[libIdx]);

            size_t interfaceStart = interfaceDeps.count;
            size_t allStart       = allDeps.count;

            char* error = NULL;
            if (!brahma_append_all_library_deps(&libDefs, lib, &interfaceDeps, interfaceStart, true, true, &error, NULL)
                || !brahma_append_all_library_deps(&libDefs, lib, &allDeps, allStart, false, true, &error, NULL))
            {
                brahma_log(BRAHMA_LOG_ERROR "Failed to resolve dependencies for library '%s'.\n\tDetails: %s.\n", lib->name, error ? error : "<unknown>");
                failed = true;
            }

            interfaceDepChunks[libIdx].start = (uint16_t) interfaceStart;
            interfaceDepChunks[libIdx].count = (uint16_t) (interfaceDeps.count - interfaceStart);
            allDepChunks[libIdx].start       = (uint16_t) allStart;
            allDepChunks[libIdx].count       = (uint16_t) (allDeps.count - allStart);
        }

        graph->libs               = libDefs.data;
        graph->libCount           = libDefs.count;
        graph->interfaceDeps      = interfaceDeps.data;
        graph->interfaceDepChunks = interfaceDepChunks;
        graph->allDeps            = allDeps.data;
        graph->allDepChunks       = allDepChunks;
        graph->scans              = libScans;

        PROFILE_SECTION_END("gather dependencies");
    }

    // the package's and every library's definitions headers; waited on before compiling
    size_t            definitionsCount   = 0;
    bool*             definitionsWritten = NULL;
    Brahma_Job_Handle definitionsHandle  = { 0 };
    if (!failed)
    {
        definitionsCount   = libDefs.count + 1; // +1 for the package
        definitionsWritten = BRAHMA_PUSH_STRUCT_ARRAY(bool, definitionsCount);

        Brahma_Job_Handle* handles      = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Job_Handle, definitionsCount);
        Brahma_Job_Handle  noDependency = { 0 };

        char* packageDefinitionsPath = brahma_sprintf("%s/%sPkgDef.h", ex.intermediateOutputDir, selectedPkg->name);
        {
            Brahma_Write_Package_Definitions_Job job;
            job.path        = packageDefinitionsPath;
            job.packageName = selectedPkg->name;
            job.definitions = &selectedPkg->definitions;
            job.success     = &(definitionsWritten[libDefs.count]);

            handles[libDefs.count] = brahma_queue_write_package_definitions_job(&job, noDependency);
        }

        for (size_t libIdx = 0; libIdx < libDefs.count; libIdx++)
        {
            Brahma_Write_Library_Definitions_Job job;
            job.intermediateDir        = ex.intermediateOutputDir;
            job.packageDefinitionsPath = packageDefinitionsPath;
            job.graph                  = graph;
            job.libIdx                 = (uint16_t) libIdx;
            job.success                = &(definitionsWritten[libIdx]);

            handles[libIdx] = brahma_queue_write_library_definitions_job(&job, noDependency);
        }

        definitionsHandle = brahma_combine_job_handles(handles, definitionsCount);

        PROFILE_SECTION_END("queue definitions");
    }

    // .clangd, after every scan (the interface dirs); waited on at the end
    bool              clangdWritten = true; // stays true if not written
    Brahma_Job_Handle clangdHandle  = { 0 };
    if (!failed && ex.clangdOutputDir)
    {
        Brahma_Write_Clangd_Job job;
        job.clangdOutputDir = ex.clangdOutputDir;
        job.intermediateDir = ex.intermediateOutputDir;
        job.graph           = graph;
        job.platform        = ex.platform;
        job.success         = &clangdWritten;

        clangdHandle = brahma_queue_write_clangd_job(&job, libScansHandle);

        PROFILE_SECTION_END("queue .clangd");
    }

    // compare every library with the previous run, after its scan, its embedded files and read_previous; waited on before
    // compiling; without history, every library counts as changed
    Brahma_Library_Changes* libChanges       = NULL;
    Brahma_Job_Handle       libChangesHandle = { 0 };
    if (!failed)
    {
        libChanges = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Library_Changes, libDefs.count);

        Brahma_Job_Handle* handles = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Job_Handle, libDefs.count);
        for (size_t libIdx = 0; libIdx < libDefs.count; libIdx++)
        {
            Brahma_Compare_Library_Job job;
            job.graph         = graph;
            job.libIdx        = (uint16_t) libIdx;
            job.previous      = previousRun;
            job.embeddedFiles = &(embeddedFiles[libFirstEmbeddedFiles[libIdx]]);
            job.changes       = &(libChanges[libIdx]);

            Brahma_Job_Handle dependencies[3] = { libScanHandles[libIdx], libEmbeddedHandles[libIdx], previousRunHandle };
            handles[libIdx] = brahma_queue_compare_library_job(&job, brahma_combine_job_handles(dependencies, 3));
        }

        libChangesHandle = brahma_combine_job_handles(handles, libDefs.count);

        PROFILE_SECTION_END("queue compare libraries");
    }

    // wait for the library scans; the compile args need every interface dir
    bool libsScanned = false; // every library scanned, and everything before it succeeded
    if (libScans)
    {
        brahma_wait_for_jobs(libScansHandle);

        for (size_t libIdx = 0; libIdx < libDefs.count; libIdx++)
        {
            if (!libScans[libIdx].success) failed = true;
        }

        libsScanned = !failed;

        PROFILE_SECTION_END("wait for scan libraries");
    }

    // common compilation args
    Brahma_String_Array_List commonCArgs = { NULL, 0, 0 };
    Brahma_String_Array_List commonCxxArgs = { NULL, 0, 0 };
    if (!failed)
    {
        brahma_reserve_string_array_list_capacity(&commonCArgs, 16);
        brahma_reserve_string_array_list_capacity(&commonCxxArgs, 16);

        bool debug     = !!(ex.flags & BRAHMA_ARGS_FLAG_DEBUG);
        bool optimised = !!(ex.flags & BRAHMA_ARGS_FLAG_OPTIMISED);
        if (ex.platform == BRAHMA_PLATFORM_WINDOWS)
        {
            brahma_append_string_to_array_list(&commonCArgs, "/Brepro"); // deterministic output
            brahma_append_string_to_array_list(&commonCArgs, "/nologo");
            brahma_append_string_to_array_list(&commonCArgs, "/Zc:preprocessor");
            brahma_append_string_to_array_list(&commonCArgs, optimised ? "/O2" : "/Od");
            if (debug)
            {
                brahma_append_string_to_array_list(&commonCArgs, "/Z7");
                brahma_append_string_to_array_list(&commonCArgs, "/D_DEBUG");
                brahma_append_string_to_array_list(&commonCArgs, "/MTd");
            }
            else
            {
                brahma_append_string_to_array_list(&commonCArgs, "/MT");
                brahma_append_string_to_array_list(&commonCArgs, "/DNDEBUG");
                brahma_append_string_to_array_list(&commonCArgs, "/GL");
            }
        }
        else
        {
            brahma_append_string_to_array_list(&commonCArgs, optimised ? "-O2" : "-O0");
            if (debug)
            {
                brahma_append_string_to_array_list(&commonCArgs, "-g");
                brahma_append_string_to_array_list(&commonCArgs, "-DDEBUG");
            }
            else
            {
                brahma_append_string_to_array_list(&commonCArgs, "-DNDEBUG");
                brahma_append_string_to_array_list(&commonCArgs, "-flto");
            }

            brahma_append_string_to_array_list(&commonCArgs, "-fPIC");

            if (ex.platform == BRAHMA_PLATFORM_OSX)
                brahma_append_string_to_array_list(&commonCArgs, "-mmacosx-version-min=26.0");
        }

        if (ex.architecture == BRAHMA_ARCHITECTURE_X64 || ex.architecture == BRAHMA_ARCHITECTURE_X86)
        {
            if (ex.platform == BRAHMA_PLATFORM_WINDOWS)
            {
                brahma_append_string_to_array_list(&commonCArgs, "/arch:AVX2"); // also lets msvc use fma, f16c, bmi1/2 and lzcnt
            }
            else if (ex.platform == BRAHMA_PLATFORM_ANDROID)
            {
                if (ex.architecture == BRAHMA_ARCHITECTURE_X64)
                    brahma_append_string_to_array_list(&commonCArgs, "-msse4.1"); // the android abi doesn't guarantee avx
            }
            else
            {
                for (size_t i = 0; i < BRAHMA_ARRAY_COUNT(BRAHMA_X86_AVX2_FLAGS); i++)
                    brahma_append_string_to_array_list(&commonCArgs, BRAHMA_X86_AVX2_FLAGS[i]);
            }
        }

        for (size_t i = 0; i < commonCArgs.count; i++)
            brahma_append_string_to_array_list(&commonCxxArgs, commonCArgs.data[i]);

        if (ex.platform == BRAHMA_PLATFORM_WINDOWS)
        {
            brahma_append_string_to_array_list(&commonCxxArgs, "/EHs-");
            brahma_append_string_to_array_list(&commonCxxArgs, "/wd4577"); // 'noexcept' without /EH; fires in compiler-internal types, before any pragma
            brahma_append_string_to_array_list(&commonCxxArgs, "/GR-");
            brahma_append_string_to_array_list(&commonCxxArgs, "/std:c++20");
        }
        else
        {
            brahma_append_string_to_array_list(&commonCxxArgs, "-fno-exceptions");
            brahma_append_string_to_array_list(&commonCxxArgs, "-fno-rtti");
            brahma_append_string_to_array_list(&commonCxxArgs, "-std=c++20");
        }

        brahma_append_string_to_array_list(&commonCArgs, (ex.platform == BRAHMA_PLATFORM_WINDOWS) ? "/std:c11" : "-std=c11");

        PROFILE_SECTION_END("create common compile args");
    }

    // wait for the definitions; the compiled files include them
    if (definitionsCount)
    {
        brahma_wait_for_jobs(definitionsHandle);

        for (size_t i = 0; i < definitionsCount; i++)
        {
            if (!definitionsWritten[i]) failed = true;
        }

        PROFILE_SECTION_END("wait for definitions");
    }

    // wait for the embedded files; the compiles read them
    if (embeddedFiles)
    {
        brahma_wait_for_jobs(embeddedFilesHandle);

        for (size_t i = 0; i < embeddedFileCount; i++)
        {
            if (!embeddedFiles[i].success) failed = true;
        }

        PROFILE_SECTION_END("wait for embedded files");
    }

    // wait for the unity files; the C units first, then the C++ ones, each in library order
    Brahma_String_Array_List      libUnityCFiles         = { NULL, 0, 0 };
    Brahma_Library_Idx_Array_List libUnityCFileLibIdxs   = { NULL, 0, 0 };
    Brahma_String_Array_List      libUnityCxxFiles       = { NULL, 0, 0 };
    Brahma_Library_Idx_Array_List libUnityCxxFileLibIdxs = { NULL, 0, 0 };
    if (unityFiles)
    {
        brahma_wait_for_jobs(unityFilesHandle);

        for (size_t libIdx = 0; libIdx < libDefs.count; libIdx++)
        {
            const Brahma_Unity_Files* files = &(unityFiles[libIdx]);
            if (!files->success) failed = true;

            if (files->cPath)
            {
                brahma_append_string_to_array_list(&libUnityCFiles, files->cPath);
                brahma_append_library_idx_to_array_list(&libUnityCFileLibIdxs, (uint16_t) libIdx);
            }

            if (files->cxxPath)
            {
                brahma_append_string_to_array_list(&libUnityCxxFiles, files->cxxPath);
                brahma_append_library_idx_to_array_list(&libUnityCxxFileLibIdxs, (uint16_t) libIdx);
            }
        }

        PROFILE_SECTION_END("wait for unity files");
    }

    // wait for the library comparisons; the compile decisions read them
    bool anyLibraryChanged = true;
    if (libChanges)
    {
        brahma_wait_for_jobs(libChangesHandle);

        anyLibraryChanged = !previousRun->valid || (previousRun->header.libraries.count != libDefs.count);
        for (size_t libIdx = 0; libIdx < libDefs.count; libIdx++)
        {
            const Brahma_Library_Changes* changes = &(libChanges[libIdx]);
            if (changes->previousIndex == UINT32_MAX || changes->recordChanged || changes->interfaceDefinitionsChanged
                || changes->interfaceChanged || changes->internalChanged || changes->embeddedFilesChanged)
                anyLibraryChanged = true;
        }

        PROFILE_SECTION_END("wait for compare libraries");
    }

    // begin compile processes
    Brahma_String_Array_List       allCompileArgs = { NULL, 0, 0 }; // indexed by the units' args chunks
    Brahma_Compile_Unit_Array_List compileUnits   = { NULL, 0, 0 };
    if (!failed)
    {
        brahma_reserve_compile_unit_array_list_capacity(&compileUnits, libUnityCFiles.count + libUnityCxxFiles.count + outputCount);

        struct
        {
            const char* compilerPath;
            const Brahma_String_Array_List* files;
            const Brahma_Library_Idx_Array_List* fileLibIdxs;
            const Brahma_String_Array_List* commonArgs;
            const char* objCArg; // the `-x` language on macOS/iOS
        } toProcess[2];

        toProcess[0].compilerPath = cCompilerPath;
        toProcess[0].files = &libUnityCFiles;
        toProcess[0].fileLibIdxs = &libUnityCFileLibIdxs;
        toProcess[0].commonArgs = &commonCArgs;
        toProcess[0].objCArg = "objective-c";

        toProcess[1].compilerPath = cxxCompilerPath;
        toProcess[1].files = &libUnityCxxFiles;
        toProcess[1].fileLibIdxs = &libUnityCxxFileLibIdxs;
        toProcess[1].commonArgs = &commonCxxArgs;
        toProcess[1].objCArg = "objective-c++";

        for (size_t i = 0; i < (sizeof(toProcess) / sizeof(toProcess[0])); i++)
        {
            const Brahma_String_Array_List* commonArgs = toProcess[i].commonArgs;

            for (size_t j = 0; j < toProcess[i].files->count; j++)
            {
                const char* sourceFilePath = toProcess[i].files->data[j];
                const char* objectFilePath = brahma_sprintf("%s.%s", sourceFilePath, (ex.platform == BRAHMA_PLATFORM_WINDOWS) ? "obj" : "o");

                Brahma_String_Array_List compileArgs = { NULL, 0, 0 };
                brahma_reserve_string_array_list_capacity(&compileArgs, 16);

                brahma_append_string_to_array_list(&compileArgs, toProcess[i].compilerPath);
                for (size_t k = 0; k < commonArgs->count; k++)
                {
                    brahma_append_string_to_array_list(&compileArgs, commonArgs->data[k]);
                }

                if (ex.platform == BRAHMA_PLATFORM_OSX || ex.platform == BRAHMA_PLATFORM_IOS)
                {
                    brahma_append_string_to_array_list(&compileArgs, "-x");
                    brahma_append_string_to_array_list(&compileArgs, toProcess[i].objCArg);
                }

                if (ex.platform == BRAHMA_PLATFORM_WINDOWS)
                {
                    brahma_append_string_to_array_list(&compileArgs, "/diagnostics:caret");
                    brahma_append_string_to_array_list(&compileArgs, "/c");

                    if (ex.flags & BRAHMA_ARGS_FLAG_SHOW_WARNINGS)
                        brahma_append_string_to_array_list(&compileArgs, "/Wall");

                    if (ex.flags & BRAHMA_ARGS_FLAG_WARNINGS_ARE_ERRORS)
                        brahma_append_string_to_array_list(&compileArgs, "/WX");

                    brahma_append_string_to_array_list(&compileArgs, brahma_sprintf("/I%s\\include", toolchainPath));
                }
                else
                {
                    brahma_append_string_to_array_list(&compileArgs, "-c");

                    if (ex.flags & BRAHMA_ARGS_FLAG_SHOW_WARNINGS)
                    {
                        for (size_t k = 0; k < BRAHMA_ARRAY_COUNT(BRAHMA_GCC_WARNING_FLAGS); k++)
                            brahma_append_string_to_array_list(&compileArgs, BRAHMA_GCC_WARNING_FLAGS[k]);
                    }

                    if (ex.flags & BRAHMA_ARGS_FLAG_WARNINGS_ARE_ERRORS)
                        brahma_append_string_to_array_list(&compileArgs, "-Werror");
                }

                if (ex.platform == BRAHMA_PLATFORM_WINDOWS && windowsKitPath && windowsKitVersion)
                {
                    brahma_append_string_to_array_list(&compileArgs, brahma_sprintf("/I%s/Include/%s/um", windowsKitPath, windowsKitVersion));
                    brahma_append_string_to_array_list(&compileArgs, brahma_sprintf("/I%s/Include/%s/shared", windowsKitPath, windowsKitVersion));
                    brahma_append_string_to_array_list(&compileArgs, brahma_sprintf("/I%s/Include/%s/winrt", windowsKitPath, windowsKitVersion));
                    brahma_append_string_to_array_list(&compileArgs, brahma_sprintf("/I%s/Include/%s/ucrt", windowsKitPath, windowsKitVersion));
                }

                // the interface dirs of every dependency, then the library's own
                uint16_t          unitLibIdx = toProcess[i].fileLibIdxs->data[j];
                Brahma_Data_Chunk depsChunk  = graph->allDepChunks[unitLibIdx];
                for (size_t k = 0; k <= depsChunk.count; k++)
                {
                    uint16_t    includeLibIdx = (k < depsChunk.count) ? graph->allDeps[depsChunk.start + k] : unitLibIdx;
                    const char* includePath   = libScans[includeLibIdx].interfacePath;
                    if (!includePath) continue;

                    if (ex.platform == BRAHMA_PLATFORM_WINDOWS)
                    {
                        brahma_append_string_to_array_list(&compileArgs, brahma_sprintf("/I%s", includePath));
                    }
                    else
                    {
                        brahma_append_string_to_array_list(&compileArgs, "-I");
                        brahma_append_string_to_array_list(&compileArgs, includePath);
                    }
                }

                brahma_append_string_to_array_list(&compileArgs, sourceFilePath);
                if (ex.platform == BRAHMA_PLATFORM_WINDOWS)
                {
                    brahma_append_string_to_array_list(&compileArgs, brahma_sprintf("/Fo%s", objectFilePath));
                }
                else
                {
                    brahma_append_string_to_array_list(&compileArgs, "-o");
                    brahma_append_string_to_array_list(&compileArgs, objectFilePath);
                }

                Brahma_Compile_Unit_Kind unitKind = (i == 1) ? BRAHMA_COMPILE_UNIT_KIND_CXX : BRAHMA_COMPILE_UNIT_KIND_C;
                bool                     rebuild  = brahma_compile_unit_needs_rebuild(previousRun, graph, libChanges,
                    unitLibIdx, unitKind, &compileArgs, objectFilePath);

                brahma_add_compile_unit(&compileUnits, &allCompileArgs, &compileArgs, objectFilePath, unitLibIdx, unitKind, rebuild);
            }
        }

        PROFILE_SECTION_END("start compile processes");
    }

    // windows manifest; one for every executable output
    bool anyExecutableOutput = false;
    for (size_t outputIdx = 0; !failed && outputIdx < outputCount; outputIdx++)
        anyExecutableOutput = anyExecutableOutput || (outputs[outputIdx].type == BRAHMA_PACKAGE_OUTPUT_TYPE_EXECUTABLE);

    char* windowsManifestPath = NULL;
    if (!failed && ex.platform == BRAHMA_PLATFORM_WINDOWS && anyExecutableOutput)
    {
        windowsManifestPath = brahma_sprintf("%s/AppManifest.manifest", ex.intermediateOutputDir);
        FILE* manifestFile = fopen(windowsManifestPath, "w");
        if (manifestFile)
        {
            fprintf(manifestFile, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n");
            fprintf(manifestFile, "<assembly xmlns=\"urn:schemas-microsoft-com:asm.v1\" manifestVersion=\"1.0\">\n");
            fprintf(manifestFile, "  <assemblyIdentity version=\"1.0.0.0\" name=\"%s\" />\n", selectedPkg->name);
            fprintf(manifestFile, "  <application xmlns=\"urn:schemas-microsoft-com:asm.v3\">\n");
            fprintf(manifestFile, "    <windowsSettings>\n");
            fprintf(manifestFile, "      <activeCodePage xmlns=\"http://schemas.microsoft.com/SMI/2019/WindowsSettings\">UTF-8</activeCodePage>\n");
            fprintf(manifestFile, "      <dpiAwareness xmlns=\"http://schemas.microsoft.com/SMI/2016/WindowsSettings\">PerMonitorV2</dpiAwareness>\n");
            fprintf(manifestFile, "      <longPathAware xmlns=\"http://schemas.microsoft.com/SMI/2016/WindowsSettings\">true</longPathAware>\n");
            fprintf(manifestFile, "    </windowsSettings>\n");
            fprintf(manifestFile, "  </application>\n");
            fprintf(manifestFile, "</assembly>\n");
        }

        if (!manifestFile || fclose(manifestFile) != 0)
        {
            brahma_log(BRAHMA_LOG_ERROR "Failed to write '%s'.\n", windowsManifestPath);
            failed = true;
        }
    }

    // gather all external deps; per library, so that each output links only its own closure's
    char* staticLinkLibDir = NULL;
    Brahma_String_Paged_List* libExternalDepNames   = NULL; // per library
    Brahma_String_Paged_List* libExternalFrameworks = NULL; // per library
    Brahma_External_Dep_Stat_Array_List externalDepStats = { NULL, 0, 0 };
    if (!failed)
    {
        libExternalDepNames   = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_String_Paged_List, libDefs.count);
        libExternalFrameworks = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_String_Paged_List, libDefs.count);
        memset(libExternalDepNames,   0, libDefs.count * sizeof(Brahma_String_Paged_List));
        memset(libExternalFrameworks, 0, libDefs.count * sizeof(Brahma_String_Paged_List));

        staticLinkLibDir = brahma_sprintf("%s/ExternalDeps", ex.intermediateOutputDir);
        if (!brahma_ensure_dir(staticLinkLibDir))
        {
            brahma_log(BRAHMA_LOG_ERROR "Failed to create external dependency directory '%s'.\n", staticLinkLibDir);
            failed = true;
        }

        for (size_t libIdx = 0; libIdx < libDefs.count; libIdx++)
        {
            Brahma_Library* lib = &(libDefs.data[libIdx]);
            Brahma_String_Paged_List libExternalDeps = lib->externalDependencies;
            for (size_t depIdx = 0; depIdx < libExternalDeps.count; depIdx++)
            {
                const char* dep = *brahma_index_string_paged_list(&libExternalDeps, depIdx);

                const char relPathPrefix[] = "relpath:";
                const char absPathPrefix[] = "abspath:";
                const char globalPrefix[] = "global:";
                const char frameworkPrefix[] = "framework:";

                const char* toAdd = NULL;
                Brahma_String_Paged_List* addTo = NULL;

                char* absPath = NULL;
                if (strncmp(dep, relPathPrefix, sizeof(relPathPrefix) - 1) == 0)
                {
                    absPath = brahma_sprintf("%s/%s", lib->owningDir, dep + sizeof(relPathPrefix) - 1);
                }
                else if (strncmp(dep, absPathPrefix, sizeof(absPathPrefix) - 1) == 0)
                {
                    absPath = brahma_sprintf("%s", dep + sizeof(absPathPrefix) - 1);
                }

                if (absPath != NULL)
                {
                    char* lastFwdSlash = strrchr(absPath, '/');
                    char* lastBwdSlash = strrchr(absPath, '\\');
                    char* lastSlash = (lastFwdSlash > lastBwdSlash) ? lastFwdSlash : lastBwdSlash;
                    if (!lastSlash)
                    {
                        brahma_log(BRAHMA_LOG_ERROR "Invalid external dependency path for '%s' in library '%s'.\n", dep, lib->name);
                        failed = true;
                        continue;
                    }

                    // size + modification time, for skipping the copy and for the link check
                    Brahma_External_Dep_Stat depStat;
                    {
                        bool alreadyStatted = false;
                        for (size_t i = 0; i < externalDepStats.count; i++)
                        {
                            if (strcmp(externalDepStats.data[i].path, absPath) == 0)
                            {
                                depStat        = externalDepStats.data[i];
                                alreadyStatted = true;
                                break;
                            }
                        }

                        if (!alreadyStatted)
                        {
                            depStat.path   = absPath;
                            depStat.exists = brahma_get_file_info(absPath, &depStat.size, &depStat.modificationTime);
                            brahma_append_external_dep_stat_to_array_list(&externalDepStats, depStat);
                        }
                    }

                    char* fileName = lastSlash + 1;
                    char* dstPath = brahma_sprintf("%s/%s", staticLinkLibDir, fileName);

                    // with history: skip the copy if the source is unchanged and the copy is still there
                    uint64_t dstSize = 0, dstModificationTime = 0;
                    bool copyUpToDate = brahma_external_dep_unchanged(previousRun, &depStat)
                        && brahma_get_file_info(dstPath, &dstSize, &dstModificationTime)
                        && dstSize == depStat.size;

                    if (copyUpToDate)
                    {
                        brahma_log(BRAHMA_LOG_INFO "'%s' is up to date.\n", dstPath);
                    }
                    else if (!brahma_copy_file(absPath, dstPath))
                    {
                        brahma_log(BRAHMA_LOG_ERROR "Failed to copy external dependency '%s' to '%s'.\n", absPath, dstPath);
                        failed = true;
                        continue;
                    }
                    else
                    {
                        brahma_log(BRAHMA_LOG_INFO "Copied external dependency '%s' to '%s'.\n", absPath, dstPath);
                    }

                    addTo = &(libExternalDepNames[libIdx]);
                    if (ex.platform == BRAHMA_PLATFORM_WINDOWS)
                    {
                        toAdd = fileName;
                    }
                    else
                    {
                        // -l<name>: without the lib prefix and the extension
                        if (strncmp(fileName, "lib", sizeof("lib") - 1) == 0)
                            fileName += sizeof("lib") - 1;

                        char* lastDotInFileName = strrchr(fileName, '.');
                        if (!lastDotInFileName)
                        {
                            brahma_log(BRAHMA_LOG_ERROR "Invalid external dependency file name for '%s' in library '%s'. Unable to parse extension.\n", dep, lib->name);
                            failed = true;
                            continue;
                        }

                        size_t fileNameLen = (size_t) (lastDotInFileName - fileName);
                        char* fileNameWithoutExt = brahma_sprintf("%.*s", (int) fileNameLen, fileName);
                        toAdd = fileNameWithoutExt;
                    }
                }
                else if (strncmp(dep, globalPrefix, sizeof(globalPrefix) - 1) == 0)
                {
                    addTo = &(libExternalDepNames[libIdx]);
                    toAdd = dep + sizeof(globalPrefix) - 1;
                }
                else if (strncmp(dep, frameworkPrefix, sizeof(frameworkPrefix) - 1) == 0)
                {
                    addTo = &(libExternalFrameworks[libIdx]);
                    toAdd = dep + sizeof(frameworkPrefix) - 1;
                }
                else
                {
                    brahma_log(BRAHMA_LOG_ERROR "Invalid external dependency format for '%s' in library '%s'. Unknown dependency type. Add a prefix.\n", dep, lib->name);
                    failed = true;
                    continue;
                }

                bool found = false;
                for (size_t i = 0; !found && i < addTo->count; i++)
                    found = (strcmp(toAdd, *brahma_index_string_paged_list(addTo, i)) == 0);

                if (!found)
                    brahma_append_string_to_paged_list(addTo, toAdd);
            }
        }
    }

    // wait for compile processes
    if (!failed)
    {
        for (size_t i = 0; i < compileUnits.count; i++)
        {
            Brahma_Compile_Unit* unit = &(compileUnits.data[i]);
            if (!unit->rebuilt)
            {
                brahma_log(BRAHMA_LOG_INFO "'%s' is up to date.\n", unit->objectPath);
                continue;
            }

            if (!unit->process)
            {
                brahma_log(BRAHMA_LOG_ERROR "Failed to start compile process for '%s'.\n", unit->objectPath);
                failed = true;
                continue;
            }

            char* outputFromProcess = NULL;
            if (0 != brahma_wait_for_process(unit->process, &outputFromProcess))
            {
                brahma_log("--------------------------------------------------------\n");
                brahma_log(BRAHMA_LOG_ERROR "Failed to compile '%s'.\n", unit->objectPath);
                brahma_log("--------------------------------------------------------\n");
                brahma_log("Command: ");
                for (size_t k = unit->args.start; k < (size_t) (unit->args.start + unit->args.count); k++)
                    brahma_log("%s ", allCompileArgs.data[k]);
                brahma_log("\n");
                brahma_log("--------------------------------------------------------\n");
                brahma_log("%s", outputFromProcess);
                brahma_log("--------------------------------------------------------\n");
                failed = true;
                continue;
            }

            brahma_log(BRAHMA_LOG_SUCCESS "Compiled '%s' successfully.\n", unit->objectPath);
            unit->succeeded = true;
        }

        PROFILE_SECTION_END("end compile processes");
    }

    // begin linking processes; one per output, from its own closure's object files and external deps, all running at once
    bool linksReached    = false;
    bool anyUnitRebuilt  = false;
    bool allLinksSkipped = false;
    if (!failed)
    {
        linksReached = true;

        for (size_t i = 0; i < compileUnits.count; i++)
            anyUnitRebuilt = anyUnitRebuilt || compileUnits.data[i].rebuilt;

        allLinksSkipped = true;
        for (size_t outputIdx = 0; outputIdx < outputCount; outputIdx++)
        {
            Brahma_Output*            out  = &(outputs[outputIdx]);
            const bool*               libs = out->closure;
            Brahma_String_Array_List* args = &(out->linkArgs);

            // this output's object files, in compile order
            Brahma_String_Array_List objects           = { NULL, 0, 0 };
            bool                     outputUnitRebuilt = false;
            for (size_t i = 0; i < compileUnits.count; i++)
            {
                const Brahma_Compile_Unit* unit = &(compileUnits.data[i]);
                if (!libs[unit->libIdx]) continue;

                brahma_append_string_to_array_list(&objects, unit->objectPath);
                outputUnitRebuilt = outputUnitRebuilt || unit->rebuilt;
            }

            // this output's external deps and frameworks, in library order, without duplicates
            Brahma_String_Paged_List externalDeps; memset(&externalDeps, 0, sizeof(externalDeps));
            Brahma_String_Paged_List externalFrameworks; memset(&externalFrameworks, 0, sizeof(externalFrameworks));
            for (size_t libIdx = 0; libIdx < libDefs.count; libIdx++)
            {
                if (!libs[libIdx]) continue;

                const Brahma_String_Paged_List* from[2] = { &(libExternalDepNames[libIdx]), &(libExternalFrameworks[libIdx]) };
                Brahma_String_Paged_List*       to[2]   = { &externalDeps, &externalFrameworks };
                for (size_t listIdx = 0; listIdx < 2; listIdx++)
                {
                    for (size_t i = 0; i < from[listIdx]->count; i++)
                    {
                        const char* toAdd = *brahma_index_string_paged_list(from[listIdx], i);

                        bool found = false;
                        for (size_t j = 0; j < to[listIdx]->count; j++)
                        {
                            if (strcmp(toAdd, *brahma_index_string_paged_list(to[listIdx], j)) == 0)
                            {
                                found = true;
                                break;
                            }
                        }

                        if (!found)
                        {
                            brahma_append_string_to_paged_list(to[listIdx], toAdd);
                        }
                    }
                }
            }

            brahma_reserve_string_array_list_capacity(args, 16);

            brahma_append_string_to_array_list(args,
                (out->type == BRAHMA_PACKAGE_OUTPUT_TYPE_STATIC_LIBRARY) ? staticLinkerPath : cxxCompilerPath);

            const char* outputPrefix = NULL;
            const char* extension = NULL;
            switch (out->type)
            {
                case BRAHMA_PACKAGE_OUTPUT_TYPE_EXECUTABLE:
                    outputPrefix = "";
                    extension = (ex.platform == BRAHMA_PLATFORM_WINDOWS) ? ".exe" : "";
                    break;
                case BRAHMA_PACKAGE_OUTPUT_TYPE_DYNAMIC_LIBRARY:
                    outputPrefix = (ex.platform == BRAHMA_PLATFORM_WINDOWS) ? "" : "lib";
                    extension = (ex.platform == BRAHMA_PLATFORM_WINDOWS) ? ".dll" :
                                (ex.platform == BRAHMA_PLATFORM_OSX || ex.platform == BRAHMA_PLATFORM_IOS) ? ".dylib" : ".so";
                    break;
                case BRAHMA_PACKAGE_OUTPUT_TYPE_STATIC_LIBRARY:
                    outputPrefix = (ex.platform == BRAHMA_PLATFORM_WINDOWS) ? "" : "lib";
                    extension = (ex.platform == BRAHMA_PLATFORM_WINDOWS) ? ".lib" : ".a";
                    break;
                default:
                    extension = ".unknown";
                    break;
            }

            // <Package>.<ext> for the first output, <Package>-<PrimaryLibrary>.<ext> for the others
            char* output = (outputIdx == 0)
                ? brahma_sprintf("%s/%s%s%s", ex.outputDir, outputPrefix, selectedPkg->name, extension)
                : brahma_sprintf("%s/%s%s-%s%s", ex.outputDir, outputPrefix, selectedPkg->name, libDefs.data[out->primaryLibIdx].name, extension);
            out->path = output;

            if (out->type == BRAHMA_PACKAGE_OUTPUT_TYPE_STATIC_LIBRARY)
            {
                if (ex.platform == BRAHMA_PLATFORM_WINDOWS)
                {
                    brahma_append_string_to_array_list(args, "/Brepro");
                    brahma_append_string_to_array_list(args, "/nologo");
                    brahma_append_string_to_array_list(args, brahma_sprintf("/OUT:%s", output));
                }
                else
                {
                    brahma_append_string_to_array_list(args, "rcs");
                    brahma_append_string_to_array_list(args, output);
                }

                for (size_t i = 0; i < objects.count; i++)
                {
                    brahma_append_string_to_array_list(args, objects.data[i]);
                }
            }
            else // executable or dynamic library
            {
                for (size_t i = 0; i < commonCxxArgs.count; i++)
                {
                    brahma_append_string_to_array_list(args, commonCxxArgs.data[i]);
                }

                for (size_t i = 0; i < objects.count; i++)
                {
                    brahma_append_string_to_array_list(args, objects.data[i]);
                }

                if (ex.platform == BRAHMA_PLATFORM_WINDOWS)
                {
                    brahma_append_string_to_array_list(args, brahma_sprintf("/Fe%s", output));
                    if (ex.flags & BRAHMA_ARGS_FLAG_DEBUG)
                    {
                        brahma_append_string_to_array_list(args, "/DEBUG");
                        brahma_append_string_to_array_list(args,
                            brahma_sprintf("/Fd%s/%.*s.pdb", ex.outputDir, (int) (strlen(output) - strlen(extension)), output));
                    }

                    brahma_append_string_to_array_list(args, brahma_sprintf("/Fo%s/", ex.intermediateOutputDir));

                    for (size_t i = 0; i < externalDeps.count; i++)
                    {
                        const char* dep = *brahma_index_string_paged_list(&externalDeps, i);
                        brahma_append_string_to_array_list(args, dep);
                    }
                }
                else
                {
                    brahma_append_string_to_array_list(args, "-o");
                    brahma_append_string_to_array_list(args, output);

                    brahma_append_string_to_array_list(args, brahma_sprintf("-L%s", staticLinkLibDir));
                    for (size_t i = 0; i < externalDeps.count; i++)
                    {
                        const char* dep = *brahma_index_string_paged_list(&externalDeps, i);
                        const char* arg = brahma_sprintf("-l%s", dep);
                        brahma_append_string_to_array_list(args, arg);
                    }

                    if (ex.platform == BRAHMA_PLATFORM_LINUX)
                    {
                        brahma_append_string_to_array_list(args, "-Wl,-rpath,$ORIGIN");
                    }
                    else if (ex.platform == BRAHMA_PLATFORM_OSX)
                    {
                        brahma_append_string_to_array_list(args, "-Wl,-rpath,@loader_path");
                    }

                    if (ex.platform == BRAHMA_PLATFORM_OSX || ex.platform == BRAHMA_PLATFORM_IOS)
                    {
                        for (size_t i = 0; i < externalFrameworks.count; i++)
                        {
                            const char* framework = *brahma_index_string_paged_list(&externalFrameworks, i);
                            brahma_append_string_to_array_list(args, "-framework");
                            brahma_append_string_to_array_list(args, framework);
                        }
                    }
                }

                if (out->type == BRAHMA_PACKAGE_OUTPUT_TYPE_DYNAMIC_LIBRARY)
                {
                    if (ex.platform == BRAHMA_PLATFORM_WINDOWS)
                    {
                        brahma_append_string_to_array_list(args, (ex.flags & BRAHMA_ARGS_FLAG_DEBUG) ? "/LDd" : "/LD");
                    }
                    else
                    {
                        brahma_append_string_to_array_list(args, "-shared");
                        if (ex.platform == BRAHMA_PLATFORM_LINUX || ex.platform == BRAHMA_PLATFORM_ANDROID)
                        {
                            brahma_append_string_to_array_list(args, "-fPIC");
                        }
                        if (ex.platform == BRAHMA_PLATFORM_OSX || ex.platform == BRAHMA_PLATFORM_IOS)
                        {
                            brahma_append_string_to_array_list(args, "-dynamiclib");
                        }
                    }
                }

                if (ex.platform == BRAHMA_PLATFORM_WINDOWS)
                {
                    brahma_append_string_to_array_list(args, "/link");
                    brahma_append_string_to_array_list(args, brahma_sprintf("/LIBPATH:%s", staticLinkLibDir));

                    // msvc and windows sdk libs; passed here, so the build needs no vcvars environment
                    const char* archName = BRAHMA_ARCHITECTURE_NAMES[ex.architecture];
                    brahma_append_string_to_array_list(args, brahma_sprintf("/LIBPATH:%s\\lib\\%s", toolchainPath, archName));
                    if (windowsKitPath && windowsKitVersion)
                    {
                        brahma_append_string_to_array_list(args, brahma_sprintf("/LIBPATH:%s/Lib/%s/ucrt/%s", windowsKitPath, windowsKitVersion, archName));
                        brahma_append_string_to_array_list(args, brahma_sprintf("/LIBPATH:%s/Lib/%s/um/%s", windowsKitPath, windowsKitVersion, archName));
                    }

                    brahma_append_string_to_array_list(args, "/LTCG");

                    if (out->type == BRAHMA_PACKAGE_OUTPUT_TYPE_EXECUTABLE && windowsManifestPath)
                    {
                        brahma_append_string_to_array_list(args, "/MANIFEST:embed");
                        brahma_append_string_to_array_list(args, brahma_sprintf("/MANIFESTINPUT:%s", windowsManifestPath));
                    }
                }
            }

            // every external dep of the package is checked, not only this output's
            out->linkSkipped = !brahma_link_needs_rebuild(previousRun, outputIdx, outputUnitRebuilt, args,
                externalDepStats.data, externalDepStats.count, output);
            if (out->linkSkipped)
            {
                brahma_log(BRAHMA_LOG_INFO "'%s' is up to date.\n", output);
            }
            else
            {
                allLinksSkipped = false;

                // `ar` just adds to it, it needs to be cleaned
                if (out->type == BRAHMA_PACKAGE_OUTPUT_TYPE_STATIC_LIBRARY)
                    remove(output);

                out->linkProcess = brahma_start_process(*args, NULL);
            }
        }

        PROFILE_SECTION_END("start link processes");
    }

    // wait for link processes; every one, even after one fails
    if (!failed)
    {
        for (size_t outputIdx = 0; outputIdx < outputCount; outputIdx++)
        {
            Brahma_Output* out    = &(outputs[outputIdx]);
            const char*    output = out->path;

            char* outputFromProcess = NULL;
            if (out->linkSkipped)
            {
                out->linkSucceeded = true;
            }
            else if (!out->linkProcess)
            {
                brahma_log(BRAHMA_LOG_ERROR "Failed to start link process for '%s'.\n", output);
                failed = true;
            }
            else if (0 != brahma_wait_for_process(out->linkProcess, &outputFromProcess))
            {
                brahma_log("--------------------------------------------------------\n");
                brahma_log(BRAHMA_LOG_ERROR "Failed to link '%s'.\n", output);
                brahma_log("--------------------------------------------------------\n");
                brahma_log("Command: ");
                for (size_t k = 0; k < out->linkArgs.count; k++)
                    brahma_log("%s ", out->linkArgs.data[k]);
                brahma_log("\n");
                brahma_log("--------------------------------------------------------\n");
                brahma_log("%s", outputFromProcess);
                brahma_log("--------------------------------------------------------\n");
                failed = true;
            }
            else
            {
                brahma_log(BRAHMA_LOG_SUCCESS "Linked '%s' successfully.\n", output);
                out->linkSucceeded = true;
            }
        }

        PROFILE_SECTION_END("end link processes");
    }

    // wait for the "files to copy"; the output might need them to run
    if (filesToCopyCount)
    {
        brahma_wait_for_jobs(filesToCopyHandle);

        for (size_t i = 0; i < filesToCopyCount; i++)
        {
            if (!copiedFiles[i].success) failed = true;
        }

        PROFILE_SECTION_END("wait for copy dependencies");
    }

    // wait for .clangd
    brahma_wait_for_jobs(clangdHandle);
    if (!clangdWritten) failed = true;

    PROFILE_SECTION_END("wait for .clangd");

    // record this run for the next one, unless it matched the previous one exactly; drained at shutdown
    bool anyFileCopied = (copiedFiles == NULL);
    size_t recordedFileCount = 0;
    for (size_t i = 0; i < filesToCopyCount; i++)
    {
        if (copiedFiles[i].copied || !copiedFiles[i].recorded) anyFileCopied = true;
        if (copiedFiles[i].recorded) recordedFileCount++;
    }

    bool nothingChanged = !failed && previousRun->valid && !anyLibraryChanged && !anyUnitRebuilt && allLinksSkipped && !anyFileCopied
        && recordedFileCount == previousRun->header.copiedFiles.count;
    if (libsScanned && nothingChanged)
    {
        brahma_log(BRAHMA_LOG_INFO "Nothing changed; kept '%s'.\n", previousRunPath);
    }
    else if (libsScanned)
    {
        Brahma_Write_Previous_Job job;
        job.path               = previousRunPath;
        job.flags              = ex.flags;
        job.platform           = selectedPkg->platform;
        job.architecture       = selectedPkg->architecture;
        job.packageName        = selectedPkg->name;
        job.packageDefinitions = &selectedPkg->definitions;
        job.graph              = graph;
        job.compileUnits       = compileUnits.data;
        job.compileUnitCount   = compileUnits.count;
        job.compileArgs        = allCompileArgs.data;
        job.outputs            = outputs;
        job.outputCount        = linksReached ? outputCount : 0; // no link records if the links weren't reached
        job.externalDeps       = externalDepStats.data;
        job.externalDepCount   = externalDepStats.count;
        job.copiedFiles        = copiedFiles;
        job.copiedFileCount    = filesToCopyCount;
        job.embeddedFiles      = embeddedFiles;

        Brahma_Job_Handle noDependency = { 0 };
        brahma_queue_write_previous_job(&job, noDependency);

        PROFILE_SECTION_END("queue write previous");
    }

    // run the first output
    if (!failed && (ex.flags & BRAHMA_ARGS_FLAG_RUN))
    {
        const char*                output     = outputs[0].path;
        Brahma_Package_Output_Type outputType = outputs[0].type;

        int exitCode = 0;
        if (outputType == BRAHMA_PACKAGE_OUTPUT_TYPE_EXECUTABLE)
        {
            Brahma_String_Array_List runArgs = { NULL, 0, 0 };
            brahma_reserve_string_array_list_capacity(&runArgs, (size_t) ex.runArgCount + 1);
            brahma_append_string_to_array_list(&runArgs, output);
            for (int i = 0; i < ex.runArgCount; i++)
            {
                brahma_append_string_to_array_list(&runArgs, ex.runArgs[i]);
            }

            brahma_log(BRAHMA_LOG_INFO "Running '%s'.\n", output);

            char* outputFromProcess = NULL;
            Brahma_Process runProcess = brahma_start_process(runArgs, NULL);
            if (!runProcess)
            {
                brahma_log(BRAHMA_LOG_ERROR "Failed to start '%s'.\n", output);
                failed = true;
            }
            else
            {
                exitCode = brahma_wait_for_process(runProcess, &outputFromProcess);
                brahma_log("%s", outputFromProcess);
            }
        }
        else if (outputType == BRAHMA_PACKAGE_OUTPUT_TYPE_DYNAMIC_LIBRARY)
        {
            int (*entryPoint)(char** argv, int argc) = NULL;

            Brahma_Dynamic_Library library = brahma_load_dynamic_library(output);
            if (!library)
            {
                brahma_log(BRAHMA_LOG_ERROR "Failed to load '%s'.\n", output);
                failed = true;
            }

            if (!failed)
            {
                void* symbol = brahma_find_dynamic_library_symbol(library, ex.runEntryPoint);
                if (!symbol)
                {
                    brahma_log(BRAHMA_LOG_ERROR "No entry point named '%s' found in '%s'.\n", ex.runEntryPoint, output);
                    failed = true;
                }
                else
                {
                    static_assert(sizeof(symbol) == sizeof(entryPoint), "function and data pointers must be the same size");
                    memcpy(&entryPoint, &symbol, sizeof(entryPoint));
                }
            }

            if (!failed)
            {
                char** runArgv = (char**) brahma_push_memory(((size_t) ex.runArgCount + 2) * sizeof(char*), sizeof(char*));
                runArgv[0] = (char*) output;
                for (int i = 0; i < ex.runArgCount; i++)
                {
                    runArgv[i + 1] = ex.runArgs[i];
                }
                runArgv[ex.runArgCount + 1] = NULL;

                brahma_log(BRAHMA_LOG_INFO "Running '%s' from '%s'.\n", ex.runEntryPoint, output);
                fflush(stdout);

                exitCode = entryPoint(runArgv, ex.runArgCount + 1);

                fflush(stdout);
            }

            brahma_unload_dynamic_library(library);
        }

        if (!failed)
        {
            if (ex.outRunExitCode) *ex.outRunExitCode = exitCode;

            if (exitCode == 0) brahma_log(BRAHMA_LOG_SUCCESS "'%s' exited with code 0.\n", selectedPkg->name);
            else               brahma_log(BRAHMA_LOG_ERROR   "'%s' exited with code %d.\n", selectedPkg->name, exitCode);
        }

        PROFILE_SECTION_END("run");
    }

    brahma_shutdown_job_system();

    Brahma_Memory_Usage_Report report = brahma_shutdown_internal_allocator();

    PROFILE_SECTION_END("shutdown");

    brahma_log(BRAHMA_LOG_PROFILE "Total execution time: %.2f ms.\n", (double) (brahma_get_time_monotonic() - startTime) / 1000000.0);

    {
        #define BYTE_PRINTER(varName) \
            double varName = (double) report.varName; \
            uint8_t varName##Power = 0; \
            while (varName >= 1024.0) { varName /= 1024.0; varName##Power++; } \
            const char* varName##Unit = sizeUnits[varName##Power];

        static const char* sizeUnits[] = { "B", "KiB", "MiB", "GiB", "TiB" };

        BYTE_PRINTER(totalAllocated);
        BYTE_PRINTER(totalUsed);
        BYTE_PRINTER(totalUnused);
        BYTE_PRINTER(totalWasted);

        brahma_log(BRAHMA_LOG_PROFILE "Memory usage: %.2f %s allocated, %.2f %s used, %.2f %s unused, %.2f %s wasted (to alignment, paging, fragmentation, etc.).\n",
            totalAllocated, totalAllocatedUnit, totalUsed, totalUsedUnit, totalUnused, totalUnusedUnit, totalWasted, totalWastedUnit);

        #undef BYTE_PRINTER
    }

    if (failed)
    {
        brahma_log(BRAHMA_LOG_ERROR "FAILED!\n");
    }
    else
    {
        brahma_log(BRAHMA_LOG_SUCCESS "SUCCESS!\n");
    }

    brahma_shutdown_internal_logger();

    return !failed;
}

void brahma_add_compile_unit(
    Brahma_Compile_Unit_Array_List* units,
    Brahma_String_Array_List* allArgs,
    const Brahma_String_Array_List* args,
    const char* objectPath,
    uint16_t libIdx,
    Brahma_Compile_Unit_Kind kind,
    bool rebuild)
{
    Brahma_Compile_Unit unit;
    unit.objectPath = objectPath;
    unit.args.start = (uint16_t) allArgs->count;
    unit.args.count = (uint16_t) args->count;
    unit.process    = rebuild ? brahma_start_process(*args, NULL) : NULL;
    unit.libIdx     = libIdx;
    unit.kind       = kind;
    unit.rebuilt    = rebuild;
    unit.succeeded  = !rebuild;
    brahma_append_compile_unit_to_array_list(units, unit);

    for (size_t i = 0; i < args->count; i++)
        brahma_append_string_to_array_list(allArgs, args->data[i]);
}

BRAHMA_IMPL_JOB(read_file, Brahma_Read_File_Job)
{
    *data->outRead = brahma_read_file(data->path, data->outContents, data->outSize);
}

BRAHMA_IMPL_JOB(copy_file, Brahma_Copy_File_Job)
{
    char* srcPath = brahma_sprintf("%s/%s", data->libOwningDir, data->fileToCopy.key);
    char* dstPath = brahma_sprintf("%s/%s", data->outputDir, data->fileToCopy.value);

    Brahma_Copied_File* result = data->result;
    memset(result, 0, sizeof(*result));
    result->srcPath = srcPath;
    result->dstPath = data->fileToCopy.value;

    bool snapshotted = brahma_get_file_info(srcPath, &result->size, &result->modificationTime)
        && brahma_read_file_prefix(srcPath, (result->size < BRAHMA_COPIED_FILE_PREFIX_SIZE) ? (size_t) result->size : BRAHMA_COPIED_FILE_PREFIX_SIZE,
            &result->prefix, &result->prefixSize);

    // the previous run copied the same file to the same place, and the copy is still there
    bool upToDate = false;
    const Brahma_Previous_Run* previous = data->previous;
    for (uint32_t i = 0; snapshotted && previous->valid && i < previous->header.copiedFiles.count; i++)
    {
        const Brahma_Previous_Run_Copied_File* record = &(previous->copiedFiles[i]);
        if (!brahma_previous_run_string_equals(previous, record->sourceView, result->srcPath)
            || !brahma_previous_run_string_equals(previous, record->destinationView, result->dstPath))
            continue;

        uint64_t dstSize = 0, dstModificationTime = 0;
        upToDate = record->size == result->size && record->modificationTime == result->modificationTime
            && brahma_previous_run_text_equals(previous->textDump, previous->views[record->prefixView], result->prefix, result->prefixSize)
            && brahma_get_file_info(dstPath, &dstSize, &dstModificationTime) && dstSize == result->size;
        break;
    }

    result->copied   = !upToDate;
    result->success  = upToDate || brahma_copy_file(srcPath, dstPath);
    result->recorded = snapshotted && result->success;

    if (upToDate)
        brahma_log(BRAHMA_LOG_INFO "'%s' is up to date.\n", dstPath);
    else if (result->success)
        brahma_log(BRAHMA_LOG_SUCCESS "Copied dependency '%s' to '%s' successfully.\n", srcPath, dstPath);
    else
        brahma_log(BRAHMA_LOG_ERROR "Failed to write to destination file for copying dependency '%s' to '%s'.\n", srcPath, dstPath);
}

bool brahma_write_embedded_file_text(const char* path, const char* text, const uint8_t* bytes, size_t byteCount, const char* textAfterBytes)
{
    char* tmpPath = brahma_sprintf("%s.tmp", path);
    FILE* file    = fopen(tmpPath, "w");
    if (!file) return false;

    bool success = (fputs(text, file) >= 0);

    // 16 bytes per line: "    0xAB, 0xCD, ..."
    static const char hexDigits[] = "0123456789ABCDEF";
    char line[4 + 16 * 6];
    for (size_t i = 0; success && i < byteCount; i += 16)
    {
        size_t end    = (byteCount - i < 16) ? byteCount : (i + 16);
        char*  cursor = line;
        memcpy(cursor, "    ", 4); cursor += 4;
        for (size_t j = i; j < end; j++)
        {
            cursor[0] = '0'; cursor[1] = 'x';
            cursor[2] = hexDigits[bytes[j] >> 4]; cursor[3] = hexDigits[bytes[j] & 15];
            cursor[4] = ','; cursor[5] = ' ';
            cursor += 6;
        }
        cursor[-1] = '\n';
        success = (fwrite(line, 1, (size_t) (cursor - line), file) == (size_t) (cursor - line));
    }

    success = success && (fputs(textAfterBytes, file) >= 0);
    success = (fclose(file) == 0) && success;
    success = success && brahma_replace_file(tmpPath, path);
    if (!success) remove(tmpPath);
    return success;
}

BRAHMA_IMPL_JOB(embed_file, Brahma_Embed_File_Job)
{
    const char* variable   = data->entry.value;
    char*       srcPath    = brahma_sprintf("%s/%s", data->lib->owningDir, data->entry.key);
    char*       headerPath = brahma_sprintf("%s/%sEmbeddedFile_%s.h", data->intermediateDir, data->lib->name, variable);
    char*       sourcePath = brahma_sprintf("%s/%sEmbeddedFile_%s.c", data->intermediateDir, data->lib->name, variable);

    Brahma_Embedded_File_Result* result = data->result;
    memset(result, 0, sizeof(*result));
    result->changed = true;

    bool snapshotted = brahma_get_file_info(srcPath, &result->size, &result->modificationTime)
        && brahma_read_file_prefix(srcPath, (result->size < BRAHMA_COPIED_FILE_PREFIX_SIZE) ? (size_t) result->size : BRAHMA_COPIED_FILE_PREFIX_SIZE,
            &result->prefix, &result->prefixSize);
    if (!snapshotted)
    {
        brahma_log(BRAHMA_LOG_ERROR "Failed to read embedded file '%s' of library '%s'.\n", srcPath, data->lib->name);
        return;
    }

    const Brahma_Previous_Run* previous = data->previous;
    for (uint32_t libIdx = 0; previous->valid && libIdx < previous->header.libraries.count; libIdx++)
    {
        const Brahma_Previous_Run_Library* libRecord = &(previous->libraries[libIdx]);
        if (!brahma_previous_run_string_equals(previous, libRecord->nameView, data->lib->name)) continue;

        for (uint32_t i = libRecord->embeddedFiles.first; i < libRecord->embeddedFiles.first + libRecord->embeddedFiles.count; i++)
        {
            const Brahma_Previous_Run_Embedded_File* record = &(previous->embeddedFiles[i]);
            if (!brahma_previous_run_string_equals(previous, record->variableView, variable)) continue;

            result->changed = !(record->size == result->size && record->modificationTime == result->modificationTime
                && brahma_previous_run_string_equals(previous, record->pathView, data->entry.key)
                && brahma_previous_run_text_equals(previous->textDump, previous->views[record->prefixView], result->prefix, result->prefixSize));
            break;
        }
        break;
    }

    uint64_t generatedSize = 0, generatedModificationTime = 0;
    bool upToDate = !result->changed
        && brahma_get_file_info(headerPath, &generatedSize, &generatedModificationTime)
        && brahma_get_file_info(sourcePath, &generatedSize, &generatedModificationTime);

    if (upToDate)
    {
        brahma_log(BRAHMA_LOG_INFO "'%s' is up to date.\n", sourcePath);
        result->success  = true;
        result->recorded = true;
        return;
    }

    const uint8_t* contents     = result->prefix;
    size_t         contentsSize = result->prefixSize;
    if (result->size > result->prefixSize && !brahma_read_file(srcPath, &contents, &contentsSize))
    {
        brahma_log(BRAHMA_LOG_ERROR "Failed to read embedded file '%s' of library '%s'.\n", srcPath, data->lib->name);
        return;
    }

    char* headerText = brahma_sprintf(
        "// This file is auto-generated by Brahma. Do not edit manually.\n"
        "#pragma once\n\n"
        "#ifndef BRAHMA_EMBEDDED_FILE_DEFINED\n"
        "#define BRAHMA_EMBEDDED_FILE_DEFINED\n"
        "#ifdef _MSC_VER\n"
        "#pragma warning(push)\n"
        "#pragma warning(disable: 4820) // the padding after `size` on 64-bit targets (/Wall)\n"
        "#endif\n"
        "typedef struct Brahma_Embedded_File { const unsigned char* data; int size; } Brahma_Embedded_File;\n"
        "#ifdef _MSC_VER\n"
        "#pragma warning(pop)\n"
        "#endif\n"
        "#endif\n\n"
        "#ifdef __cplusplus\n"
        "extern \"C\" {\n"
        "#endif\n\n"
        "extern const Brahma_Embedded_File %s;\n\n"
        "#ifdef __cplusplus\n"
        "}\n"
        "#endif\n", variable);

    const char* sourceText = contentsSize
        ? brahma_sprintf(
            "// This file is auto-generated by Brahma. Do not edit manually.\n\n"
            "#include \"%s\"\n\n"
            "static _Alignas(16) const unsigned char %s_Data[%zu] =\n"
            "{\n", headerPath, variable, contentsSize)
        : brahma_sprintf(
            "// This file is auto-generated by Brahma. Do not edit manually.\n\n"
            "#include \"%s\"\n\n"
            "const Brahma_Embedded_File %s = { .data = 0, .size = 0 };\n", headerPath, variable);

    const char* sourceTextAfterBytes = contentsSize
        ? brahma_sprintf("};\n\nconst Brahma_Embedded_File %s = { .data = %s_Data, .size = (int) sizeof(%s_Data) };\n", variable, variable, variable)
        : "";

    result->success = brahma_write_embedded_file_text(headerPath, headerText, NULL, 0, "")
        && brahma_write_embedded_file_text(sourcePath, sourceText, contents, contentsSize, sourceTextAfterBytes);
    result->recorded = result->success;

    if (result->success)
        brahma_log(BRAHMA_LOG_SUCCESS "Embedded '%s' as '%s' (%zu bytes).\n", srcPath, variable, contentsSize);
    else
        brahma_log(BRAHMA_LOG_ERROR "Failed to write '%s' for embedded file '%s' of library '%s'.\n", sourcePath, srcPath, data->lib->name);
}

BRAHMA_IMPL_JOB(write_package_definitions, Brahma_Write_Package_Definitions_Job)
{
    FILE* file = fopen(data->path, "w");
    if (!file)
    {
        *data->success = false;
        brahma_log(BRAHMA_LOG_ERROR "Failed to write package definitions to '%s'.\n", data->path);
        return;
    }

    fprintf(file, "// This file is auto-generated by Brahma. Do not edit manually.\n");
    fprintf(file, "#pragma once\n\n");

    fprintf(file, "#define BRAHMA_PACKAGE_NAME \"%s\"\n", data->packageName);

    for (size_t i = 0; i < data->definitions->count; i++)
    {
        const Brahma_String_KVP* define = brahma_index_definition_paged_list(data->definitions, i);
        fprintf(file, "\n#undef %s\n", define->key);
        fprintf(file, "#define %s %s\n", define->key, define->value);
    }

    *data->success = (fclose(file) == 0);
    if (!*data->success)
        brahma_log(BRAHMA_LOG_ERROR "Failed to write package definitions to '%s'.\n", data->path);
}

BRAHMA_IMPL_JOB(write_library_definitions, Brahma_Write_Library_Definitions_Job)
{
    const Brahma_Library_Graph* graph = data->graph;
    const Brahma_Library*       lib   = &(graph->libs[data->libIdx]);

    struct
    {
        const char*                         fileName;
        const Brahma_Definition_Paged_List* definitions;
        bool                                isInternal;
    } toProcess[2];

    toProcess[0].fileName    = "Interface";
    toProcess[0].definitions = &lib->interfaceDefinitions;
    toProcess[0].isInternal  = false;

    toProcess[1].fileName    = "Internal";
    toProcess[1].definitions = &lib->internalDefinitions;
    toProcess[1].isInternal  = true;

    *data->success = true;

    for (size_t i = 0; i < (sizeof(toProcess) / sizeof(toProcess[0])); i++)
    {
        char* path = brahma_sprintf("%s/%s%sLibDefinitions.h", data->intermediateDir, lib->name, toProcess[i].fileName);

        FILE* file = fopen(path, "w");
        if (!file)
        {
            *data->success = false;
            brahma_log(BRAHMA_LOG_ERROR "Failed to write library definitions to '%s'.\n", path);
            continue;
        }

        fprintf(file, "// This file is auto-generated by Brahma. Do not edit manually.\n");
        fprintf(file, "#pragma once\n\n");
        fprintf(file, "#include \"%s\"\n", data->packageDefinitionsPath);

        // write the dependency paths; the internal file sees the same libraries as the include paths
        // (interface + internal deps), so an internal dependency's interface definitions reach the code
        // that includes its headers
        {
            const uint16_t*   deps     = toProcess[i].isInternal ? graph->allDeps : graph->interfaceDeps;
            Brahma_Data_Chunk depChunk = toProcess[i].isInternal ? graph->allDepChunks[data->libIdx] : graph->interfaceDepChunks[data->libIdx];
            for (size_t j = depChunk.start; j < (size_t) (depChunk.start + depChunk.count); j++)
                fprintf(file, "#include \"%s/%sInterfaceLibDefinitions.h\"\n", data->intermediateDir, graph->libs[deps[j]].name);
        }

        if (toProcess[i].isInternal)
        {
            fprintf(file, "#include \"%s/%sInterfaceLibDefinitions.h\"\n", data->intermediateDir, lib->name);
        }
        else
        {
            // depends only on the variable names, so content changes leave this header untouched
            for (size_t j = 0; j < lib->embeddedFiles.count; j++)
            {
                const Brahma_String_KVP* entry = brahma_index_definition_paged_list(&lib->embeddedFiles, j);
                fprintf(file, "#include \"%s/%sEmbeddedFile_%s.h\"\n", data->intermediateDir, lib->name, entry->value);
            }
        }

        const Brahma_Definition_Paged_List* definitions = toProcess[i].definitions;
        for (size_t j = 0; j < definitions->count; j++)
        {
            const Brahma_String_KVP* define = brahma_index_definition_paged_list(definitions, j);
            fprintf(file, "\n#undef %s\n", define->key);
            fprintf(file, "#define %s %s\n", define->key, define->value);
        }

        if (fclose(file) != 0)
        {
            *data->success = false;
            brahma_log(BRAHMA_LOG_ERROR "Failed to write library definitions to '%s'.\n", path);
        }
    }
}

BRAHMA_IMPL_JOB(write_clangd, Brahma_Write_Clangd_Job)
{
    brahma_log("Generating .clangd configuration file for clangd at '%s'.\n", data->clangdOutputDir);

    char* clangdConfigPath = brahma_sprintf("%s/.clangd", data->clangdOutputDir);
    FILE* clangdConfigFile = fopen(clangdConfigPath, "w");
    bool fileWriteFailed = true; // until the file is closed successfully
    if (clangdConfigFile)
    {
        fprintf(clangdConfigFile, "CompileFlags:\n");
        fprintf(clangdConfigFile, "  Add:\n");
        fprintf(clangdConfigFile, "    - -D__INTELLISENSE__\n");
        fprintf(clangdConfigFile, "    - -DBRAHMA_EXEC\n");

        #define CLANGD_ARCH_SUFFIX ""
        #if defined(_M_IX86) || defined(__i386__)
            #define CLANGD_ARCH "i686"
        #elif defined(_M_X64) || defined(__x86_64__)
            #define CLANGD_ARCH "x86_64"
        #elif defined(_M_ARM) || defined(__arm__)
            #define CLANGD_ARCH "armv7"
            #ifdef __linux__
                #undef CLANGD_ARCH_SUFFIX
                #define CLANGD_ARCH_SUFFIX "eabihf" // linux's 32-bit arm abi: hard-float calling convention
            #endif
        #elif defined(_M_ARM64) || defined(__aarch64__)
            #ifdef __APPLE__
                #define CLANGD_ARCH "arm64" // apple's triples spell aarch64 this way
            #else
                #define CLANGD_ARCH "aarch64"
            #endif
        #else
            #define CLANGD_ARCH "unknown_arch"
        #endif

        #if defined(_WIN32)
        {
            fprintf(clangdConfigFile, "    - -D_DEBUG\n");
            fprintf(clangdConfigFile, "    - --target=" CLANGD_ARCH "-pc-windows-msvc\n");
            fprintf(clangdConfigFile, "    - -fms-compatibility\n");
            fprintf(clangdConfigFile, "    - -fms-extensions\n");
        }
        #elif defined(__linux__)
        {
            fprintf(clangdConfigFile, "    - -DDEBUG\n");
            fprintf(clangdConfigFile, "    - -D_GNU_SOURCE\n");
            fprintf(clangdConfigFile, "    - --target=" CLANGD_ARCH "-pc-linux-gnu" CLANGD_ARCH_SUFFIX "\n");
        }
        #elif defined(__APPLE__)
        {
            fprintf(clangdConfigFile, "    - -DDEBUG\n");
            fprintf(clangdConfigFile, "    - -D_DARWIN_C_SOURCE\n");
            fprintf(clangdConfigFile, "    - --target=" CLANGD_ARCH "-apple-darwin\n");
        }
        #endif

        #if defined(_M_IX86) || defined(__i386__) || defined(_M_X64) || defined(__x86_64__)
            for (size_t i = 0; i < BRAHMA_ARRAY_COUNT(BRAHMA_X86_AVX2_FLAGS); i++)
                fprintf(clangdConfigFile, "    - %s\n", BRAHMA_X86_AVX2_FLAGS[i]);
        #endif

        #undef CLANGD_ARCH_SUFFIX
        #undef CLANGD_ARCH
        fprintf(clangdConfigFile,
            "Diagnostics:\n"
            "  UnusedIncludes: None\n"
        );

        const Brahma_Library_Graph* graph = data->graph;
        for (size_t libIdx = 0; libIdx < graph->libCount; libIdx++)
        {
            const Brahma_Library* lib = &(graph->libs[libIdx]);

            fprintf(clangdConfigFile,
                "---\n"
                "If:\n"
                "  PathMatch: .*/%s/Internal/.*\n"
                "CompileFlags:\n"
                "  Add:\n"
                "    - -include\n"
                "    - %s\n"
                "",
                lib->name,
                brahma_sprintf("%s/%sInternalLibDefinitions.h", data->intermediateDir, lib->name)
            );

            if (graph->scans[libIdx].interfacePath)
                fprintf(clangdConfigFile, "    - -I%s\n", graph->scans[libIdx].interfacePath);

            fprintf(clangdConfigFile,
                "---\n"
                "If:\n"
                "  PathMatch: .*/%s/Interface/.*\n"
                "CompileFlags:\n"
                "  Add:\n"
                "    - -include\n"
                "    - %s\n"
                "",
                lib->name,
                brahma_sprintf("%s/%sInterfaceLibDefinitions.h", data->intermediateDir, lib->name)
            );

            Brahma_Data_Chunk interfaceDepsChunk = graph->interfaceDepChunks[libIdx];
            if (interfaceDepsChunk.count)
            {
                fprintf(clangdConfigFile,
                    "---\n"
                    "If:\n"
                    "  PathMatch: .*/%s/Interface/.*\n"
                    "CompileFlags:\n"
                    "  Add:\n"
                    "",
                    lib->name
                );

                for (size_t i = interfaceDepsChunk.start; i < (size_t) (interfaceDepsChunk.start + interfaceDepsChunk.count); i++)
                {
                    const char* depInterfacePath = graph->scans[graph->interfaceDeps[i]].interfacePath;
                    if (depInterfacePath)
                        fprintf(clangdConfigFile, "    - -I%s\n", depInterfacePath);
                }
            }

            Brahma_Data_Chunk allDepsChunk = graph->allDepChunks[libIdx];
            if (allDepsChunk.count)
            {
                fprintf(clangdConfigFile,
                    "---\n"
                    "If:\n"
                    "  PathMatch: .*/%s/Internal/.*\n"
                    "CompileFlags:\n"
                    "  Add:\n"
                    "",
                    lib->name
                );

                for (size_t i = allDepsChunk.start; i < (size_t) (allDepsChunk.start + allDepsChunk.count); i++)
                {
                    const char* depInterfacePath = graph->scans[graph->allDeps[i]].interfacePath;
                    if (depInterfacePath)
                        fprintf(clangdConfigFile, "    - -I%s\n", depInterfacePath);
                }
            }
        }

        bool objC = (data->platform == BRAHMA_PLATFORM_OSX || data->platform == BRAHMA_PLATFORM_IOS);

        fprintf(clangdConfigFile,
            "---\n"
            "If:\n"
            "  PathMatch: .*\\.(cc|cpp|cxx)$\n"
            "CompileFlags:\n"
            "  Add:\n"
            "    - -xc++\n"
            "    - -std=c++20\n"
            "    - -fno-exceptions\n"
            "    - -fno-rtti\n"
        );

        if (objC)
        {
            fprintf(clangdConfigFile,
                "    - -x\n"
                "    - objective-c++\n"
            );
        }

        fprintf(clangdConfigFile,
            "---\n"
            "If:\n"
            "  PathMatch: .*\\.(h|c)$\n"
            "CompileFlags:\n"
            "  Add:\n"
            "    - -xc\n"
            "    - -std=c11\n"
        );

        if (objC)
        {
            fprintf(clangdConfigFile,
                "    - -x\n"
                "    - objective-c\n"
            );
        }

        fileWriteFailed = (fclose(clangdConfigFile) != 0);
    }

    *data->success = !fileWriteFailed;

    if (fileWriteFailed)
    {
        brahma_log(BRAHMA_LOG_ERROR "Failed to write .clangd config file to '%s'.\n", clangdConfigPath);
    }
    else
    {
        brahma_log(BRAHMA_LOG_SUCCESS "Wrote .clangd config file to '%s' successfully.\n", clangdConfigPath);
    }
}

// one unity file: the library's internal definitions, every file of `files`, then (if asked) the embedded files' definitions
static bool brahma_write_unity_file(const char* path, const char* intermediateDir, const Brahma_Library* lib,
    const Brahma_String_Array_List* files, bool withEmbeddedFiles)
{
    FILE* file = fopen(path, "w");
    if (!file) return false;

    fprintf(file, "// This file is auto-generated by Brahma. Do not edit manually.\n\n");
    fprintf(file, "#include \"%s/%sInternalLibDefinitions.h\"\n\n", intermediateDir, lib->name);

    for (size_t i = 0; i < files->count; i++)
        fprintf(file, "#include \"%s\"\n", files->data[i]);

    for (size_t i = 0; withEmbeddedFiles && i < lib->embeddedFiles.count; i++)
    {
        const Brahma_String_KVP* entry = brahma_index_definition_paged_list(&lib->embeddedFiles, i);
        fprintf(file, "#include \"%s/%sEmbeddedFile_%s.c\"\n", intermediateDir, lib->name, entry->value);
    }

    return fclose(file) == 0;
}

BRAHMA_IMPL_JOB(write_unity_files, Brahma_Write_Unity_Files_Job)
{
    const Brahma_Library*      lib    = data->lib;
    const Brahma_Library_Scan* scan   = data->scan;
    Brahma_Unity_Files*        result = data->result;

    result->cPath   = NULL;
    result->cxxPath = NULL;
    result->success = true;

    if (scan->cFiles.count || lib->embeddedFiles.count)
    {
        result->cPath = brahma_sprintf("%s/%sUnity.c", data->intermediateDir, lib->name);
        if (!brahma_write_unity_file(result->cPath, data->intermediateDir, lib, &scan->cFiles, true))
        {
            brahma_log(BRAHMA_LOG_ERROR "Failed to write '%s'.\n", result->cPath);
            result->success = false;
        }
    }

    if (scan->cxxFiles.count)
    {
        result->cxxPath = brahma_sprintf("%s/%sUnity.cpp", data->intermediateDir, lib->name);
        if (!brahma_write_unity_file(result->cxxPath, data->intermediateDir, lib, &scan->cxxFiles, false))
        {
            brahma_log(BRAHMA_LOG_ERROR "Failed to write '%s'.\n", result->cxxPath);
            result->success = false;
        }
    }
}

bool brahma_scan_library_visitor(void* rawPayload, const char* path, bool isDirectory, bool* exploreCurrentDirectory)
{
    Brahma_Scan_Library_Visitor_Payload* payload = (Brahma_Scan_Library_Visitor_Payload*) rawPayload;
    if (isDirectory)
        return true;

    Brahma_File_Snapshot snapshot;
    snapshot.relPath = path + payload->owningDirLength + 1;
    if (!brahma_get_file_info(path, &snapshot.size, &snapshot.modificationTime))
    {
        brahma_log(BRAHMA_LOG_ERROR "Failed to stat '%s'.\n", path);
        payload->scan->success = false;
    }

    brahma_append_file_snapshot_to_array_list(&payload->scan->files, snapshot);

    if (payload->isInternal && (!payload->onlySource || !strcmp(path, payload->onlySource)))
    {
        if      (brahma_path_has_extension(path, ".c"))   brahma_append_string_to_array_list(&payload->scan->cFiles, path);
        else if (brahma_path_has_extension(path, ".cpp")) brahma_append_string_to_array_list(&payload->scan->cxxFiles, path);
    }

    return true;
}

BRAHMA_IMPL_JOB(scan_library, Brahma_Scan_Library_Job)
{
    Brahma_Library_Scan* scan = data->scan;
    memset(scan, 0, sizeof(*scan));
    scan->success = true;

    Brahma_Scan_Library_Visitor_Payload payload;
    payload.scan            = scan;
    payload.owningDirLength = strlen(data->lib->owningDir);
    payload.isInternal      = false;
    payload.onlySource      = NULL;

    // -quick: every file directly in the owning dir is internal; a quick file is the library's only source
    if (data->lib->quickSource)
    {
        payload.isInternal = true;
        if (strcmp(data->lib->quickSource, data->lib->owningDir)) payload.onlySource = data->lib->quickSource;
        brahma_iterate_directory(data->lib->owningDir, false, &payload, brahma_scan_library_visitor);
        return;
    }

    char* interfacePath = brahma_sprintf("%s/Interface", data->lib->owningDir);
    if (brahma_dir_exists(interfacePath))
    {
        scan->interfacePath = interfacePath;
        brahma_iterate_directory(interfacePath, true, &payload, brahma_scan_library_visitor);
    }

    scan->interfaceFileCount = scan->files.count;

    char* internalPath = brahma_sprintf("%s/Internal", data->lib->owningDir);
    if (brahma_dir_exists(internalPath))
    {
        payload.isInternal = true;
        brahma_iterate_directory(internalPath, true, &payload, brahma_scan_library_visitor);
    }
}

uint32_t brahma_add_previous_run_view(Brahma_Previous_Run_Text* text, const void* source, size_t length)
{
    size_t viewIdx = text->viewCount++;
    if (text->views)
    {
        text->views[viewIdx].offset = (uint32_t) text->size;
        text->views[viewIdx].length = (uint32_t) length;
        text->sources[viewIdx]      = source;
    }

    text->size += length;
    return (uint32_t) viewIdx;
}

uint32_t brahma_add_previous_run_string(Brahma_Previous_Run_Text* text, const char* str)
{
    return brahma_add_previous_run_view(text, str, strlen(str));
}

Brahma_Previous_Run_Range brahma_add_previous_run_definitions(Brahma_Previous_Run_Writer* writer, const Brahma_Definition_Paged_List* definitions)
{
    Brahma_Previous_Run_Range range;
    range.first = (uint32_t) writer->definitionCount;
    range.count = (uint32_t) definitions->count;

    for (size_t i = 0; i < definitions->count; i++)
    {
        const Brahma_String_KVP* define = brahma_index_definition_paged_list(definitions, i);

        Brahma_Previous_Run_Definition record;
        record.keyView   = brahma_add_previous_run_string(&writer->text, define->key);
        record.valueView = brahma_add_previous_run_string(&writer->text, define->value);

        size_t recordIdx = writer->definitionCount++;
        if (writer->definitions) writer->definitions[recordIdx] = record;
    }

    return range;
}

Brahma_Previous_Run_Range brahma_add_previous_run_library_names(
    Brahma_Previous_Run_Writer* writer,
    const Brahma_Library* libs,
    const uint16_t* deps,
    Brahma_Data_Chunk chunk)
{
    Brahma_Previous_Run_Range range;
    range.first = (uint32_t) writer->text.viewCount;
    range.count = chunk.count;

    for (size_t i = chunk.start; i < (size_t) (chunk.start + chunk.count); i++)
        brahma_add_previous_run_string(&writer->text, libs[deps[i]].name);

    return range;
}

void brahma_add_previous_run(Brahma_Previous_Run_Writer* writer, const Brahma_Write_Previous_Job* data)
{
    size_t embeddedFileIdx = 0; // into data->embeddedFiles
    writer->header.packageNameView = brahma_add_previous_run_string(&writer->packageText, data->packageName);
    for (size_t i = 0; i < data->packageDefinitions->count; i++)
    {
        const Brahma_String_KVP* define = brahma_index_definition_paged_list(data->packageDefinitions, i);

        Brahma_Previous_Run_Definition record;
        record.keyView   = brahma_add_previous_run_string(&writer->packageText, define->key);
        record.valueView = brahma_add_previous_run_string(&writer->packageText, define->value);

        size_t recordIdx = writer->packageDefinitionCount++;
        if (writer->packageDefinitions) writer->packageDefinitions[recordIdx] = record;
    }

    const Brahma_Library_Graph* graph = data->graph;
    for (size_t libIdx = 0; libIdx < graph->libCount; libIdx++)
    {
        const Brahma_Library*      lib  = &(graph->libs[libIdx]);
        const Brahma_Library_Scan* scan = &(graph->scans[libIdx]);

        Brahma_Previous_Run_Library record;
        record.nameView             = brahma_add_previous_run_string(&writer->text, lib->name);
        record.owningDirView        = brahma_add_previous_run_string(&writer->text, lib->owningDir);
        record.interfaceDefinitions = brahma_add_previous_run_definitions(writer, &lib->interfaceDefinitions);
        record.internalDefinitions  = brahma_add_previous_run_definitions(writer, &lib->internalDefinitions);
        record.allDeps              = brahma_add_previous_run_library_names(writer, graph->libs, graph->allDeps, graph->allDepChunks[libIdx]);
        record.interfaceDeps        = brahma_add_previous_run_library_names(writer, graph->libs, graph->interfaceDeps, graph->interfaceDepChunks[libIdx]);
        record.files.first          = (uint32_t) writer->fileCount;
        record.files.count          = (uint32_t) scan->files.count;
        record.interfaceFileCount   = (uint32_t) scan->interfaceFileCount;
        record.embeddedFiles.first  = (uint32_t) writer->embeddedFileCount;

        for (size_t i = 0; i < lib->embeddedFiles.count; i++)
        {
            const Brahma_Embedded_File_Result* result = &(data->embeddedFiles[embeddedFileIdx++]);
            if (!result->recorded) continue; // nothing to compare against; generated again next run

            const Brahma_String_KVP* entry = brahma_index_definition_paged_list(&lib->embeddedFiles, i);

            Brahma_Previous_Run_Embedded_File embeddedRecord;
            embeddedRecord.pathView         = brahma_add_previous_run_string(&writer->text, entry->key);
            embeddedRecord.variableView     = brahma_add_previous_run_string(&writer->text, entry->value);
            embeddedRecord.prefixView       = brahma_add_previous_run_view(&writer->text, result->prefix, result->prefixSize);
            embeddedRecord.reserved         = 0;
            embeddedRecord.size             = result->size;
            embeddedRecord.modificationTime = result->modificationTime;

            size_t embeddedRecordIdx = writer->embeddedFileCount++;
            if (writer->embeddedFiles) writer->embeddedFiles[embeddedRecordIdx] = embeddedRecord;
        }

        record.embeddedFiles.count = (uint32_t) writer->embeddedFileCount - record.embeddedFiles.first;

        for (size_t i = 0; i < scan->files.count; i++)
        {
            const Brahma_File_Snapshot* snapshot = &(scan->files.data[i]);

            Brahma_Previous_Run_File fileRecord;
            fileRecord.pathView         = brahma_add_previous_run_string(&writer->text, snapshot->relPath);
            fileRecord.reserved         = 0;
            fileRecord.size             = snapshot->size;
            fileRecord.modificationTime = snapshot->modificationTime;

            size_t fileRecordIdx = writer->fileCount++;
            if (writer->files) writer->files[fileRecordIdx] = fileRecord;
        }

        size_t recordIdx = writer->libraryCount++;
        if (writer->libraries) writer->libraries[recordIdx] = record;
    }

    for (size_t unitIdx = 0; unitIdx < data->compileUnitCount; unitIdx++)
    {
        const Brahma_Compile_Unit* unit = &(data->compileUnits[unitIdx]);

        Brahma_Previous_Run_Compile_Unit record;
        record.libraryIndex   = unit->libIdx;
        record.kind           = unit->kind;
        record.objectPathView = brahma_add_previous_run_string(&writer->text, unit->objectPath);
        record.args.first     = (uint32_t) writer->text.viewCount;
        record.args.count     = unit->args.count;
        record.succeeded      = unit->succeeded;

        for (size_t i = unit->args.start; i < (size_t) (unit->args.start + unit->args.count); i++)
        {
            brahma_add_previous_run_string(&writer->text, data->compileArgs[i]);
        }

        size_t recordIdx = writer->compileUnitCount++;
        if (writer->compileUnits) writer->compileUnits[recordIdx] = record;
    }

    for (size_t outputIdx = 0; outputIdx < data->outputCount; outputIdx++)
    {
        const Brahma_String_Array_List* linkArgs = &(data->outputs[outputIdx].linkArgs);

        Brahma_Previous_Run_Link record;
        record.args.first = (uint32_t) writer->text.viewCount;
        record.args.count = (uint32_t) linkArgs->count;
        record.succeeded  = data->outputs[outputIdx].linkSucceeded;

        for (size_t i = 0; i < linkArgs->count; i++)
        {
            brahma_add_previous_run_string(&writer->text, linkArgs->data[i]);
        }

        size_t recordIdx = writer->linkCount++;
        if (writer->links) writer->links[recordIdx] = record;
    }

    for (size_t i = 0; i < data->externalDepCount; i++)
    {
        const Brahma_External_Dep_Stat* dep = &(data->externalDeps[i]);
        if (!dep->exists) continue; // the link reports it; recording nothing leaves the next run's link dirty

        Brahma_Previous_Run_External_Dep record;
        record.pathView         = brahma_add_previous_run_string(&writer->text, dep->path);
        record.reserved         = 0;
        record.size             = dep->size;
        record.modificationTime = dep->modificationTime;

        size_t recordIdx = writer->externalDepCount++;
        if (writer->externalDeps) writer->externalDeps[recordIdx] = record;
    }

    for (size_t i = 0; i < data->copiedFileCount; i++)
    {
        const Brahma_Copied_File* copiedFile = &(data->copiedFiles[i]);
        if (!copiedFile->recorded) continue; // nothing to compare against; copied again next run

        Brahma_Previous_Run_Copied_File record;
        record.sourceView       = brahma_add_previous_run_string(&writer->text, copiedFile->srcPath);
        record.destinationView  = brahma_add_previous_run_string(&writer->text, copiedFile->dstPath);
        record.prefixView       = brahma_add_previous_run_view(&writer->text, copiedFile->prefix, copiedFile->prefixSize);
        record.reserved         = 0;
        record.size             = copiedFile->size;
        record.modificationTime = copiedFile->modificationTime;

        size_t recordIdx = writer->copiedFileCount++;
        if (writer->copiedFiles) writer->copiedFiles[recordIdx] = record;
    }
}

Brahma_Previous_Run_Array brahma_place_previous_run_array(uint64_t* fileSize, size_t count, size_t recordSize)
{
    *fileSize = (*fileSize + 7) & ~(uint64_t) 7;

    Brahma_Previous_Run_Array array;
    array.offset = (uint32_t) *fileSize;
    array.count  = (uint32_t) count;

    *fileSize += (uint64_t) count * recordSize;
    return array;
}

bool brahma_write_previous_run_bytes(FILE* file, uint64_t* position, uint32_t offset, const void* bytes, size_t size)
{
    static const uint8_t padding[8] = { 0 };
    if (offset > *position)
    {
        size_t paddingSize = (size_t) (offset - *position);
        if (fwrite(padding, 1, paddingSize, file) != paddingSize) return false;
        *position += paddingSize;
    }

    if (size && fwrite(bytes, 1, size, file) != size) return false;
    *position += size;
    return true;
}

bool brahma_write_previous_run_text(FILE* file, uint64_t* position, uint32_t offset, const Brahma_Previous_Run_Text* text)
{
    if (!brahma_write_previous_run_bytes(file, position, offset, NULL, 0)) return false;

    for (size_t i = 0; i < text->viewCount; i++)
    {
        if (!brahma_write_previous_run_bytes(file, position, 0, text->sources[i], text->views[i].length)) return false;
    }

    return true;
}

BRAHMA_IMPL_JOB(write_previous, Brahma_Write_Previous_Job)
{
    Brahma_Previous_Run_Writer writer;
    memset(&writer, 0, sizeof(writer));
    brahma_add_previous_run(&writer, data);

    // place every array; offsets and counts are u32
    uint64_t fileSize = sizeof(Brahma_Previous_Run_Header);
    Brahma_Previous_Run_Header* header = &writer.header;
    header->packageDefinitions = brahma_place_previous_run_array(&fileSize, writer.packageDefinitionCount, sizeof(Brahma_Previous_Run_Definition));
    header->packageViews       = brahma_place_previous_run_array(&fileSize, writer.packageText.viewCount,  sizeof(Brahma_Previous_Run_View));
    header->packageTextDump    = brahma_place_previous_run_array(&fileSize, (size_t) writer.packageText.size, 1);
    header->views              = brahma_place_previous_run_array(&fileSize, writer.text.viewCount,         sizeof(Brahma_Previous_Run_View));
    header->definitions        = brahma_place_previous_run_array(&fileSize, writer.definitionCount,        sizeof(Brahma_Previous_Run_Definition));
    header->files              = brahma_place_previous_run_array(&fileSize, writer.fileCount,              sizeof(Brahma_Previous_Run_File));
    header->externalDeps       = brahma_place_previous_run_array(&fileSize, writer.externalDepCount,       sizeof(Brahma_Previous_Run_External_Dep));
    header->copiedFiles        = brahma_place_previous_run_array(&fileSize, writer.copiedFileCount,        sizeof(Brahma_Previous_Run_Copied_File));
    header->embeddedFiles      = brahma_place_previous_run_array(&fileSize, writer.embeddedFileCount,      sizeof(Brahma_Previous_Run_Embedded_File));
    header->libraries          = brahma_place_previous_run_array(&fileSize, writer.libraryCount,           sizeof(Brahma_Previous_Run_Library));
    header->compileUnits       = brahma_place_previous_run_array(&fileSize, writer.compileUnitCount,       sizeof(Brahma_Previous_Run_Compile_Unit));
    header->links              = brahma_place_previous_run_array(&fileSize, writer.linkCount,              sizeof(Brahma_Previous_Run_Link));
    header->textDump           = brahma_place_previous_run_array(&fileSize, (size_t) writer.text.size,     1);

    if (fileSize > UINT32_MAX)
    {
        brahma_log(BRAHMA_LOG_WARNING "Not recording this run: '%s' would exceed 4 GiB.\n", data->path);
        return;
    }

    header->magic         = BRAHMA_PREVIOUS_RUN_MAGIC;
    header->formatVersion = BRAHMA_PREVIOUS_RUN_FORMAT_VERSION;
    header->brahmaVersion = BRAHMA_VERSION;
    header->flags         = (uint16_t) (data->flags & BRAHMA_ARGS_FLAGS_AFFECTING_OUTPUT);
    header->platform      = data->platform;
    header->architecture  = data->architecture;

    // fill
    writer.packageText.views   = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Previous_Run_View, writer.packageText.viewCount);
    writer.packageText.sources = (const void**) brahma_push_memory(writer.packageText.viewCount * sizeof(void*), alignof(void*));
    writer.text.views          = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Previous_Run_View, writer.text.viewCount);
    writer.text.sources        = (const void**) brahma_push_memory(writer.text.viewCount * sizeof(void*), alignof(void*));
    writer.packageDefinitions  = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Previous_Run_Definition,   writer.packageDefinitionCount);
    writer.definitions         = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Previous_Run_Definition,   writer.definitionCount);
    writer.files               = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Previous_Run_File,         writer.fileCount);
    writer.externalDeps        = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Previous_Run_External_Dep, writer.externalDepCount);
    writer.copiedFiles         = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Previous_Run_Copied_File,  writer.copiedFileCount);
    writer.embeddedFiles       = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Previous_Run_Embedded_File, writer.embeddedFileCount);
    writer.libraries           = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Previous_Run_Library,      writer.libraryCount);
    writer.compileUnits        = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Previous_Run_Compile_Unit, writer.compileUnitCount);
    writer.links               = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Previous_Run_Link,         writer.linkCount);

    writer.packageText.viewCount = 0; writer.packageText.size = 0;
    writer.text.viewCount        = 0; writer.text.size        = 0;
    writer.packageDefinitionCount = writer.definitionCount = writer.fileCount = 0;
    writer.externalDepCount = writer.copiedFileCount = writer.embeddedFileCount = writer.libraryCount = writer.compileUnitCount = 0;
    writer.linkCount = 0;
    brahma_add_previous_run(&writer, data);

    char* tmpPath = brahma_sprintf("%s.tmp", data->path);
    FILE* file = fopen(tmpPath, "wb");
    if (!file)
    {
        brahma_log(BRAHMA_LOG_WARNING "Not recording this run: failed to open '%s'.\n", tmpPath);
        return;
    }

    uint64_t position = 0;
    bool success = true
        && brahma_write_previous_run_bytes(file, &position, 0, header, sizeof(*header))
        && brahma_write_previous_run_bytes(file, &position, header->packageDefinitions.offset, writer.packageDefinitions, writer.packageDefinitionCount * sizeof(Brahma_Previous_Run_Definition))
        && brahma_write_previous_run_bytes(file, &position, header->packageViews.offset,       writer.packageText.views,  writer.packageText.viewCount * sizeof(Brahma_Previous_Run_View))
        && brahma_write_previous_run_text (file, &position, header->packageTextDump.offset,    &writer.packageText)
        && brahma_write_previous_run_bytes(file, &position, header->views.offset,              writer.text.views,         writer.text.viewCount * sizeof(Brahma_Previous_Run_View))
        && brahma_write_previous_run_bytes(file, &position, header->definitions.offset,        writer.definitions,        writer.definitionCount * sizeof(Brahma_Previous_Run_Definition))
        && brahma_write_previous_run_bytes(file, &position, header->files.offset,              writer.files,              writer.fileCount * sizeof(Brahma_Previous_Run_File))
        && brahma_write_previous_run_bytes(file, &position, header->externalDeps.offset,       writer.externalDeps,       writer.externalDepCount * sizeof(Brahma_Previous_Run_External_Dep))
        && brahma_write_previous_run_bytes(file, &position, header->copiedFiles.offset,        writer.copiedFiles,        writer.copiedFileCount * sizeof(Brahma_Previous_Run_Copied_File))
        && brahma_write_previous_run_bytes(file, &position, header->embeddedFiles.offset,      writer.embeddedFiles,      writer.embeddedFileCount * sizeof(Brahma_Previous_Run_Embedded_File))
        && brahma_write_previous_run_bytes(file, &position, header->libraries.offset,          writer.libraries,          writer.libraryCount * sizeof(Brahma_Previous_Run_Library))
        && brahma_write_previous_run_bytes(file, &position, header->compileUnits.offset,       writer.compileUnits,       writer.compileUnitCount * sizeof(Brahma_Previous_Run_Compile_Unit))
        && brahma_write_previous_run_bytes(file, &position, header->links.offset,              writer.links,              writer.linkCount * sizeof(Brahma_Previous_Run_Link))
        && brahma_write_previous_run_text (file, &position, header->textDump.offset,           &writer.text);

    success = (fclose(file) == 0) && success;
    success = success && brahma_replace_file(tmpPath, data->path);

    if (success)
    {
        brahma_log(BRAHMA_LOG_SUCCESS "Recorded this run in '%s' (%.2f MiB).\n", data->path, (double) position / (1024.0 * 1024.0));
    }
    else
    {
        remove(tmpPath);
        brahma_log(BRAHMA_LOG_WARNING "Not recording this run: failed to write '%s'.\n", data->path);
    }
}

bool brahma_previous_run_array_fits(Brahma_Previous_Run_Array array, size_t recordSize, uint64_t fileSize)
{
    return (array.offset % 8) == 0
        && (uint64_t) array.offset >= sizeof(Brahma_Previous_Run_Header)
        && (uint64_t) array.offset + (uint64_t) array.count * recordSize <= fileSize;
}

bool brahma_previous_run_range_fits(Brahma_Previous_Run_Range range, uint32_t count)
{
    return (uint64_t) range.first + (uint64_t) range.count <= (uint64_t) count;
}

bool brahma_previous_run_text_equals(const char* text, Brahma_Previous_Run_View view, const void* bytes, size_t length)
{
    return view.length == length && (length == 0 || memcmp(text + view.offset, bytes, length) == 0);
}

bool brahma_previous_run_string_equals(const Brahma_Previous_Run* previous, uint32_t viewIdx, const char* str)
{
    return brahma_previous_run_text_equals(previous->textDump, previous->views[viewIdx], str, strlen(str));
}

void brahma_quick_check_previous_run(
    Brahma_Previous_Run* previous,
    const char* path,
    Brahma_Args_Flags flags,
    Brahma_Platform platform,
    Brahma_Architecture architecture,
    const char* packageName,
    const Brahma_Definition_Paged_List* packageDefinitions)
{
    memset(previous, 0, sizeof(*previous));

    FILE* file = fopen(path, "rb");
    if (!file) return; // never recorded

    Brahma_Previous_Run_Header* header = &previous->header;

    const char* invalidReason  = NULL; // the file is broken
    const char* mismatchReason = NULL; // the file is fine, but recorded for different inputs

    long fileSize = (fseek(file, 0, SEEK_END) == 0) ? ftell(file) : -1;
    if (fileSize < (long) sizeof(*header) || fseek(file, 0, SEEK_SET) != 0 || fread(header, sizeof(*header), 1, file) != 1)
        invalidReason = "truncated or unreadable";
    else if (header->magic != BRAHMA_PREVIOUS_RUN_MAGIC || header->formatVersion != BRAHMA_PREVIOUS_RUN_FORMAT_VERSION)
        invalidReason = "unknown format";
    else if (header->brahmaVersion != BRAHMA_VERSION)
        mismatchReason = "recorded by a different Brahma version";
    else if (header->flags != (uint16_t) (flags & BRAHMA_ARGS_FLAGS_AFFECTING_OUTPUT))
        mismatchReason = "different flags";
    else if (header->platform != platform || header->architecture != architecture)
        mismatchReason = "different platform or architecture";
    else if (!brahma_previous_run_array_fits(header->packageDefinitions, sizeof(Brahma_Previous_Run_Definition), (uint64_t) fileSize)
          || !brahma_previous_run_array_fits(header->packageViews,       sizeof(Brahma_Previous_Run_View),       (uint64_t) fileSize)
          || !brahma_previous_run_array_fits(header->packageTextDump,    1,                                      (uint64_t) fileSize))
        invalidReason = "package records out of bounds";

    // the prefix: the header, then the package arrays, up to the end of the package text dump
    uint8_t* prefix = NULL;
    if (!invalidReason && !mismatchReason)
    {
        size_t prefixSize = (size_t) header->packageTextDump.offset + header->packageTextDump.count;
        prefix = (uint8_t*) brahma_push_memory(prefixSize, 8);
        memcpy(prefix, header, sizeof(*header));

        size_t restSize = prefixSize - sizeof(*header);
        if (restSize && fread(prefix + sizeof(*header), 1, restSize, file) != restSize)
            invalidReason = "truncated or unreadable";
    }

    fclose(file);

    if (!invalidReason && !mismatchReason)
    {
        const Brahma_Previous_Run_Definition* definitions = (const Brahma_Previous_Run_Definition*) (prefix + header->packageDefinitions.offset);
        const Brahma_Previous_Run_View*       views       = (const Brahma_Previous_Run_View*)       (prefix + header->packageViews.offset);
        const char*                           text        = (const char*)                           (prefix + header->packageTextDump.offset);

        bool inBounds = header->packageNameView < header->packageViews.count;
        for (uint32_t i = 0; inBounds && i < header->packageViews.count; i++)
            inBounds = (uint64_t) views[i].offset + views[i].length <= header->packageTextDump.count;
        for (uint32_t i = 0; inBounds && i < header->packageDefinitions.count; i++)
            inBounds = definitions[i].keyView < header->packageViews.count && definitions[i].valueView < header->packageViews.count;

        if (!inBounds)
        {
            invalidReason = "package records out of bounds";
        }
        else if (!brahma_previous_run_text_equals(text, views[header->packageNameView], packageName, strlen(packageName)))
        {
            mismatchReason = "different package";
        }
        else
        {
            bool same = (header->packageDefinitions.count == packageDefinitions->count);
            for (size_t i = 0; same && i < packageDefinitions->count; i++)
            {
                const Brahma_String_KVP* define = brahma_index_definition_paged_list(packageDefinitions, i);
                same = brahma_previous_run_text_equals(text, views[definitions[i].keyView],   define->key,   strlen(define->key))
                    && brahma_previous_run_text_equals(text, views[definitions[i].valueView], define->value, strlen(define->value));
            }

            if (!same) mismatchReason = "different package definitions";
        }
    }

    if (invalidReason)
        brahma_log(BRAHMA_LOG_WARNING "Ignoring '%s' (%s); full rebuild.\n", path, invalidReason);
    else if (mismatchReason)
        brahma_log(BRAHMA_LOG_INFO "Not using '%s' (%s); full rebuild.\n", path, mismatchReason);

    previous->valid = !invalidReason && !mismatchReason;
}

BRAHMA_IMPL_JOB(read_previous, Brahma_Read_Previous_Job)
{
    Brahma_Previous_Run*              previous = data->previous;
    const Brahma_Previous_Run_Header* header   = &previous->header;

    const uint8_t* base = NULL;
    size_t         size = 0;
    const char*    invalidReason = NULL;

    if (!brahma_read_file(data->path, &base, &size) || size < sizeof(*header))
        invalidReason = "truncated or unreadable";
    else if (memcmp(base, header, sizeof(*header)) != 0)
        invalidReason = "replaced since the quick check";
    else if (!brahma_previous_run_array_fits(header->views,        sizeof(Brahma_Previous_Run_View),         size)
          || !brahma_previous_run_array_fits(header->definitions,  sizeof(Brahma_Previous_Run_Definition),   size)
          || !brahma_previous_run_array_fits(header->files,        sizeof(Brahma_Previous_Run_File),         size)
          || !brahma_previous_run_array_fits(header->externalDeps, sizeof(Brahma_Previous_Run_External_Dep), size)
          || !brahma_previous_run_array_fits(header->copiedFiles,  sizeof(Brahma_Previous_Run_Copied_File),  size)
          || !brahma_previous_run_array_fits(header->embeddedFiles, sizeof(Brahma_Previous_Run_Embedded_File), size)
          || !brahma_previous_run_array_fits(header->libraries,    sizeof(Brahma_Previous_Run_Library),      size)
          || !brahma_previous_run_array_fits(header->compileUnits, sizeof(Brahma_Previous_Run_Compile_Unit), size)
          || !brahma_previous_run_array_fits(header->links,        sizeof(Brahma_Previous_Run_Link),         size)
          || !brahma_previous_run_array_fits(header->textDump,     1,                                        size))
        invalidReason = "arrays out of bounds";

    if (!invalidReason)
    {
        previous->textDump     = (const char*)                             (base + header->textDump.offset);
        previous->views        = (const Brahma_Previous_Run_View*)         (base + header->views.offset);
        previous->definitions  = (const Brahma_Previous_Run_Definition*)   (base + header->definitions.offset);
        previous->files        = (const Brahma_Previous_Run_File*)         (base + header->files.offset);
        previous->externalDeps = (const Brahma_Previous_Run_External_Dep*) (base + header->externalDeps.offset);
        previous->copiedFiles  = (const Brahma_Previous_Run_Copied_File*)  (base + header->copiedFiles.offset);
        previous->embeddedFiles = (const Brahma_Previous_Run_Embedded_File*) (base + header->embeddedFiles.offset);
        previous->libraries    = (const Brahma_Previous_Run_Library*)      (base + header->libraries.offset);
        previous->compileUnits = (const Brahma_Previous_Run_Compile_Unit*) (base + header->compileUnits.offset);
        previous->links        = (const Brahma_Previous_Run_Link*)         (base + header->links.offset);

        uint32_t viewCount = header->views.count;
        bool inBounds = true;

        for (uint32_t i = 0; inBounds && i < header->links.count; i++)
            inBounds = brahma_previous_run_range_fits(previous->links[i].args, viewCount);

        for (uint32_t i = 0; inBounds && i < viewCount; i++)
            inBounds = (uint64_t) previous->views[i].offset + previous->views[i].length <= header->textDump.count;

        for (uint32_t i = 0; inBounds && i < header->definitions.count; i++)
            inBounds = previous->definitions[i].keyView < viewCount && previous->definitions[i].valueView < viewCount;

        for (uint32_t i = 0; inBounds && i < header->files.count; i++)
            inBounds = previous->files[i].pathView < viewCount;

        for (uint32_t i = 0; inBounds && i < header->externalDeps.count; i++)
            inBounds = previous->externalDeps[i].pathView < viewCount;

        for (uint32_t i = 0; inBounds && i < header->copiedFiles.count; i++)
            inBounds = previous->copiedFiles[i].sourceView < viewCount && previous->copiedFiles[i].destinationView < viewCount
                && previous->copiedFiles[i].prefixView < viewCount;

        for (uint32_t i = 0; inBounds && i < header->embeddedFiles.count; i++)
            inBounds = previous->embeddedFiles[i].pathView < viewCount && previous->embeddedFiles[i].variableView < viewCount
                && previous->embeddedFiles[i].prefixView < viewCount;

        for (uint32_t i = 0; inBounds && i < header->libraries.count; i++)
        {
            const Brahma_Previous_Run_Library* lib = &(previous->libraries[i]);
            inBounds = lib->nameView < viewCount && lib->owningDirView < viewCount
                && brahma_previous_run_range_fits(lib->interfaceDefinitions, header->definitions.count)
                && brahma_previous_run_range_fits(lib->internalDefinitions,  header->definitions.count)
                && brahma_previous_run_range_fits(lib->allDeps,              viewCount)
                && brahma_previous_run_range_fits(lib->interfaceDeps,        viewCount)
                && brahma_previous_run_range_fits(lib->files,                header->files.count)
                && lib->interfaceFileCount <= lib->files.count
                && brahma_previous_run_range_fits(lib->embeddedFiles,        header->embeddedFiles.count);
        }

        for (uint32_t i = 0; inBounds && i < header->compileUnits.count; i++)
        {
            const Brahma_Previous_Run_Compile_Unit* unit = &(previous->compileUnits[i]);
            inBounds = unit->libraryIndex < header->libraries.count && unit->objectPathView < viewCount
                && brahma_previous_run_range_fits(unit->args, viewCount);
        }

        if (!inBounds) invalidReason = "records out of bounds";
    }

    if (invalidReason)
    {
        previous->valid = false;
        brahma_log(BRAHMA_LOG_WARNING "Ignoring '%s' (%s); full rebuild.\n", data->path, invalidReason);
    }
}

bool brahma_previous_run_definitions_equal(
    const Brahma_Previous_Run* previous,
    Brahma_Previous_Run_Range range,
    const Brahma_Definition_Paged_List* definitions)
{
    if (range.count != definitions->count) return false;

    for (size_t i = 0; i < definitions->count; i++)
    {
        const Brahma_String_KVP*              define = brahma_index_definition_paged_list(definitions, i);
        const Brahma_Previous_Run_Definition* record = &(previous->definitions[range.first + i]);
        if (!brahma_previous_run_string_equals(previous, record->keyView, define->key) || !brahma_previous_run_string_equals(previous, record->valueView, define->value))
            return false;
    }

    return true;
}

bool brahma_previous_run_library_names_equal(
    const Brahma_Previous_Run* previous,
    Brahma_Previous_Run_Range range,
    const Brahma_Library* libs,
    const uint16_t* deps,
    Brahma_Data_Chunk chunk)
{
    if (range.count != chunk.count) return false;

    for (size_t i = 0; i < chunk.count; i++)
    {
        if (!brahma_previous_run_string_equals(previous, (uint32_t) (range.first + i), libs[deps[chunk.start + i]].name))
            return false;
    }

    return true;
}

bool brahma_previous_run_files_equal(const Brahma_Previous_Run* previous, uint32_t firstFile, size_t count, const Brahma_File_Snapshot* snapshots)
{
    for (size_t i = 0; i < count; i++)
    {
        const Brahma_Previous_Run_File* record   = &(previous->files[firstFile + i]);
        const Brahma_File_Snapshot*     snapshot = &(snapshots[i]);
        if (record->size != snapshot->size || record->modificationTime != snapshot->modificationTime
            || !brahma_previous_run_string_equals(previous, record->pathView, snapshot->relPath))
            return false;
    }

    return true;
}

BRAHMA_IMPL_JOB(compare_library, Brahma_Compare_Library_Job)
{
    const Brahma_Previous_Run*  previous = data->previous;
    const Brahma_Library_Graph* graph    = data->graph;
    const Brahma_Library*       lib      = &(graph->libs[data->libIdx]);

    Brahma_Library_Changes* changes = data->changes;
    changes->previousIndex               = UINT32_MAX;
    changes->recordChanged               = true;
    changes->interfaceDefinitionsChanged = true;
    changes->interfaceChanged            = true;
    changes->internalChanged             = true;
    changes->embeddedFilesChanged        = false;

    // a changed embedded file changes only the library's C unity file
    for (size_t i = 0; i < lib->embeddedFiles.count; i++)
        changes->embeddedFilesChanged = changes->embeddedFilesChanged || data->embeddedFiles[i].changed;

    if (!previous->valid) return;

    const Brahma_Previous_Run_Library* record = NULL;
    for (uint32_t i = 0; i < previous->header.libraries.count; i++)
    {
        if (brahma_previous_run_string_equals(previous, previous->libraries[i].nameView, lib->name))
        {
            record = &(previous->libraries[i]);
            changes->previousIndex = i;
            break;
        }
    }

    if (!record) return;

    const Brahma_Library_Scan* scan = &(graph->scans[data->libIdx]);

    changes->recordChanged = false
        || !brahma_previous_run_string_equals(previous, record->owningDirView, lib->owningDir)
        || !brahma_previous_run_definitions_equal(previous, record->internalDefinitions, &lib->internalDefinitions)
        || !brahma_previous_run_library_names_equal(previous, record->allDeps, graph->libs, graph->allDeps, graph->allDepChunks[data->libIdx]);

    bool embeddedVariablesEqual = (record->embeddedFiles.count == lib->embeddedFiles.count);
    for (size_t i = 0; embeddedVariablesEqual && i < lib->embeddedFiles.count; i++)
    {
        const Brahma_Previous_Run_Embedded_File* embeddedRecord = &(previous->embeddedFiles[record->embeddedFiles.first + i]);
        embeddedVariablesEqual = brahma_previous_run_string_equals(previous, embeddedRecord->variableView,
            brahma_index_definition_paged_list(&lib->embeddedFiles, i)->value);
    }

    changes->interfaceDefinitionsChanged = false
        || !brahma_previous_run_definitions_equal(previous, record->interfaceDefinitions, &lib->interfaceDefinitions)
        || !brahma_previous_run_library_names_equal(previous, record->interfaceDeps, graph->libs, graph->interfaceDeps, graph->interfaceDepChunks[data->libIdx])
        || !embeddedVariablesEqual;

    size_t internalFileCount         = scan->files.count - scan->interfaceFileCount;
    size_t previousInternalFileCount = record->files.count - record->interfaceFileCount;

    changes->interfaceChanged = (record->interfaceFileCount != scan->interfaceFileCount)
        || !brahma_previous_run_files_equal(previous, record->files.first, scan->interfaceFileCount, scan->files.data);

    changes->internalChanged = (previousInternalFileCount != internalFileCount)
        || !brahma_previous_run_files_equal(previous, record->files.first + record->interfaceFileCount, internalFileCount, scan->files.data + scan->interfaceFileCount);
}

bool brahma_compile_unit_needs_rebuild(
    const Brahma_Previous_Run* previous,
    const Brahma_Library_Graph* graph,
    const Brahma_Library_Changes* libChanges,
    uint16_t libIdx,
    Brahma_Compile_Unit_Kind kind,
    const Brahma_String_Array_List* args,
    const char* objectPath)
{
    if (!previous->valid) return true;

    const Brahma_Library_Changes* changes = &(libChanges[libIdx]);
    if (changes->previousIndex == UINT32_MAX) return true;

    const Brahma_Previous_Run_Compile_Unit* record = NULL;
    for (uint32_t i = 0; i < previous->header.compileUnits.count; i++)
    {
        const Brahma_Previous_Run_Compile_Unit* unit = &(previous->compileUnits[i]);
        if (unit->libraryIndex == changes->previousIndex && unit->kind == (uint32_t) kind)
        {
            record = unit;
            break;
        }
    }

    if (!record || !record->succeeded) return true;

    if (changes->recordChanged || changes->interfaceDefinitionsChanged || changes->interfaceChanged || changes->internalChanged)
        return true;

    if (kind == BRAHMA_COMPILE_UNIT_KIND_C && changes->embeddedFilesChanged)
        return true;

    Brahma_Data_Chunk depsChunk = graph->allDepChunks[libIdx];
    for (size_t i = depsChunk.start; i < (size_t) (depsChunk.start + depsChunk.count); i++)
    {
        const Brahma_Library_Changes* depChanges = &(libChanges[graph->allDeps[i]]);
        if (depChanges->interfaceDefinitionsChanged || depChanges->interfaceChanged)
            return true;
    }

    if (record->args.count != args->count) return true;
    for (size_t i = 0; i < args->count; i++)
    {
        if (!brahma_previous_run_string_equals(previous, (uint32_t) (record->args.first + i), args->data[i]))
            return true;
    }

    uint64_t objectSize = 0, objectModificationTime = 0;
    return !brahma_get_file_info(objectPath, &objectSize, &objectModificationTime);
}

bool brahma_external_dep_unchanged(const Brahma_Previous_Run* previous, const Brahma_External_Dep_Stat* dep)
{
    if (!previous->valid || !dep->exists) return false;

    for (uint32_t i = 0; i < previous->header.externalDeps.count; i++)
    {
        const Brahma_Previous_Run_External_Dep* record = &(previous->externalDeps[i]);
        if (brahma_previous_run_string_equals(previous, record->pathView, dep->path))
            return (record->size == dep->size) && (record->modificationTime == dep->modificationTime);
    }

    return false;
}

bool brahma_link_needs_rebuild(
    const Brahma_Previous_Run* previous,
    size_t outputIdx,
    bool anyUnitRebuilt,
    const Brahma_String_Array_List* linkArgs,
    const Brahma_External_Dep_Stat* externalDeps,
    size_t externalDepCount,
    const char* output)
{
    const Brahma_Previous_Run_Header* header = &previous->header;
    if (!previous->valid || anyUnitRebuilt || outputIdx >= header->links.count) return true;

    const Brahma_Previous_Run_Link* link = &(previous->links[outputIdx]);
    if (!link->succeeded || link->args.count != linkArgs->count) return true;
    for (size_t i = 0; i < linkArgs->count; i++)
    {
        if (!brahma_previous_run_string_equals(previous, (uint32_t) (link->args.first + i), linkArgs->data[i]))
            return true;
    }

    // the previous run records only the deps that existed, so equal counts and every dep unchanged means the same set
    if (externalDepCount != header->externalDeps.count) return true;
    for (size_t i = 0; i < externalDepCount; i++)
    {
        if (!brahma_external_dep_unchanged(previous, &(externalDeps[i]))) return true;
    }

    uint64_t outputSize = 0, outputModificationTime = 0;
    return !brahma_get_file_info(output, &outputSize, &outputModificationTime);
}

bool brahma_append_all_library_deps(
    const Brahma_Library_Array_List* allLibs,
    const Brahma_Library* library,
    Brahma_Library_Idx_Array_List* allLibDeps,
    size_t firstLibDepIdx,
    bool ignoreInternalDeps,
    bool ignoreInternalDepsOfInternalDeps,
    char** error,
    const Brahma_Library_Dep_Path* path)
{
    for (const Brahma_Library_Dep_Path* entry = path; entry; entry = entry->parent)
    {
        if (entry->library == library)
        {
            if (error) *error = brahma_sprintf("(%s: circular dependency)", library->name);
            return false;
        }
    }

    Brahma_Library_Dep_Path here = { path, library };

    const Brahma_String_Paged_List* lists[2] = { &(library->interfaceDependencies), &(library->internalDependencies) };
    size_t                          listCount = ignoreInternalDeps ? 1 : 2;
    for (size_t listIdx = 0; listIdx < listCount; listIdx++)
    {
        const Brahma_String_Paged_List* directDeps = lists[listIdx];
        for (size_t i = 0; i < directDeps->count; i++)
        {
            const char* directDependency  = *brahma_index_string_paged_list(directDeps, i);
            int         idxOfDirectDepLib = brahma_find_library_by_name(allLibs, directDependency);
            if (idxOfDirectDepLib < 0)
            {
                if (error) *error = brahma_sprintf("(%s) -> (%s: failed to locate)", library->name, directDependency);
                return false;
            }

            if (!brahma_append_all_library_deps(allLibs, &(allLibs->data[idxOfDirectDepLib]), allLibDeps, firstLibDepIdx,
                    ignoreInternalDepsOfInternalDeps || ignoreInternalDeps, false, error, &here))
            {
                if (error) *error = brahma_sprintf("(%s) -> %s", library->name, *error);
                return false;
            }

            bool alreadyInList = false;
            for (size_t j = firstLibDepIdx; !alreadyInList && j < allLibDeps->count; j++)
                alreadyInList = (allLibDeps->data[j] == (uint16_t) idxOfDirectDepLib);

            if (!alreadyInList)
                brahma_append_library_idx_to_array_list(allLibDeps, (uint16_t) idxOfDirectDepLib);
        }
    }

    return true;
}

int64_t brahma_get_time_monotonic(void)
{
    #if defined(_WIN32)
    {
        LARGE_INTEGER frequency, counter;
        QueryPerformanceFrequency(&frequency);
        QueryPerformanceCounter(&counter);

        int64_t seconds   = counter.QuadPart / frequency.QuadPart;
        int64_t remainder = counter.QuadPart % frequency.QuadPart;
        return seconds * 1000000000LL + (remainder * 1000000000LL) / frequency.QuadPart;
    }
    #elif defined(__linux__) || defined(__APPLE__)
    {
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        return (int64_t) ts.tv_sec * 1000000000LL + ts.tv_nsec;
    }
    #endif
}

void brahma_create_mutex(Brahma_Mutex* mutex)
{
    #if defined(_WIN32)
        InitializeSRWLock(&mutex->lock);
    #elif defined(__linux__) || defined(__APPLE__)
        pthread_mutex_init(&mutex->lock, NULL);
    #endif
}

void brahma_destroy_mutex(Brahma_Mutex* mutex)
{
    #if defined(_WIN32)
        (void) mutex;
    #elif defined(__linux__) || defined(__APPLE__)
        pthread_mutex_destroy(&mutex->lock);
    #endif
}

void brahma_lock_mutex(Brahma_Mutex* mutex)
{
    #if defined(_WIN32)
        AcquireSRWLockExclusive(&mutex->lock);
    #elif defined(__linux__) || defined(__APPLE__)
        pthread_mutex_lock(&mutex->lock);
    #endif
}

void brahma_unlock_mutex(Brahma_Mutex* mutex)
{
    #if defined(_WIN32)
        ReleaseSRWLockExclusive(&mutex->lock);
    #elif defined(__linux__) || defined(__APPLE__)
        pthread_mutex_unlock(&mutex->lock);
    #endif
}

void brahma_create_condition_variable(Brahma_Condition_Variable* cv)
{
    #if defined(_WIN32)
        InitializeConditionVariable(&cv->cv);
    #elif defined(__linux__) || defined(__APPLE__)
        pthread_cond_init(&cv->cv, NULL);
    #endif
}

void brahma_destroy_condition_variable(Brahma_Condition_Variable* cv)
{
    #if defined(_WIN32)
        (void) cv;
    #elif defined(__linux__) || defined(__APPLE__)
        pthread_cond_destroy(&cv->cv);
    #endif
}

void brahma_sleep_on_condition_variable(Brahma_Condition_Variable* cv, Brahma_Mutex* mutex)
{
    #if defined(_WIN32)
        SleepConditionVariableSRW(&cv->cv, &mutex->lock, INFINITE, 0);
    #elif defined(__linux__) || defined(__APPLE__)
        pthread_cond_wait(&cv->cv, &mutex->lock);
    #endif
}

void brahma_wake_one_on_condition_variable(Brahma_Condition_Variable* cv)
{
    #if defined(_WIN32)
        WakeConditionVariable(&cv->cv);
    #elif defined(__linux__) || defined(__APPLE__)
        pthread_cond_signal(&cv->cv);
    #endif
}

void brahma_wake_all_on_condition_variable(Brahma_Condition_Variable* cv)
{
    #if defined(_WIN32)
        WakeAllConditionVariable(&cv->cv);
    #elif defined(__linux__) || defined(__APPLE__)
        pthread_cond_broadcast(&cv->cv);
    #endif
}

uint32_t brahma_get_logical_core_count(void)
{
    #if defined(_WIN32)
        DWORD count = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
    #elif defined(__linux__) || defined(__APPLE__)
        long count = sysconf(_SC_NPROCESSORS_ONLN);
    #endif

    return count < 1 ? 1 : (uint32_t) count;
}

static struct
{
    Brahma_Mutex        mutex;
    Brahma_Log_Delegate delegate;
} g_brahmaInternalLogger;

void brahma_initialise_internal_logger(Brahma_Log_Delegate delegate)
{
    brahma_create_mutex(&g_brahmaInternalLogger.mutex);
    g_brahmaInternalLogger.delegate = delegate;
}

void brahma_shutdown_internal_logger(void)
{
    g_brahmaInternalLogger.delegate = NULL;
    brahma_destroy_mutex(&g_brahmaInternalLogger.mutex);
}

void brahma_log(const char* fmt, ...)
{
    if (!g_brahmaInternalLogger.delegate) BRAHMA_TRAP();

    brahma_lock_mutex(&g_brahmaInternalLogger.mutex);

    va_list args;
    va_start(args, fmt);
    g_brahmaInternalLogger.delegate(fmt, args);
    va_end(args);

    brahma_unlock_mutex(&g_brahmaInternalLogger.mutex);
}

// all job state is guarded by a single mutex; jobs are coarse (process spawns, file i/o), so the lock is cheap in comparison
// a handle is `(generation << 32) | (slot index + 1)`, and a slot's generation increments when it's released, so a handle
// is complete once its generation doesn't match its slot's

#define BRAHMA_JOB_SLOT_COUNT 4096
#define BRAHMA_JOB_EDGE_COUNT (BRAHMA_JOB_SLOT_COUNT * 2)

typedef struct
{
    Brahma_Job_Fn_Delegate fn;                 // NULL for a combined handle
    const char*            name;
    void*                  data;
    uint32_t               generation;
    uint32_t               pendingCount;       // incomplete dependencies, +1 while the slot is being set up
    uint32_t               firstDependentEdge; // index + 1; 0 = none
    uint32_t               nextFreeSlot;       // index + 1; 0 = none
} Brahma_Job_Slot;

typedef struct
{
    uint32_t slot; // the dependent
    uint32_t next; // index + 1; 0 = none
} Brahma_Job_Edge;

static thread_local bool g_brahmaIsJobWorkerThread = false;

static struct
{
    bool initialised;
    bool singleThreaded;
    bool reportJobTimings;
    bool shuttingDown;

    Brahma_Mutex              mutex;
    Brahma_Condition_Variable workerWake; // a job became ready, or shutting down
    Brahma_Condition_Variable mainWake;   // a job completed

    Brahma_Job_Slot* slots;
    Brahma_Job_Edge* edges;
    uint32_t         firstFreeSlot; // index + 1; 0 = none
    uint32_t         firstFreeEdge; // index + 1; 0 = none
    uint32_t         inFlightCount;

    uint32_t* readyRing;
    uint32_t  readyHead;
    uint32_t  readyCount;

    uint32_t workerCount;
    #if defined(_WIN32)
        HANDLE* workers;
    #elif defined(__linux__) || defined(__APPLE__)
        pthread_t* workers;
    #endif
} g_brahmaInternalJobSystem;

// the functions suffixed with `_locked` require the job system's mutex to be held

bool brahma_is_job_complete_locked(Brahma_Job_Handle handle)
{
    if (!handle.value) return true;

    uint32_t slotIdx    = (uint32_t) (handle.value & 0xFFFFFFFFu) - 1;
    uint32_t generation = (uint32_t) (handle.value >> 32);

    if (slotIdx >= BRAHMA_JOB_SLOT_COUNT) return true; // not issued by the job system

    return g_brahmaInternalJobSystem.slots[slotIdx].generation != generation;
}

void brahma_make_job_ready_locked(uint32_t slotIdx);

void brahma_complete_job_locked(uint32_t slotIdx)
{
    Brahma_Job_Slot* slot = &(g_brahmaInternalJobSystem.slots[slotIdx]);

    uint32_t edgeIt = slot->firstDependentEdge;
    while (edgeIt)
    {
        Brahma_Job_Edge* edge = &(g_brahmaInternalJobSystem.edges[edgeIt - 1]);
        uint32_t nextEdge     = edge->next;
        uint32_t dependentIdx = edge->slot;

        edge->next = g_brahmaInternalJobSystem.firstFreeEdge;
        g_brahmaInternalJobSystem.firstFreeEdge = edgeIt;

        if (--(g_brahmaInternalJobSystem.slots[dependentIdx].pendingCount) == 0)
            brahma_make_job_ready_locked(dependentIdx);

        edgeIt = nextEdge;
    }

    slot->fn                 = NULL;
    slot->name               = NULL;
    slot->data               = NULL;
    slot->generation        += 1;
    slot->firstDependentEdge = 0;
    slot->nextFreeSlot       = g_brahmaInternalJobSystem.firstFreeSlot;
    g_brahmaInternalJobSystem.firstFreeSlot = slotIdx + 1;
    g_brahmaInternalJobSystem.inFlightCount--;

    brahma_wake_one_on_condition_variable(&g_brahmaInternalJobSystem.mainWake);
}

void brahma_make_job_ready_locked(uint32_t slotIdx)
{
    // combined handles have nothing to run
    if (!g_brahmaInternalJobSystem.slots[slotIdx].fn)
    {
        brahma_complete_job_locked(slotIdx);
        return;
    }

    uint32_t tail = (g_brahmaInternalJobSystem.readyHead + g_brahmaInternalJobSystem.readyCount) % BRAHMA_JOB_SLOT_COUNT;
    g_brahmaInternalJobSystem.readyRing[tail] = slotIdx;
    g_brahmaInternalJobSystem.readyCount++;

    brahma_wake_one_on_condition_variable(&g_brahmaInternalJobSystem.workerWake);
}

void brahma_run_job(Brahma_Job_Fn_Delegate fn, const char* name, void* data)
{
    if (!g_brahmaInternalJobSystem.reportJobTimings)
    {
        fn(data);
        return;
    }

    int64_t startTime = brahma_get_time_monotonic();
    fn(data);
    brahma_log(BRAHMA_LOG_PROFILE "'%s': DONE (%.2f ms).\n", name, (double) (brahma_get_time_monotonic() - startTime) / 1000000.0);
}

// requires readyCount > 0; the job itself runs unlocked
void brahma_run_one_job_locked(void)
{
    uint32_t slotIdx = g_brahmaInternalJobSystem.readyRing[g_brahmaInternalJobSystem.readyHead];
    g_brahmaInternalJobSystem.readyHead = (g_brahmaInternalJobSystem.readyHead + 1) % BRAHMA_JOB_SLOT_COUNT;
    g_brahmaInternalJobSystem.readyCount--;

    Brahma_Job_Fn_Delegate fn   = g_brahmaInternalJobSystem.slots[slotIdx].fn;
    const char*            name = g_brahmaInternalJobSystem.slots[slotIdx].name;
    void*                  data = g_brahmaInternalJobSystem.slots[slotIdx].data;

    brahma_unlock_mutex(&g_brahmaInternalJobSystem.mutex);
    brahma_run_job(fn, name, data);
    brahma_lock_mutex(&g_brahmaInternalJobSystem.mutex);

    brahma_complete_job_locked(slotIdx);
}

// main thread only
void brahma_help_or_sleep_locked(void)
{
    if (g_brahmaInternalJobSystem.readyCount)
        brahma_run_one_job_locked();
    else
        brahma_sleep_on_condition_variable(&g_brahmaInternalJobSystem.mainWake, &g_brahmaInternalJobSystem.mutex);
}

uint32_t brahma_acquire_job_slot_locked(void)
{
    while (!g_brahmaInternalJobSystem.firstFreeSlot)
        brahma_help_or_sleep_locked();

    uint32_t slotIdx = g_brahmaInternalJobSystem.firstFreeSlot - 1;
    Brahma_Job_Slot* slot = &(g_brahmaInternalJobSystem.slots[slotIdx]);
    g_brahmaInternalJobSystem.firstFreeSlot = slot->nextFreeSlot;

    slot->fn                 = NULL;
    slot->name               = NULL;
    slot->data               = NULL;
    slot->pendingCount       = 1; // keeps the slot from becoming ready while it's being set up
    slot->firstDependentEdge = 0;
    slot->nextFreeSlot       = 0;
    g_brahmaInternalJobSystem.inFlightCount++;

    return slotIdx;
}

void brahma_add_job_dependency_locked(uint32_t slotIdx, Brahma_Job_Handle dependency)
{
    if (brahma_is_job_complete_locked(dependency)) return;

    while (!g_brahmaInternalJobSystem.firstFreeEdge)
        brahma_help_or_sleep_locked();

    // helping might have completed the dependency
    if (brahma_is_job_complete_locked(dependency)) return;

    uint32_t edgeIdx = g_brahmaInternalJobSystem.firstFreeEdge - 1;
    Brahma_Job_Edge* edge = &(g_brahmaInternalJobSystem.edges[edgeIdx]);
    g_brahmaInternalJobSystem.firstFreeEdge = edge->next;

    Brahma_Job_Slot* dependencySlot = &(g_brahmaInternalJobSystem.slots[(uint32_t) (dependency.value & 0xFFFFFFFFu) - 1]);
    edge->slot = slotIdx;
    edge->next = dependencySlot->firstDependentEdge;
    dependencySlot->firstDependentEdge = edgeIdx + 1;

    g_brahmaInternalJobSystem.slots[slotIdx].pendingCount++;
}

Brahma_Job_Handle brahma_finish_job_setup_locked(uint32_t slotIdx)
{
    Brahma_Job_Handle handle;
    handle.value = ((uint64_t) g_brahmaInternalJobSystem.slots[slotIdx].generation << 32) | (uint64_t) (slotIdx + 1);

    if (--(g_brahmaInternalJobSystem.slots[slotIdx].pendingCount) == 0)
        brahma_make_job_ready_locked(slotIdx);

    return handle;
}

#if defined(_WIN32)
DWORD WINAPI brahma_job_worker_main(LPVOID unused)
#elif defined(__linux__) || defined(__APPLE__)
void* brahma_job_worker_main(void* unused)
#endif
{
    g_brahmaIsJobWorkerThread = true;

    brahma_lock_mutex(&g_brahmaInternalJobSystem.mutex);
    while (true)
    {
        if (g_brahmaInternalJobSystem.readyCount)
            brahma_run_one_job_locked();
        else if (g_brahmaInternalJobSystem.shuttingDown)
            break;
        else
            brahma_sleep_on_condition_variable(&g_brahmaInternalJobSystem.workerWake, &g_brahmaInternalJobSystem.mutex);
    }
    brahma_unlock_mutex(&g_brahmaInternalJobSystem.mutex);

    #if defined(_WIN32)
        return 0;
    #elif defined(__linux__) || defined(__APPLE__)
        return NULL;
    #endif
}

void brahma_initialise_job_system(Brahma_Job_System_Args args)
{
    if (g_brahmaIsJobWorkerThread || g_brahmaInternalJobSystem.initialised) BRAHMA_TRAP();

    g_brahmaInternalJobSystem.initialised      = true;
    g_brahmaInternalJobSystem.singleThreaded   = args.singleThreaded;
    g_brahmaInternalJobSystem.reportJobTimings = args.reportJobTimings;
    g_brahmaInternalJobSystem.shuttingDown     = false;

    if (args.singleThreaded) return;

    brahma_create_mutex(&g_brahmaInternalJobSystem.mutex);
    brahma_create_condition_variable(&g_brahmaInternalJobSystem.workerWake);
    brahma_create_condition_variable(&g_brahmaInternalJobSystem.mainWake);

    g_brahmaInternalJobSystem.slots = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Job_Slot, BRAHMA_JOB_SLOT_COUNT);
    for (uint32_t i = 0; i < BRAHMA_JOB_SLOT_COUNT; i++)
    {
        Brahma_Job_Slot* slot = &(g_brahmaInternalJobSystem.slots[i]);
        slot->fn                 = NULL;
        slot->name               = NULL;
        slot->data               = NULL;
        slot->generation         = 0;
        slot->pendingCount       = 0;
        slot->firstDependentEdge = 0;
        slot->nextFreeSlot       = (i + 1 < BRAHMA_JOB_SLOT_COUNT) ? (i + 2) : 0;
    }
    g_brahmaInternalJobSystem.firstFreeSlot = 1;

    g_brahmaInternalJobSystem.edges = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Job_Edge, BRAHMA_JOB_EDGE_COUNT);
    for (uint32_t i = 0; i < BRAHMA_JOB_EDGE_COUNT; i++)
    {
        g_brahmaInternalJobSystem.edges[i].slot = 0;
        g_brahmaInternalJobSystem.edges[i].next = (i + 1 < BRAHMA_JOB_EDGE_COUNT) ? (i + 2) : 0;
    }
    g_brahmaInternalJobSystem.firstFreeEdge = 1;

    g_brahmaInternalJobSystem.inFlightCount = 0;

    g_brahmaInternalJobSystem.readyRing  = BRAHMA_PUSH_STRUCT_ARRAY(uint32_t, BRAHMA_JOB_SLOT_COUNT);
    g_brahmaInternalJobSystem.readyHead  = 0;
    g_brahmaInternalJobSystem.readyCount = 0;

    g_brahmaInternalJobSystem.workerCount = brahma_get_logical_core_count() - 1;
    g_brahmaInternalJobSystem.workers     = NULL;
    if (!g_brahmaInternalJobSystem.workerCount) return;

    #if defined(_WIN32)
    {
        g_brahmaInternalJobSystem.workers = BRAHMA_PUSH_STRUCT_ARRAY(HANDLE, g_brahmaInternalJobSystem.workerCount);
        for (uint32_t i = 0; i < g_brahmaInternalJobSystem.workerCount; i++)
        {
            g_brahmaInternalJobSystem.workers[i] = CreateThread(NULL, 0, brahma_job_worker_main, NULL, 0, NULL);
            if (!g_brahmaInternalJobSystem.workers[i]) BRAHMA_TRAP();
        }
    }
    #elif defined(__linux__) || defined(__APPLE__)
    {
        g_brahmaInternalJobSystem.workers = BRAHMA_PUSH_STRUCT_ARRAY(pthread_t, g_brahmaInternalJobSystem.workerCount);
        for (uint32_t i = 0; i < g_brahmaInternalJobSystem.workerCount; i++)
        {
            if (0 != pthread_create(&(g_brahmaInternalJobSystem.workers[i]), NULL, brahma_job_worker_main, NULL)) BRAHMA_TRAP();
        }
    }
    #endif
}

void brahma_shutdown_job_system(void)
{
    if (g_brahmaIsJobWorkerThread) BRAHMA_TRAP();

    if (!g_brahmaInternalJobSystem.initialised) return;

    g_brahmaInternalJobSystem.initialised = false;

    if (g_brahmaInternalJobSystem.singleThreaded)
    {
        g_brahmaInternalJobSystem.reportJobTimings = false;
        return;
    }

    brahma_lock_mutex(&g_brahmaInternalJobSystem.mutex);
    while (g_brahmaInternalJobSystem.inFlightCount)
        brahma_help_or_sleep_locked();

    g_brahmaInternalJobSystem.shuttingDown = true;
    brahma_wake_all_on_condition_variable(&g_brahmaInternalJobSystem.workerWake);
    brahma_unlock_mutex(&g_brahmaInternalJobSystem.mutex);

    for (uint32_t i = 0; i < g_brahmaInternalJobSystem.workerCount; i++)
    {
        #if defined(_WIN32)
        {
            WaitForSingleObject(g_brahmaInternalJobSystem.workers[i], INFINITE);
            CloseHandle(g_brahmaInternalJobSystem.workers[i]);
        }
        #elif defined(__linux__) || defined(__APPLE__)
        {
            pthread_join(g_brahmaInternalJobSystem.workers[i], NULL);
        }
        #endif
    }

    brahma_destroy_condition_variable(&g_brahmaInternalJobSystem.mainWake);
    brahma_destroy_condition_variable(&g_brahmaInternalJobSystem.workerWake);
    brahma_destroy_mutex(&g_brahmaInternalJobSystem.mutex);

    g_brahmaInternalJobSystem.slots       = NULL;
    g_brahmaInternalJobSystem.edges       = NULL;
    g_brahmaInternalJobSystem.readyRing   = NULL;
    g_brahmaInternalJobSystem.workers     = NULL;
    g_brahmaInternalJobSystem.workerCount = 0;

    g_brahmaInternalJobSystem.reportJobTimings = false;
}

Brahma_Job_Handle brahma_queue_job(Brahma_Job_Fn_Delegate fn, const char* name, const void* data, size_t size, Brahma_Job_Handle dependency)
{
    Brahma_Job_Handle handle = { 0 };

    if (g_brahmaIsJobWorkerThread) BRAHMA_TRAP();

    if (!fn || !name || (size && !data)) return handle;

    if (!g_brahmaInternalJobSystem.initialised || g_brahmaInternalJobSystem.singleThreaded)
    {
        brahma_run_job(fn, name, size ? (void*) data : NULL);
        return handle;
    }

    void* dataCopy = NULL;
    if (size)
    {
        dataCopy = brahma_push_memory(size, 64);
        memcpy(dataCopy, data, size);
    }

    brahma_lock_mutex(&g_brahmaInternalJobSystem.mutex);

    uint32_t slotIdx = brahma_acquire_job_slot_locked();
    g_brahmaInternalJobSystem.slots[slotIdx].fn   = fn;
    g_brahmaInternalJobSystem.slots[slotIdx].name = name;
    g_brahmaInternalJobSystem.slots[slotIdx].data = dataCopy;

    brahma_add_job_dependency_locked(slotIdx, dependency);
    handle = brahma_finish_job_setup_locked(slotIdx);

    brahma_unlock_mutex(&g_brahmaInternalJobSystem.mutex);

    return handle;
}

Brahma_Job_Handle brahma_combine_job_handles(const Brahma_Job_Handle* handles, size_t count)
{
    Brahma_Job_Handle handle = { 0 };

    if (g_brahmaIsJobWorkerThread) BRAHMA_TRAP();

    if (!handles || !count || !g_brahmaInternalJobSystem.initialised || g_brahmaInternalJobSystem.singleThreaded)
        return handle;

    brahma_lock_mutex(&g_brahmaInternalJobSystem.mutex);

    // no need for a new slot if there's at most one incomplete handle
    size_t incompleteCount = 0;
    for (size_t i = 0; i < count && incompleteCount < 2; i++)
    {
        if (!brahma_is_job_complete_locked(handles[i]))
        {
            handle = handles[i];
            incompleteCount++;
        }
    }

    if (incompleteCount < 2)
    {
        brahma_unlock_mutex(&g_brahmaInternalJobSystem.mutex);
        return handle;
    }

    uint32_t slotIdx = brahma_acquire_job_slot_locked();
    for (size_t i = 0; i < count; i++)
    {
        brahma_add_job_dependency_locked(slotIdx, handles[i]);
    }
    handle = brahma_finish_job_setup_locked(slotIdx);

    brahma_unlock_mutex(&g_brahmaInternalJobSystem.mutex);

    return handle;
}

void brahma_wait_for_jobs(Brahma_Job_Handle handle)
{
    if (g_brahmaIsJobWorkerThread) BRAHMA_TRAP();

    if (!g_brahmaInternalJobSystem.initialised || g_brahmaInternalJobSystem.singleThreaded) return;

    brahma_lock_mutex(&g_brahmaInternalJobSystem.mutex);
    while (!brahma_is_job_complete_locked(handle))
        brahma_help_or_sleep_locked();
    brahma_unlock_mutex(&g_brahmaInternalJobSystem.mutex);
}

#undef BRAHMA_JOB_EDGE_COUNT
#undef BRAHMA_JOB_SLOT_COUNT

static struct
{
    Brahma_Mutex mutex;

    uint8_t* currentMemoryPage;
    size_t   capacity;
    size_t   offset;

    uint8_t** previousMemoryPages;
    size_t    previousMemoryPagesCount;
    size_t    previousMemoryPagesCapacity;

    size_t totalAllocatedMemory;
    size_t usedMemory;
} g_brahmaInternalAllocator;

void brahma_initialise_internal_allocator(void)
{
    brahma_create_mutex(&g_brahmaInternalAllocator.mutex);

    g_brahmaInternalAllocator.currentMemoryPage = NULL;
    g_brahmaInternalAllocator.capacity          = 0;
    g_brahmaInternalAllocator.offset            = 0;

    g_brahmaInternalAllocator.previousMemoryPages         = NULL;
    g_brahmaInternalAllocator.previousMemoryPagesCount    = 0;
    g_brahmaInternalAllocator.previousMemoryPagesCapacity = 0;

    g_brahmaInternalAllocator.totalAllocatedMemory = 0;
    g_brahmaInternalAllocator.usedMemory           = 0;

    brahma_push_memory(1, 1); // ready the allocator for use
}

Brahma_Memory_Usage_Report brahma_shutdown_internal_allocator(void)
{
    brahma_destroy_mutex(&g_brahmaInternalAllocator.mutex);

    for (size_t i = 0; i < g_brahmaInternalAllocator.previousMemoryPagesCount; i++)
    {
        #if defined(_WIN32)
        {
            _aligned_free(g_brahmaInternalAllocator.previousMemoryPages[i]);
        }
        #elif defined(__linux__) || defined(__APPLE__)
        {
            free(g_brahmaInternalAllocator.previousMemoryPages[i]);
        }
        #endif
    }

    if (g_brahmaInternalAllocator.currentMemoryPage)
    {
        #if defined(_WIN32)
        {
            _aligned_free(g_brahmaInternalAllocator.currentMemoryPage);
        }
        #elif defined(__linux__) || defined(__APPLE__)
        {
            free(g_brahmaInternalAllocator.currentMemoryPage);
        }
        #endif
    }

    free(g_brahmaInternalAllocator.previousMemoryPages);

    Brahma_Memory_Usage_Report report;
    report.totalAllocated = g_brahmaInternalAllocator.totalAllocatedMemory;
    report.totalUsed = g_brahmaInternalAllocator.usedMemory;
    report.totalUnused = g_brahmaInternalAllocator.capacity - g_brahmaInternalAllocator.offset;
    report.totalWasted = report.totalAllocated - report.totalUsed - report.totalUnused;

    g_brahmaInternalAllocator.currentMemoryPage = NULL;
    g_brahmaInternalAllocator.capacity          = 0;
    g_brahmaInternalAllocator.offset            = 0;

    g_brahmaInternalAllocator.previousMemoryPages         = NULL;
    g_brahmaInternalAllocator.previousMemoryPagesCount    = 0;
    g_brahmaInternalAllocator.previousMemoryPagesCapacity = 0;

    g_brahmaInternalAllocator.totalAllocatedMemory = 0;
    g_brahmaInternalAllocator.usedMemory           = 0;

    return report;
}

void* brahma_push_memory(size_t size, size_t alignment)
{
    // at least a cache line, so allocations made by different threads never share one
    if (alignment < 64) alignment = 64;

    // round up to a power of two
    if (alignment & (alignment - 1))
    {
        #if defined(_MSC_VER)
        {
            unsigned long index;
            _BitScanReverse64(&index, alignment);
            alignment = 1ULL << (index + 1);
        }
        #elif defined(__GNUC__) || defined(__clang__)
        {
            alignment = 1ULL << (64 - __builtin_clzll(alignment));
        }
        #endif
    }

    size_t alignedSize = (size + alignment - 1) & ~(alignment - 1);

    brahma_lock_mutex(&g_brahmaInternalAllocator.mutex);

    size_t alignedPtr = ((size_t) g_brahmaInternalAllocator.currentMemoryPage) + g_brahmaInternalAllocator.offset;
    alignedPtr = (alignedPtr + alignment - 1) & ~(alignment - 1);
    size_t alignedOffset = alignedPtr - (size_t) g_brahmaInternalAllocator.currentMemoryPage;

    // a new page; the old ones are kept, to be freed at shutdown
    if (alignedOffset + alignedSize > g_brahmaInternalAllocator.capacity)
    {
        // the first page fits a whole run (file snapshots included), later ones are small
        size_t newPageSize = g_brahmaInternalAllocator.currentMemoryPage ? ((size_t) 4 * 1024 * 1024) : ((size_t) 200 * 1024 * 1024);
        size_t newPageAlignment = alignment;

        if (alignedSize > newPageSize)
            newPageSize = alignedSize;

        void* newPage = NULL;
        #if defined(_WIN32)
        {
            newPage = _aligned_malloc(newPageSize, newPageAlignment);
        }
        #elif defined(__linux__) || defined(__APPLE__)
        {
            newPage = aligned_alloc(newPageAlignment, newPageSize);
        }
        #endif

        if (!newPage) { BRAHMA_TRAP(); }

        if (g_brahmaInternalAllocator.currentMemoryPage)
        {
            if (g_brahmaInternalAllocator.previousMemoryPagesCount >= g_brahmaInternalAllocator.previousMemoryPagesCapacity)
            {
                size_t newCapacity = g_brahmaInternalAllocator.previousMemoryPagesCapacity * 2;
                if (!newCapacity) newCapacity = 16;
                uint8_t** newPreviousPages = (uint8_t**) malloc(newCapacity * sizeof(uint8_t*));
                memcpy(newPreviousPages, g_brahmaInternalAllocator.previousMemoryPages, g_brahmaInternalAllocator.previousMemoryPagesCount * sizeof(uint8_t*));
                free(g_brahmaInternalAllocator.previousMemoryPages);

                g_brahmaInternalAllocator.previousMemoryPages = newPreviousPages;
                g_brahmaInternalAllocator.previousMemoryPagesCapacity = newCapacity;
            }

            g_brahmaInternalAllocator.previousMemoryPages[g_brahmaInternalAllocator.previousMemoryPagesCount++] = g_brahmaInternalAllocator.currentMemoryPage;
        }

        g_brahmaInternalAllocator.currentMemoryPage = (uint8_t*) newPage;
        g_brahmaInternalAllocator.capacity          = newPageSize;
        g_brahmaInternalAllocator.offset            = 0;

        g_brahmaInternalAllocator.totalAllocatedMemory += newPageSize;

        alignedOffset = 0;
    }

    void* result = g_brahmaInternalAllocator.currentMemoryPage + alignedOffset;
    g_brahmaInternalAllocator.offset = alignedOffset + alignedSize;
    g_brahmaInternalAllocator.usedMemory += size;

    brahma_unlock_mutex(&g_brahmaInternalAllocator.mutex);

    return result;
}

char* brahma_sprintf(const char* format, ...)
{
    char buffer[4096];

    va_list args;
    va_start(args, format);
    int requiredSize = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    size_t requiredBufferSize = (size_t) requiredSize + 1;
    char*  output             = (char*) brahma_push_memory(requiredBufferSize, 1);

    if (requiredSize < (int) sizeof(buffer))
    {
        memcpy(output, buffer, requiredBufferSize);
    }
    else
    {
        // didn't fit; format again, straight into the output
        va_list args2;
        va_start(args2, format);
        vsnprintf(output, requiredBufferSize, format, args2);
        va_end(args2);
    }

    return output;
}

char* brahma_get_env_var(const char* name)
{
    #if defined(_WIN32)
    {
        DWORD bufferSize = GetEnvironmentVariableA(name, NULL, 0); // includes the null terminator
        if (bufferSize == 0) return NULL;

        char* buffer = (char*) brahma_push_memory(bufferSize, 1);
        GetEnvironmentVariableA(name, buffer, bufferSize);
        return buffer;
    }
    #elif defined(__linux__) || defined(__APPLE__)
    {
        const char* value = getenv(name);
        if (!value) return NULL;

        size_t valueLen = strlen(value);
        char* result = (char*) brahma_push_memory(valueLen + 1, 1);
        memcpy(result, value, valueLen + 1);
        return result;
    }
    #else
        #error "unsupported platform"
    #endif
}

char* brahma_clean_dir(const char* path)
{
    char* clean = brahma_sprintf("%s", path);
    size_t len = strlen(clean);
    for (size_t i = 0; i < len; i++) { if (clean[i] == '\\') clean[i] = '/'; }
    while (len > 1 && clean[len - 1] == '/') { clean[--len] = '\0'; }
    return clean;
}

bool brahma_dir_exists(const char* path)
{
    #if defined(_WIN32)
    {
        DWORD attrs = GetFileAttributesA(path);
        return (attrs != INVALID_FILE_ATTRIBUTES) && (attrs & FILE_ATTRIBUTE_DIRECTORY);
    }
    #elif defined(__linux__) || defined(__APPLE__)
    {
        struct stat st;
        return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
    }
    #endif
}

bool brahma_ensure_dir(char* path)
{
    size_t pathLenWithNullTerm = strlen(path) + 1;

    bool success = true;
    for (size_t i = 1; success && i < pathLenWithNullTerm; i++)
    {
        char originalChar = path[i];
        if (originalChar == '/' || originalChar == '\\' || originalChar == '\0')
        {
            path[i] = '\0';
            #if defined(_WIN32)
            {
                // a drive prefix ("C:") on the system drive fails with ERROR_ACCESS_DENIED, though it exists
                if (!CreateDirectoryA(path, NULL))
                {
                    if (GetLastError() != ERROR_ALREADY_EXISTS && !brahma_dir_exists(path)) { success = false; }
                }
            }
            #elif defined(__linux__) || defined(__APPLE__)
            {
                success = mkdir(path, 0755) == 0 || errno == EEXIST;
            }
            #endif
            path[i] = originalChar;
        }
    }

    return success;
}

bool brahma_read_file(const char* path, const uint8_t** outContents, size_t* outSize)
{
    *outContents = NULL;
    *outSize     = 0;

    FILE* file = fopen(path, "rb");
    if (!file) return false;

    bool success = (fseek(file, 0, SEEK_END) == 0);
    long size    = success ? ftell(file) : -1;
    success      = success && (size >= 0) && (fseek(file, 0, SEEK_SET) == 0);

    if (success && size > 0)
    {
        uint8_t* contents = (uint8_t*) brahma_push_memory((size_t) size, 1);
        success = (fread(contents, 1, (size_t) size, file) == (size_t) size);

        *outContents = contents;
        *outSize     = (size_t) size;
    }

    fclose(file);
    return success;
}

bool brahma_read_file_prefix(const char* path, size_t maxSize, const uint8_t** outContents, size_t* outSize)
{
    *outContents = NULL;
    *outSize     = 0;

    FILE* file = fopen(path, "rb");
    if (!file) return false;

    uint8_t* contents = maxSize ? (uint8_t*) brahma_push_memory(maxSize, 1) : NULL;
    size_t   size     = maxSize ? fread(contents, 1, maxSize, file) : 0;
    bool     success  = (size == maxSize) || !ferror(file);

    fclose(file);

    if (size) *outContents = contents;
    *outSize = size;
    return success;
}

bool brahma_get_file_info(const char* path, uint64_t* outSize, uint64_t* outModificationTime)
{
    *outSize             = 0;
    *outModificationTime = 0;

    #if defined(_WIN32)
    {
        WIN32_FILE_ATTRIBUTE_DATA attributes;
        if (!GetFileAttributesExA(path, GetFileExInfoStandard, &attributes)) return false;

        *outSize             = ((uint64_t) attributes.nFileSizeHigh << 32) | (uint64_t) attributes.nFileSizeLow;
        *outModificationTime = ((uint64_t) attributes.ftLastWriteTime.dwHighDateTime << 32) | (uint64_t) attributes.ftLastWriteTime.dwLowDateTime;
        return true;
    }
    #elif defined(__APPLE__)
    {
        struct stat st;
        if (stat(path, &st) != 0) return false;

        *outSize             = (uint64_t) st.st_size;
        *outModificationTime = (uint64_t) st.st_mtimespec.tv_sec * 1000000000ULL + (uint64_t) st.st_mtimespec.tv_nsec;
        return true;
    }
    #elif defined(__linux__)
    {
        struct stat st;
        if (stat(path, &st) != 0) return false;

        *outSize             = (uint64_t) st.st_size;
        *outModificationTime = (uint64_t) st.st_mtim.tv_sec * 1000000000ULL + (uint64_t) st.st_mtim.tv_nsec;
        return true;
    }
    #endif
}

bool brahma_replace_file(const char* srcPath, const char* dstPath)
{
    #if defined(_WIN32)
    {
        return MoveFileExA(srcPath, dstPath, MOVEFILE_REPLACE_EXISTING) != 0;
    }
    #elif defined(__linux__) || defined(__APPLE__)
    {
        return rename(srcPath, dstPath) == 0;
    }
    #endif
}

bool brahma_path_has_extension(const char* path, const char* extension)
{
    size_t pathLen = strlen(path);
    size_t extLen  = strlen(extension);
    if (pathLen < extLen) return false;

    for (size_t i = 0; i < extLen; i++)
    {
        char c1 = path[pathLen - extLen + i];
        char c2 = extension[i];

        if (c1 >= 'A' && c1 <= 'Z') c1 += ('a' - 'A');
        if (c2 >= 'A' && c2 <= 'Z') c2 += ('a' - 'A');

        if (c1 != c2) return false;
    }

    return true;
}

bool brahma_copy_file(const char* srcPath, const char* dstPath)
{
    FILE* srcFile = fopen(srcPath, "rb");
    if (!srcFile) return false;

    // the destination can be in a subdirectory of the output (e.g. `D3D12/D3D12Core.dll`), which might not exist yet
    const char* lastFwdSlash = strrchr(dstPath, '/');
    const char* lastBwdSlash = strrchr(dstPath, '\\');
    const char* lastSlash = (lastFwdSlash > lastBwdSlash) ? lastFwdSlash : lastBwdSlash;
    if (lastSlash && lastSlash != dstPath && !brahma_ensure_dir(brahma_sprintf("%.*s", (int) (lastSlash - dstPath), dstPath)))
    {
        fclose(srcFile);
        return false;
    }

    FILE* dstFile = fopen(dstPath, "wb");
    if (!dstFile)
    {
        fclose(srcFile);
        return false;
    }

    bool success = true;
    char buffer[8192];
    size_t bytesRead;
    while ((bytesRead = fread(buffer, 1, sizeof(buffer), srcFile)) > 0)
    {
        if (fwrite(buffer, 1, bytesRead, dstFile) != bytesRead)
        {
            success = false;
            break;
        }
    }

    fclose(srcFile);
    fclose(dstFile);

    #if defined(__linux__) || defined(__APPLE__)
    {
        // preserve permission bits, so copied executables (e.g. `AstcEnc/astcenc`) can still be launched
        struct stat st;
        if (success && stat(srcPath, &st) == 0)
            success = chmod(dstPath, st.st_mode & 07777) == 0;
    }
    #endif

    return success;
}

void brahma_iterate_directory(const char* path, bool recursive, void* visitorPayload, Brahma_Directory_Visitor_Delegate visitor)
{
    #if defined(__linux__) || defined(__APPLE__)

        DIR* dir = opendir(path);

        if (dir != NULL)
        {
            struct dirent* entry;
            while ((entry = readdir(dir)) != NULL)
            {
                const char* nextName = entry->d_name;

    #elif defined(_WIN32)

        char* searchPath = brahma_sprintf("%s\\*", path);
        WIN32_FIND_DATAA findData;
        HANDLE findHandle = FindFirstFileA(searchPath, &findData);

        if (findHandle != INVALID_HANDLE_VALUE)
        {
            do
            {
                const char* nextName = findData.cFileName;

    #endif

                if (!nextName
                    || nextName[0] == '\0'
                    || !strcmp(nextName, ".")
                    || !strcmp(nextName, ".."))
                {
                    continue;
                }

                char* nextFilePath = brahma_sprintf("%s/%s", path, nextName);
                #ifdef _WIN32
                {
                    for (char* p = nextFilePath; *p; p++) { if (*p == '\\') *p = '/'; }
                }
                #endif

                bool isDirectory = false;
                #if defined(_WIN32)
                {
                    isDirectory = (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
                }
                #elif defined(__linux__) || defined(__APPLE__)
                {
                    if (entry->d_type == DT_UNKNOWN)
                    {
                        struct stat st;
                        if (stat(nextFilePath, &st) == 0)
                        {
                            isDirectory = S_ISDIR(st.st_mode);
                        }
                    }
                    else
                    {
                        isDirectory = entry->d_type == DT_DIR;
                    }
                }
                #endif

                bool exploreCurrentDirectory = recursive;
                bool iterateFurther = visitor(visitorPayload, nextFilePath, isDirectory, &exploreCurrentDirectory);

                if (iterateFurther && isDirectory && exploreCurrentDirectory)
                {
                    brahma_iterate_directory(nextFilePath, recursive, visitorPayload, visitor);
                }

                if (!iterateFurther) break;

    #if defined(_WIN32)

            } while (FindNextFileA(findHandle, &findData));

            FindClose(findHandle);
        }

    #elif defined(__linux__) || defined(__APPLE__)

            }

            closedir(dir);
        }

    #endif
}

int brahma_find_package_by_name(const Brahma_Package_Array_List* packages, const char* name)
{
    int selectedPkgIdx = -1;
    for (int i = 0; i < (int) packages->count; i++)
    {
        if (!strcmp(name, packages->data[i].name))
        {
            selectedPkgIdx = i;
            break;
        }
    }

    return selectedPkgIdx;
}

int brahma_find_library_by_name(const Brahma_Library_Array_List* libraries, const char* name)
{
    int selectedLibIdx = -1;
    for (int i = 0; i < (int) libraries->count; i++)
    {
        if (!strcmp(name, libraries->data[i].name))
        {
            selectedLibIdx = i;
            break;
        }
    }

    return selectedLibIdx;
}

typedef struct Brahma_Process_Impl
{
#if defined(_WIN32)
    HANDLE processHandle;
    HANDLE stdoutReadPipe;
#elif defined(__linux__) || defined(__APPLE__)
    pid_t  pid;
    int    stdoutReadFd;
#else
    void* _; // dummy on empty
#endif
} Brahma_Process_Impl;

bool brahma_find_windows_toolchain(
    Brahma_Architecture architecture,
    const char* cachePath,
    const char** outToolchainPath,
    const char** outBinPath,
    const char** outKitPath,
    const char** outKitVersion)
{
    *outToolchainPath = NULL;
    *outBinPath       = NULL;
    *outKitPath       = NULL;
    *outKitVersion    = NULL;

    // the cache: four lines - toolchain dir, binaries dir, windows sdk root, windows sdk version (the last two empty without an sdk)
    {
        const uint8_t* contents = NULL;
        size_t         size     = 0;
        if (brahma_read_file(cachePath, &contents, &size) && size)
        {
            char*  text      = brahma_sprintf("%.*s", (int) size, (const char*) contents);
            char*  lines[4]  = { NULL, NULL, NULL, NULL };
            size_t lineCount = 0;
            for (char* line = text; lineCount < 4; lineCount++)
            {
                char* end = strchr(line, '\n');
                if (!end) break;

                *end = '\0';
                lines[lineCount] = line;
                line = end + 1;
            }

            uint64_t clSize = 0, clModificationTime = 0;
            bool valid = lineCount == 4
                && brahma_dir_exists(lines[0])
                && brahma_get_file_info(brahma_sprintf("%s\\cl.exe", lines[1]), &clSize, &clModificationTime)
                && (!lines[2][0] || brahma_dir_exists(brahma_sprintf("%s/Include/%s", lines[2], lines[3])));

            if (valid)
            {
                *outToolchainPath = lines[0];
                *outBinPath       = lines[1];
                *outKitPath       = lines[2][0] ? lines[2] : NULL;
                *outKitVersion    = lines[2][0] ? lines[3] : NULL;
                return true;
            }
        }
    }

    bool failed = false;

    char* programFilesX86 = NULL;
    if (!failed)
    {
        programFilesX86 = brahma_get_env_var(sizeof(void*) == 8 ? "ProgramFiles(x86)" : "ProgramFiles");
        if (!programFilesX86)
        {
            brahma_log(BRAHMA_LOG_ERROR "Failed to get 'Program Files' directory from environment variables.\n");
            failed = true;
        }
    }

    // vswhere finds files, not directories: find a file at a known place in the toolchain dir, then trim it off
    #define BRAHMA_TEMP_SEARCH_FILE "\\modules\\modules.json"

    Brahma_Process vswhereProcess = NULL;
    if (!failed)
    {
        Brahma_String_Array_List vswhereArgs = { NULL, 0, 0 };
        brahma_append_string_to_array_list(&vswhereArgs, brahma_sprintf("%s\\Microsoft Visual Studio\\Installer\\vswhere.exe", programFilesX86));
        brahma_append_string_to_array_list(&vswhereArgs, "-latest");
        brahma_append_string_to_array_list(&vswhereArgs, "-products");
        brahma_append_string_to_array_list(&vswhereArgs, "*");
        brahma_append_string_to_array_list(&vswhereArgs, "-requires");
        brahma_append_string_to_array_list(&vswhereArgs, brahma_sprintf("Microsoft.VisualStudio.Component.VC.Tools.%s",
            (architecture == BRAHMA_ARCHITECTURE_ARM64 ? "ARM64" : "x86.x64")));
        brahma_append_string_to_array_list(&vswhereArgs, "-find");

        char* clFindPath = brahma_sprintf("VC\\Tools\\MSVC\\**" BRAHMA_TEMP_SEARCH_FILE);

        brahma_append_string_to_array_list(&vswhereArgs, clFindPath);

        vswhereProcess = brahma_start_process(vswhereArgs, NULL);
        if (!vswhereProcess)
        {
            brahma_log(BRAHMA_LOG_ERROR "Failed to start vswhere process!.\n");
            failed = true;
        }
    }

    char* vswhereStdOut = NULL;
    if (!failed)
    {
        if (0 != brahma_wait_for_process(vswhereProcess, &vswhereStdOut) || !vswhereStdOut || !vswhereStdOut[0])
        {
            brahma_log(BRAHMA_LOG_ERROR "Failed to execute vswhere to find Visual Studio installation path. Make sure you have Visual Studio with C++ workload installed.\n");
            if (vswhereStdOut && vswhereStdOut[0])
            {
                brahma_log(BRAHMA_LOG_ERROR "vswhere output: %s\n", vswhereStdOut);
            }

            failed = true;
        }
    }

    const char* toolchainPath = NULL;
    if (!failed)
    {
        size_t len = strlen(vswhereStdOut);
        while (len > 0 && (vswhereStdOut[len - 1] == '\n' || vswhereStdOut[len - 1] == '\r'))
        {
            vswhereStdOut[--len] = '\0';
        }

        // the toolchain dir is the found file's path, minus the search file
        {
            size_t vswhereOutputLen = strlen(vswhereStdOut);
            size_t searchFileLen = sizeof(BRAHMA_TEMP_SEARCH_FILE) - 1;
            if (vswhereOutputLen <= searchFileLen ||
                strcmp(vswhereStdOut + vswhereOutputLen - searchFileLen, BRAHMA_TEMP_SEARCH_FILE) != 0)
            {
                brahma_log(BRAHMA_LOG_ERROR "Unexpected vswhere output format. Expected path to end with '" BRAHMA_TEMP_SEARCH_FILE "'. Actual output: %s\n", vswhereStdOut);
                failed = true;
            }
            else
            {
                vswhereStdOut[vswhereOutputLen - searchFileLen] = '\0';
                toolchainPath = vswhereStdOut;
            }
        }
    }

    #undef BRAHMA_TEMP_SEARCH_FILE

    if (failed)
        return false;

    char* vsBinaries = brahma_sprintf("%s\\bin\\"
    #if defined(_M_ARM64) || defined(__aarch64__)
        "Hostarm64"
    #elif defined(_M_X64) || defined(__x86_64__)
        "Hostx64"
    #elif defined(_M_IX86) || defined(__i386__)
        "Hostx86"
    #else
        #error "Unsupported architecture."
    #endif
    "\\%s",
    toolchainPath,
    (false ? ""
        : architecture == BRAHMA_ARCHITECTURE_ARM64 ? "arm64"
        : architecture == BRAHMA_ARCHITECTURE_X64 ? "x64"
        : architecture == BRAHMA_ARCHITECTURE_X86 ? "x86"
        : "unknown"));

    char*       windowsKitPath    = NULL;
    const char* windowsKitVersion = NULL;

    #ifdef _WIN32
    {
        HKEY hKey;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
                        "SOFTWARE\\Microsoft\\Windows Kits\\Installed Roots",
                        0, KEY_READ, &hKey) == ERROR_SUCCESS)
        {
            char* installDir = (char*) brahma_push_memory(MAX_PATH, 1);
            DWORD installDirSize = MAX_PATH;

            if (RegQueryValueExA(hKey, "KitsRoot10", NULL, NULL,
                                (LPBYTE) installDir, &installDirSize) == ERROR_SUCCESS)
            {
                char bestVer[64]; memset(bestVer, 0, sizeof(bestVer));

                for (DWORD i = 0; ; i++)
                {
                    char subkeyName[64] = {0};
                    DWORD subkeyNameSize = sizeof(subkeyName);
                    if (RegEnumKeyExA(hKey, i, subkeyName, &subkeyNameSize,
                                    NULL, NULL, NULL, NULL) != ERROR_SUCCESS)
                        break;

                    if (strncmp(subkeyName, "10.", 3) != 0)
                        continue;

                    if (bestVer[0] == '\0' || strcmp(subkeyName, bestVer) > 0)
                        strncpy(bestVer, subkeyName, sizeof(bestVer) - 1);
                }

                if (bestVer[0] != '\0')
                {
                    windowsKitVersion = brahma_sprintf("%s", bestVer);
                    windowsKitPath = installDir;

                    if (windowsKitPath)
                        for (char* i = windowsKitPath; *i; i++)
                            if (*i == '\\')
                                *i = '/';

                    if (windowsKitPath && windowsKitPath[0] && windowsKitPath[strlen(windowsKitPath) - 1] == '/')
                        windowsKitPath[strlen(windowsKitPath) - 1] = '\0';
                }
            }
            RegCloseKey(hKey);
        }
    }
    #endif

    *outToolchainPath = toolchainPath;
    *outBinPath       = vsBinaries;
    *outKitPath       = windowsKitPath;
    *outKitVersion    = windowsKitVersion;

    FILE* cacheFile = fopen(cachePath, "wb"); // "\n" only; the reader splits on it
    if (cacheFile)
    {
        fprintf(cacheFile, "%s\n%s\n%s\n%s\n", toolchainPath, vsBinaries,
            windowsKitPath ? windowsKitPath : "", windowsKitVersion ? windowsKitVersion : "");
        fclose(cacheFile);
    }

    return true;
}


// without this, a pipe created for one process can get inherited by another process started at the same time from a
// different thread, and then the pipe isn't closed until both processes exit
#if defined(_WIN32)
    static Brahma_Mutex g_brahmaInternalProcessSpawnMutex = { SRWLOCK_INIT };
#elif defined(__linux__) || defined(__APPLE__)
    static Brahma_Mutex g_brahmaInternalProcessSpawnMutex = { PTHREAD_MUTEX_INITIALIZER };
#endif

Brahma_Process brahma_start_process(Brahma_String_Array_List args, const char* workingDir)
{
    #if defined(_WIN32)
    {
        char* cmdLine = (char*) malloc(32768); // CreateProcessA's command line limit
        {
            char* cursor  = cmdLine;
            char* cmdEnd  = cmdLine + 32768 - 1;

            for (int i = 0; i < (int) args.count; i++)
            {
                const char* arg = args.data[i];

                if (i != 0 && cursor < cmdEnd) *cursor++ = ' ';

                if (cursor < cmdEnd) *cursor++ = '"';
                for (const char* c = arg; *c && cursor < cmdEnd; c++)
                {
                    if (*c == '"' && cursor < cmdEnd) *cursor++ = '\\';
                    if (cursor < cmdEnd) *cursor++ = *c;
                }
                if (cursor < cmdEnd) *cursor++ = '"';
            }
            *cursor = '\0';
        }

        SECURITY_ATTRIBUTES sa;
        sa.nLength              = sizeof(sa);
        sa.lpSecurityDescriptor = NULL;
        sa.bInheritHandle       = TRUE; // pipe handles must be inheritable

        brahma_lock_mutex(&g_brahmaInternalProcessSpawnMutex);

        HANDLE pipeRead  = NULL;
        HANDLE pipeWrite = NULL;
        if (!CreatePipe(&pipeRead, &pipeWrite, &sa, 0)) { BRAHMA_TRAP(); }

        SetHandleInformation(pipeRead, HANDLE_FLAG_INHERIT, 0);

        STARTUPINFOA si;
        memset(&si, 0, sizeof(si));
        si.cb          = sizeof(si);
        si.hStdOutput  = pipeWrite;
        si.hStdError   = pipeWrite;
        si.hStdInput   = GetStdHandle(STD_INPUT_HANDLE);
        si.dwFlags    |= STARTF_USESTDHANDLES;

        PROCESS_INFORMATION pi;
        memset(&pi, 0, sizeof(pi));

        BOOL ok = CreateProcessA(NULL, cmdLine, NULL, NULL, TRUE /* inherit handles */, 0, NULL, workingDir, &si, &pi);

        CloseHandle(pipeWrite);

        brahma_unlock_mutex(&g_brahmaInternalProcessSpawnMutex);

        free(cmdLine);

        if (!ok) { return NULL; }

        CloseHandle(pi.hThread);

        Brahma_Process proc = BRAHMA_PUSH_STRUCT(Brahma_Process_Impl);
        proc->processHandle  = pi.hProcess;
        proc->stdoutReadPipe = pipeRead;
        return proc;
    }
    #elif defined(__linux__) || defined(__APPLE__)
    {
        // the child must not allocate, since another thread may have been holding the heap lock when forking
        char** argv = BRAHMA_PUSH_STRUCT_ARRAY(char*, args.count + 1);
        for (size_t i = 0; i < args.count; i++)
        {
            argv[i] = (char*) args.data[i];
        }
        argv[args.count] = NULL;

        brahma_lock_mutex(&g_brahmaInternalProcessSpawnMutex);

        int pipefd[2];
        if (pipe(pipefd) == -1) { BRAHMA_TRAP(); }

        // dup2 clears these for the child's stdout/stderr
        fcntl(pipefd[0], F_SETFD, FD_CLOEXEC);
        fcntl(pipefd[1], F_SETFD, FD_CLOEXEC);

        pid_t pid = fork();

        if (pid == -1) { BRAHMA_TRAP(); }
        else if (pid == 0)
        {
            close(pipefd[0]);

            dup2(pipefd[1], STDOUT_FILENO);
            dup2(pipefd[1], STDERR_FILENO);
            close(pipefd[1]);

            if (workingDir) ((void) chdir(workingDir));
            execvp(argv[0], argv);

            _exit(127);
        }
        else
        {
            close(pipefd[1]);

            brahma_unlock_mutex(&g_brahmaInternalProcessSpawnMutex);

            Brahma_Process proc = BRAHMA_PUSH_STRUCT(Brahma_Process_Impl);
            proc->pid = pid;
            proc->stdoutReadFd = pipefd[0];
            return proc;
        }
    }
    #endif
}

int brahma_wait_for_process(Brahma_Process proc, char** outStdOut)
{
    // the output grows in a malloc'd buffer, and only the final copy goes into the arena
    size_t capturedSize     = 0;
    size_t capturedCapacity = 0;
    char*  capturedBuffer   = NULL;
    int    outExitCode      = 0;

    // drained while the child runs, or a full pipe blocks it forever; without outStdOut, into a scratch buffer
    while (true)
    {
        if (outStdOut && (!capturedCapacity || capturedCapacity < (capturedSize + 512)))
        {
            size_t newCapacity = capturedCapacity ? capturedCapacity * 2 : 16384;
            char*  newBuffer   = (char*) malloc(newCapacity);
            memcpy(newBuffer, capturedBuffer, capturedSize);
            free(capturedBuffer);
            capturedBuffer   = newBuffer;
            capturedCapacity = newCapacity;
        }

        char dummyBuffer[512];
        char* bufferToUse = outStdOut ? (capturedBuffer + capturedSize) : &(dummyBuffer[0]);
        size_t bufferCapacity = outStdOut ? (capturedCapacity - capturedSize) : sizeof(dummyBuffer);

        size_t bytesRead = 0;

        #if defined(_WIN32)
        {
            DWORD bytesReadTemp = 0;
            BOOL ok = ReadFile(proc->stdoutReadPipe, bufferToUse, (DWORD) bufferCapacity, &bytesReadTemp, NULL);
            if (!ok || bytesReadTemp == 0) break; // pipe closed or error
            bytesRead = (size_t) bytesReadTemp;
        }
        #elif defined(__linux__) || defined(__APPLE__)
        {
            ssize_t bytesReadTemp = read(proc->stdoutReadFd, bufferToUse, bufferCapacity);
            if (bytesReadTemp <= 0) break; // pipe closed or error
            bytesRead = (size_t) bytesReadTemp;
        }
        #endif

        if (outStdOut) capturedSize += bytesRead;
    }

    #if defined(_WIN32)
    {
        CloseHandle(proc->stdoutReadPipe);

        WaitForSingleObject(proc->processHandle, INFINITE);

        DWORD exitCode = 0;
        GetExitCodeProcess(proc->processHandle, &exitCode);
        outExitCode = (int) exitCode;

        CloseHandle(proc->processHandle);
    }
    #elif defined(__linux__) || defined(__APPLE__)
    {
        close(proc->stdoutReadFd);

        int status = 0;
        waitpid(proc->pid, &status, 0);

        if      (WIFEXITED(status))   outExitCode = WEXITSTATUS(status);
        else if (WIFSIGNALED(status)) outExitCode = -(int) WTERMSIG(status);
        else                          outExitCode = -1;
    }
    #endif

    if (outStdOut)
    {
        *outStdOut = (char*) brahma_push_memory(capturedSize + 1, 1);
        if (capturedSize) memcpy(*outStdOut, capturedBuffer, capturedSize);
        (*outStdOut)[capturedSize] = '\0';
    }

    free(capturedBuffer);

    return outExitCode;
}

#undef BRAHMA_DECLARE_JOB
#undef BRAHMA_IMPL_JOB
#undef BRAHMA_PREVIOUS_RUN_MAGIC
#undef BRAHMA_PREVIOUS_RUN_FORMAT_VERSION
#undef BRAHMA_COPIED_FILE_PREFIX_SIZE
#undef BRAHMA_ARGS_FLAGS_AFFECTING_OUTPUT

#endif//defined(BRAHMA_LIBRARY_IMPL) || defined(BRAHMA_EXEC)

// =============================================================================================================================
// Execution code (used when CLI is executed).
#if defined(BRAHMA_EXEC)

void brahma_exec_log(const char* fmt, va_list args)
{
    vprintf(fmt, args);
}

// for logging before brahma_execute (and its internal logger) starts
void brahma_exec_print(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    brahma_exec_log(fmt, args);
    va_end(args);
}

// the lib/pkg dll's entry points, found by name after loading it; the dll is never unloaded
typedef struct
{
    size_t (*getPackageCount)(void);
    size_t (*getLibraryCount)(void);
    void   (*createPackages)(Brahma_Platform platform, Brahma_Architecture architecture, bool includeDebugInfo, Brahma_Package_Array_List* packages);
    void   (*createLibraries)(Brahma_Library_Array_List* libraries, const Brahma_Package* package);
} Brahma_Libs_Pkgs;

typedef struct
{
    int         argc;
    char**      argv;             // the search dirs are every `-lib_search_dir <dir>` before `--`
    const char* intermediateDir;  // the build tool lives here; the lib/pkg dll in its `__LibsPkgs` subfolder
    bool        cxx;              // compile the lib/pkg unit as c++
    bool        debugInfo;        // compile the lib/pkg dll with debug info
    bool        singleThreaded;
    bool        reportJobTimings;
} Brahma_Libs_Pkgs_Args;

// one-off (one set of lib/pkg files per run, one dll): initialises its own runtime, finds every `<dir>/*/<Name>._lib.h`
// and `<dir>/*._pkg.h`, rebuilds the dll if they (or the settings) differ from `brahma_libs_pkgs_previous.bin`, loads it,
// and shuts the runtime down again; false (after logging) on any error
bool brahma_load_libs_pkgs(Brahma_Libs_Pkgs_Args args, Brahma_Libs_Pkgs* out);

#ifdef __cplusplus
}
#endif

int main(int argc, char* argv[])
{
    #if defined(_DEBUG) || defined(DEBUG) || !defined(NDEBUG)
    setvbuf(stdout, NULL, _IONBF, 0); // unbuffered stdout for better interleaving of logs and subprocess output
    #endif

    Brahma_Args ex;
    ex.flags           = BRAHMA_ARGS_FLAG_NONE;
    ex.platform        = BRAHMA_PLATFORM_UNKNOWN;
    ex.architecture    = BRAHMA_ARCHITECTURE_UNKNOWN;
    ex.packageToBuild  = NULL;
    ex.quickSource     = NULL;
    ex.pkgCount        = 0;
    ex.libCount        = 0;
    ex.log             = brahma_exec_log;
    ex.createPackages  = NULL;
    ex.createLibraries = NULL;

    ex.intermediateOutputDir = NULL;
    ex.outputDir             = NULL;
    ex.clangdOutputDir       = NULL;

    int runExitCode   = 0;
    ex.runEntryPoint  = NULL;
    ex.runArgs        = NULL;
    ex.runArgCount    = 0;
    ex.outRunExitCode = &runExitCode;

    ex.flags |= BRAHMA_ARGS_FLAG_DEBUG | BRAHMA_ARGS_FLAG_INCREMENTAL; // default to debug, incremental

    bool libsPkgsCxx       = false;
    bool libsPkgsDebugInfo = false;

    for (int i = 1; i < argc; i++)
    {
        // lib/pkg dll settings
        if (!strcmp("-cxx",              argv[i])) { libsPkgsCxx       = true; continue; } // compile the lib/pkg dll as c++
        if (!strcmp("-debug_build_tool", argv[i])) { libsPkgsDebugInfo = true; continue; } // the build tool (and the lib/pkg dll) have debug info

        // read again by brahma_load_libs_pkgs
        if (!strcmp("-lib_search_dir", argv[i]))
        {
            if (++i >= argc)
            {
                brahma_exec_print(BRAHMA_LOG_ERROR "No directory specified after -lib_search_dir. Use as: *.exe -lib_search_dir directory.\n");
                return 1;
            }

            continue;
        }

        // everything after this goes to the program being run
        if (!strcmp("--", argv[i]))
        {
            ex.runArgs     = &argv[i + 1];
            ex.runArgCount = argc - (i + 1);
            break;
        }

        // flags
        if (!strcmp("-nodebuginfo",     argv[i])) { ex.flags &= (~BRAHMA_ARGS_FLAG_DEBUG & UINT16_MAX); continue; }
        if (!strcmp("-optimised",       argv[i])) { ex.flags |= BRAHMA_ARGS_FLAG_OPTIMISED;             continue; }
        if (!strcmp("-warnings",        argv[i])) { ex.flags |= BRAHMA_ARGS_FLAG_SHOW_WARNINGS;         continue; }
        if (!strcmp("-warn_as_err",     argv[i])) { ex.flags |= BRAHMA_ARGS_FLAG_WARNINGS_ARE_ERRORS;   continue; }
        if (!strcmp("-single_threaded", argv[i])) { ex.flags |= BRAHMA_ARGS_FLAG_SINGLE_THREADED;       continue; }
        if (!strcmp("-job_timings",     argv[i])) { ex.flags |= BRAHMA_ARGS_FLAG_REPORT_JOB_TIMINGS;    continue; }
        if (!strcmp("-clean",           argv[i])) { ex.flags &= (~BRAHMA_ARGS_FLAG_INCREMENTAL & UINT16_MAX); continue; }

        if (!strcmp("-quick", argv[i]))
        {
            if (++i >= argc)
            {
                brahma_exec_print(BRAHMA_LOG_ERROR "No file or directory specified after -quick. Use as: *.exe -quick sourceFileOrDirectory.\n");
                return 1;
            }

            ex.quickSource = argv[i];
            continue;
        }

        if (!strcmp("-clangd", argv[i]))
        {
            if (ex.clangdOutputDir)
            {
                brahma_exec_print(BRAHMA_LOG_ERROR "Multiple clangd output directories specified with -clangd. Use as: *.exe -clangd clangdOutputDirectory.\n");
                return 1;
            }

            if (++i >= argc)
            {
                brahma_exec_print(BRAHMA_LOG_ERROR "No clangd output directory specified after -clangd. Use as: *.exe -clangd clangdOutputDirectory.\n");
                return 1;
            }

            ex.clangdOutputDir = argv[i];
            continue;
        }

        if (!strcmp("-run", argv[i]))
        {
            if (ex.flags & BRAHMA_ARGS_FLAG_RUN)
            {
                brahma_exec_print(BRAHMA_LOG_ERROR "Multiple -run arguments specified. Use as: *.exe -run [entryPointName] [-- args...].\n");
                return 1;
            }

            ex.flags |= BRAHMA_ARGS_FLAG_RUN;

            // the entry point is optional, so only consume the next arg if it's an identifier
            if (i + 1 < argc && argv[i + 1][0] != '-')
            {
                ex.runEntryPoint = argv[++i];
            }

            continue;
        }

        if (!strcmp("-package", argv[i]))
        {
            if (ex.packageToBuild)
            {
                brahma_exec_print(BRAHMA_LOG_ERROR "Multiple packages specified with -package. Use as: *.exe -package packageName.\n");
                return 1;
            }

            if (++i >= argc)
            {
                brahma_exec_print(BRAHMA_LOG_ERROR "No package specified after -package. Use as: *.exe -package packageName.\n");
                return 1;
            }

            ex.packageToBuild = argv[i];
            continue;
        }

        if (!strcmp("-out", argv[i]))
        {
            if (ex.outputDir)
            {
                brahma_exec_print(BRAHMA_LOG_ERROR "Multiple output directories specified with -output_dir. Use as: *.exe -output_dir outputDirectory.\n");
                return 1;
            }

            if (++i >= argc)
            {
                brahma_exec_print(BRAHMA_LOG_ERROR "No output directory specified after -output_dir. Use as: *.exe -output_dir outputDirectory.\n");
                return 1;
            }

            ex.outputDir = argv[i];
            continue;
        }

        if (!strcmp("-intermediate_output", argv[i]))
        {
            if (ex.intermediateOutputDir)
            {
                brahma_exec_print(BRAHMA_LOG_ERROR "Multiple intermediate output directories specified with -intermediate_output. Use as: *.exe -intermediate_output intermediateOutputDirectory.\n");
                return 1;
            }

            if (++i >= argc)
            {
                brahma_exec_print(BRAHMA_LOG_ERROR "No intermediate output directory specified after -intermediate_output. Use as: *.exe -intermediate_output intermediateOutputDirectory.\n");
                return 1;
            }

            ex.intermediateOutputDir = argv[i];
            continue;
        }

        if (!strcmp("-platform", argv[i]))
        {
            if (ex.platform)
            {
                brahma_exec_print(BRAHMA_LOG_ERROR "Multiple platforms specified with -platform. Use as: *.exe -platform platformName.\n");
                return 1;
            }

            if (++i >= argc)
            {
                brahma_exec_print(BRAHMA_LOG_ERROR "No platform specified after -platform. Use as: *.exe -platform platformName.\n");
                return 1;
            }

            const char* platformStr = argv[i];
            if (false) { }
            else if (!strcmp(platformStr, BRAHMA_PLATFORM_NAMES[BRAHMA_PLATFORM_WINDOWS])) ex.platform = BRAHMA_PLATFORM_WINDOWS;
            else if (!strcmp(platformStr, BRAHMA_PLATFORM_NAMES[BRAHMA_PLATFORM_LINUX]))   ex.platform = BRAHMA_PLATFORM_LINUX;
            else if (!strcmp(platformStr, BRAHMA_PLATFORM_NAMES[BRAHMA_PLATFORM_OSX]))     ex.platform = BRAHMA_PLATFORM_OSX;
            else if (!strcmp(platformStr, BRAHMA_PLATFORM_NAMES[BRAHMA_PLATFORM_ANDROID])) ex.platform = BRAHMA_PLATFORM_ANDROID;
            else if (!strcmp(platformStr, BRAHMA_PLATFORM_NAMES[BRAHMA_PLATFORM_IOS]))     ex.platform = BRAHMA_PLATFORM_IOS;
            else
            {
                brahma_exec_print(BRAHMA_LOG_ERROR "Unknown platform '%s'. Supported platforms are:\n", platformStr);
                for (int j = 0; j < BRAHMA_PLATFORM__COUNT; j++)
                {
                    brahma_exec_print(BRAHMA_LOG_INFO "  - %s\n", BRAHMA_PLATFORM_NAMES[j]);
                }
                return 1;
            }
            continue;
        }

        if (!strcmp("-arch", argv[i]))
        {
            if (ex.architecture)
            {
                brahma_exec_print(BRAHMA_LOG_ERROR "Multiple architectures specified with -arch. Use as: *.exe -arch architectureName.\n");
                return 1;
            }

            if (++i >= argc)
            {
                brahma_exec_print(BRAHMA_LOG_ERROR "No architecture specified after -arch. Use as: *.exe -arch architectureName.\n");
                return 1;
            }

            const char* archStr = argv[i];
            if (false) { }
            else if (!strcmp(archStr, BRAHMA_ARCHITECTURE_NAMES[BRAHMA_ARCHITECTURE_X86]))   ex.architecture = BRAHMA_ARCHITECTURE_X86;
            else if (!strcmp(archStr, BRAHMA_ARCHITECTURE_NAMES[BRAHMA_ARCHITECTURE_X64]))   ex.architecture = BRAHMA_ARCHITECTURE_X64;
            else if (!strcmp(archStr, BRAHMA_ARCHITECTURE_NAMES[BRAHMA_ARCHITECTURE_ARM32])) ex.architecture = BRAHMA_ARCHITECTURE_ARM32;
            else if (!strcmp(archStr, BRAHMA_ARCHITECTURE_NAMES[BRAHMA_ARCHITECTURE_ARM64])) ex.architecture = BRAHMA_ARCHITECTURE_ARM64;
            else
            {
                brahma_exec_print(BRAHMA_LOG_ERROR "Unknown architecture '%s'. Supported architectures are:\n", archStr);
                for (int j = 0; j < BRAHMA_ARCHITECTURE__COUNT; j++)
                {
                    brahma_exec_print(BRAHMA_LOG_INFO "  - %s\n", BRAHMA_ARCHITECTURE_NAMES[j]);
                }
                return 1;
            }
            continue;
        }

        // unknown arg
        brahma_exec_print(BRAHMA_LOG_ERROR "Unknown argument '%s'.\n", argv[i]);
        return 1;
    }

    // default to the host, unless specified with -platform/-arch
    if (!ex.platform)
        ex.platform = brahma_current_platform();

    if (!ex.architecture)
    {
        bool isMobile = (ex.platform == BRAHMA_PLATFORM_ANDROID || ex.platform == BRAHMA_PLATFORM_IOS);
        ex.architecture = isMobile ? BRAHMA_ARCHITECTURE_ARM64 : brahma_current_arch();
    }

    if (ex.runArgCount)
        ex.flags |= BRAHMA_ARGS_FLAG_RUN;

    // -quick: absolute, since the unity file includes the sources by path
    static char quickFullPath[4096];
    if (ex.quickSource)
    {
        #if defined(_WIN32)
        DWORD length = GetFullPathNameA(ex.quickSource, sizeof(quickFullPath), quickFullPath, NULL);
        bool  found  = length && length < sizeof(quickFullPath) && GetFileAttributesA(quickFullPath) != INVALID_FILE_ATTRIBUTES;
        #else
        bool  found  = realpath(ex.quickSource, quickFullPath) != NULL;
        #endif
        if (!found)
        {
            brahma_exec_print(BRAHMA_LOG_ERROR "Can't find '%s' (from -quick).\n", ex.quickSource);
            return 1;
        }

        ex.quickSource = quickFullPath;
    }

    // find, (re)build if needed, and load the lib/pkg dll; -quick needs none
    if (!ex.quickSource)
    {
        Brahma_Libs_Pkgs_Args libsPkgsArgs;
        libsPkgsArgs.argc             = argc;
        libsPkgsArgs.argv             = argv;
        libsPkgsArgs.intermediateDir  = ex.intermediateOutputDir;
        libsPkgsArgs.cxx              = libsPkgsCxx;
        libsPkgsArgs.debugInfo        = libsPkgsDebugInfo;
        libsPkgsArgs.singleThreaded   = !!(ex.flags & BRAHMA_ARGS_FLAG_SINGLE_THREADED);
        libsPkgsArgs.reportJobTimings = !!(ex.flags & BRAHMA_ARGS_FLAG_REPORT_JOB_TIMINGS);

        Brahma_Libs_Pkgs libsPkgs;
        if (!brahma_load_libs_pkgs(libsPkgsArgs, &libsPkgs))
            return 1;

        ex.pkgCount        = libsPkgs.getPackageCount();
        ex.libCount        = libsPkgs.getLibraryCount();
        ex.createPackages  = libsPkgs.createPackages;
        ex.createLibraries = libsPkgs.createLibraries;
    }

    return (!brahma_execute(ex))             ? 1           : // failed to build
           (ex.flags & BRAHMA_ARGS_FLAG_RUN) ? runExitCode : // ran the program and it has an exit code
                                               0           ; // success
}

#ifdef __cplusplus
extern "C" {
#endif

// -----------------------------------------------------------------------------------------------------------------------------
// lib/pkg dll

#if defined(_WIN32)
    #define BRAHMA_LIBS_PKGS_DLL_NAME "brahma_libs_pkgs.dll"
#elif defined(__APPLE__)
    #define BRAHMA_LIBS_PKGS_DLL_NAME "brahma_libs_pkgs.bundle"
#else
    #define BRAHMA_LIBS_PKGS_DLL_NAME "brahma_libs_pkgs.so"
#endif

#define BRAHMA_LIBS_PKGS_HISTORY_MAGIC   0x504C5242u // "BRLP"
#define BRAHMA_LIBS_PKGS_ENTRY_LIBRARY   0u
#define BRAHMA_LIBS_PKGS_ENTRY_PACKAGE   1u
#define BRAHMA_LIBS_PKGS_LIBRARY_SUFFIX  "._lib.h"
#define BRAHMA_LIBS_PKGS_PACKAGE_SUFFIX  "._pkg.h"

// one found `._lib.h`/`._pkg.h` file
typedef struct
{
    const char*    path;      // forward slashes
    const char*    owningDir; // libraries only: the directory that holds the `._lib.h`
    const char*    name;      // file name without the suffix
    uint32_t       kind;      // BRAHMA_LIBS_PKGS_ENTRY_*
    const uint8_t* contents;  // NULL for an empty file
    size_t         size;
    bool           read;
} Brahma_Libs_Pkgs_Entry;

BRAHMA_DECLARE_ARRAY_LIST(Libs_Pkgs_Entry, libs_pkgs_entry, Brahma_Libs_Pkgs_Entry)

typedef struct
{
    Brahma_Libs_Pkgs_Entry_Array_List* entries;
    const char*                        owningDir; // the library directory being visited; NULL while visiting the search dir
} Brahma_Libs_Pkgs_Visitor_Payload;

// appends the entry for `path`; its name is the file name without its `suffixLen`-byte suffix
static void brahma_libs_pkgs_add_entry(Brahma_Libs_Pkgs_Entry_Array_List* entries, const char* path, const char* owningDir, uint32_t kind, size_t suffixLen)
{
    const char* fileName = strrchr(path, '/');
    fileName = fileName ? fileName + 1 : path;

    size_t nameLen = strlen(fileName) - suffixLen;
    char*  name    = (char*) brahma_push_memory(nameLen + 1, 1);
    memcpy(name, fileName, nameLen);
    name[nameLen] = '\0';

    Brahma_Libs_Pkgs_Entry entry;
    memset(&entry, 0, sizeof(entry));
    entry.path      = brahma_sprintf("%s", path); // the visitor's path is only valid during the call
    entry.owningDir = owningDir;
    entry.name      = name;
    entry.kind      = kind;
    brahma_append_libs_pkgs_entry_to_array_list(entries, entry);
}

// search dir: every subdirectory is a library dir, every `._pkg.h` a package; library dir: every `._lib.h` a library
static bool brahma_libs_pkgs_visitor(void* rawPayload, const char* path, bool isDirectory, bool* exploreCurrentDirectory)
{
    Brahma_Libs_Pkgs_Visitor_Payload* payload = (Brahma_Libs_Pkgs_Visitor_Payload*) rawPayload;
    *exploreCurrentDirectory = false;

    if (payload->owningDir)
    {
        if (!isDirectory && brahma_path_has_extension(path, BRAHMA_LIBS_PKGS_LIBRARY_SUFFIX))
            brahma_libs_pkgs_add_entry(payload->entries, path, payload->owningDir, BRAHMA_LIBS_PKGS_ENTRY_LIBRARY, sizeof(BRAHMA_LIBS_PKGS_LIBRARY_SUFFIX) - 1);
    }
    else if (isDirectory)
    {
        Brahma_Libs_Pkgs_Visitor_Payload libraryPayload;
        libraryPayload.entries   = payload->entries;
        libraryPayload.owningDir = brahma_sprintf("%s", path);
        brahma_iterate_directory(path, false, &libraryPayload, brahma_libs_pkgs_visitor);
    }
    else if (brahma_path_has_extension(path, BRAHMA_LIBS_PKGS_PACKAGE_SUFFIX))
    {
        brahma_libs_pkgs_add_entry(payload->entries, path, NULL, BRAHMA_LIBS_PKGS_ENTRY_PACKAGE, sizeof(BRAHMA_LIBS_PKGS_PACKAGE_SUFFIX) - 1);
    }

    return true;
}

// the history blob: the whole of `brahma_libs_pkgs_previous.bin`, compared byte for byte (format in docs/brahma-v2/libs-pkgs-dll.md)
static uint8_t* brahma_libs_pkgs_append_bytes(uint8_t* cursor, const void* bytes, size_t size)
{
    if (size)
        memcpy(cursor, bytes, size);
    return cursor + size;
}

static uint8_t* brahma_libs_pkgs_append_u32(uint8_t* cursor, uint32_t value) { return brahma_libs_pkgs_append_bytes(cursor, &value, sizeof(value)); }
static uint8_t* brahma_libs_pkgs_append_u64(uint8_t* cursor, uint64_t value) { return brahma_libs_pkgs_append_bytes(cursor, &value, sizeof(value)); }

static size_t brahma_libs_pkgs_build_history(
    const Brahma_String_Array_List*          searchDirs,
    const Brahma_Libs_Pkgs_Entry_Array_List* entries,
    uint32_t                                 flags,
    uint8_t**                                outBlob)
{
    size_t size = 5 * sizeof(uint32_t);
    for (size_t i = 0; i < searchDirs->count; i++)
        size += sizeof(uint32_t) + strlen(searchDirs->data[i]);
    for (size_t i = 0; i < entries->count; i++)
        size += 2 * sizeof(uint32_t) + sizeof(uint64_t) + strlen(entries->data[i].path) + entries->data[i].size;

    uint8_t* blob   = (uint8_t*) brahma_push_memory(size, 8);
    uint8_t* cursor = blob;
    cursor = brahma_libs_pkgs_append_u32(cursor, BRAHMA_LIBS_PKGS_HISTORY_MAGIC);
    cursor = brahma_libs_pkgs_append_u32(cursor, BRAHMA_VERSION);
    cursor = brahma_libs_pkgs_append_u32(cursor, flags);
    cursor = brahma_libs_pkgs_append_u32(cursor, (uint32_t) searchDirs->count);
    cursor = brahma_libs_pkgs_append_u32(cursor, (uint32_t) entries->count);

    for (size_t i = 0; i < searchDirs->count; i++)
    {
        size_t len = strlen(searchDirs->data[i]);
        cursor = brahma_libs_pkgs_append_u32(cursor, (uint32_t) len);
        cursor = brahma_libs_pkgs_append_bytes(cursor, searchDirs->data[i], len);
    }

    for (size_t i = 0; i < entries->count; i++)
    {
        const Brahma_Libs_Pkgs_Entry* entry = &(entries->data[i]);
        size_t pathLen = strlen(entry->path);
        cursor = brahma_libs_pkgs_append_u32(cursor, entry->kind);
        cursor = brahma_libs_pkgs_append_u32(cursor, (uint32_t) pathLen);
        cursor = brahma_libs_pkgs_append_u64(cursor, (uint64_t) entry->size);
        cursor = brahma_libs_pkgs_append_bytes(cursor, entry->path, pathLen);
        cursor = brahma_libs_pkgs_append_bytes(cursor, entry->contents, entry->size);
    }

    *outBlob = blob;
    return size;
}

// the unit compiled into the dll: brahma's library interface, every entry, then the listing that registers them
static bool brahma_libs_pkgs_write_unit(const char* path, const char* brahmaHeaderPath, const Brahma_Libs_Pkgs_Entry_Array_List* entries)
{
    FILE* file = fopen(path, "wb");
    if (!file)
        return false;

    fprintf(file, "// This file is auto-generated by Brahma. Do not edit manually.\n");
    fprintf(file, "#define BRAHMA_LIBRARY\n");
    fprintf(file, "#define BRAHMA_LIBS_PKGS\n");
    fprintf(file, "#include \"%s\"\n\n", brahmaHeaderPath);

    for (size_t i = 0; i < entries->count; i++)
        fprintf(file, "#include \"%s\"\n", entries->data[i].path);

    size_t libraryCount = 0, packageCount = 0;

    fprintf(file, "\nBRAHMA_BEGIN_LISTING_LIBRARIES()\n");
    for (size_t i = 0; i < entries->count; i++)
    {
        const Brahma_Libs_Pkgs_Entry* entry = &(entries->data[i]);
        if (entry->kind != BRAHMA_LIBS_PKGS_ENTRY_LIBRARY)
            continue;

        fprintf(file, "BRAHMA_ADD_LIBRARY(\"%s\", \"%s\", %s)\n", entry->owningDir, entry->path, entry->name);
        libraryCount++;
    }
    fprintf(file, "BRAHMA_END_LISTING_LIBRARIES()\n");

    fprintf(file, "\nBRAHMA_BEGIN_LISTING_PACKAGES()\n");
    for (size_t i = 0; i < entries->count; i++)
    {
        const Brahma_Libs_Pkgs_Entry* entry = &(entries->data[i]);
        if (entry->kind != BRAHMA_LIBS_PKGS_ENTRY_PACKAGE)
            continue;

        fprintf(file, "BRAHMA_ADD_PACKAGE(\"%s\", %s)\n", entry->path, entry->name);
        packageCount++;
    }
    fprintf(file, "BRAHMA_END_LISTING_PACKAGES()\n");

    fprintf(file, "\nBRAHMA_LIBRARY_COUNT(%zu)\n", libraryCount);
    fprintf(file, "BRAHMA_PACKAGE_COUNT(%zu)\n", packageCount);

    return fclose(file) == 0;
}

static Brahma_String_Array_List brahma_libs_pkgs_compile_args(
    Brahma_Libs_Pkgs_Args args,
    const char*           intermediateDir,
    const char*           libsPkgsDir,
    const char*           unitPath,
    const char*           dllPath)
{
    Brahma_String_Array_List cmd = { NULL, 0, 0 };

    #if defined(_WIN32)
    {
        // the toolchain is the same one the build uses (host architecture), so the compile needs no vcvars environment; the dll
        // links against the executable's import lib
        const char* archName      = BRAHMA_ARCHITECTURE_NAMES[brahma_current_arch()];
        const char* toolchainPath = NULL;
        const char* binPath       = NULL;
        const char* kitPath       = NULL;
        const char* kitVersion    = NULL;
        if (!brahma_find_windows_toolchain(brahma_current_arch(), brahma_sprintf("%s/toolchain-windows-%s.txt", intermediateDir, archName),
                &toolchainPath, &binPath, &kitPath, &kitVersion))
            return cmd; // empty

        brahma_append_string_to_array_list(&cmd, brahma_sprintf("%s\\cl.exe", binPath));
        brahma_append_string_to_array_list(&cmd, brahma_sprintf("/I%s\\include", toolchainPath));
        if (kitPath && kitVersion)
        {
            brahma_append_string_to_array_list(&cmd, brahma_sprintf("/I%s/Include/%s/um", kitPath, kitVersion));
            brahma_append_string_to_array_list(&cmd, brahma_sprintf("/I%s/Include/%s/shared", kitPath, kitVersion));
            brahma_append_string_to_array_list(&cmd, brahma_sprintf("/I%s/Include/%s/ucrt", kitPath, kitVersion));
        }

        brahma_append_string_to_array_list(&cmd, "/nologo");
        brahma_append_string_to_array_list(&cmd, "/Wall");
        brahma_append_string_to_array_list(&cmd, "/WX");
        brahma_append_string_to_array_list(&cmd, "/diagnostics:caret");
        brahma_append_string_to_array_list(&cmd, "/Zc:preprocessor");
        brahma_append_string_to_array_list(&cmd, "/fp:fast");
        brahma_append_string_to_array_list(&cmd, "/Od");
        brahma_append_string_to_array_list(&cmd, args.cxx ? "/std:c++20" : "/std:c17");
        if (args.cxx)
            brahma_append_string_to_array_list(&cmd, "/Zc:strictStrings-");

        if (args.debugInfo)
        {
            brahma_append_string_to_array_list(&cmd, "/LDd");
            brahma_append_string_to_array_list(&cmd, "/MTd");
            brahma_append_string_to_array_list(&cmd, "/D_DEBUG");
            brahma_append_string_to_array_list(&cmd, "/Zi");
            brahma_append_string_to_array_list(&cmd, brahma_sprintf("/Fd:%s/brahma_libs_pkgs.pdb", libsPkgsDir));
        }
        else
        {
            brahma_append_string_to_array_list(&cmd, "/LD");
            brahma_append_string_to_array_list(&cmd, "/MT");
            brahma_append_string_to_array_list(&cmd, "/DNDEBUG");
        }

        brahma_append_string_to_array_list(&cmd, unitPath);
        brahma_append_string_to_array_list(&cmd, brahma_sprintf("/Fe:%s", dllPath));
        brahma_append_string_to_array_list(&cmd, brahma_sprintf("/Fo:%s/brahma_libs_pkgs.obj", libsPkgsDir));
        brahma_append_string_to_array_list(&cmd, "/link");
        brahma_append_string_to_array_list(&cmd, brahma_sprintf("/LIBPATH:%s\\lib\\%s", toolchainPath, archName));
        if (kitPath && kitVersion)
        {
            brahma_append_string_to_array_list(&cmd, brahma_sprintf("/LIBPATH:%s/Lib/%s/ucrt/%s", kitPath, kitVersion, archName));
            brahma_append_string_to_array_list(&cmd, brahma_sprintf("/LIBPATH:%s/Lib/%s/um/%s", kitPath, kitVersion, archName));
        }
        brahma_append_string_to_array_list(&cmd, brahma_sprintf("%s/brahma.lib", intermediateDir));
    }
    #else
    {
        #if defined(__APPLE__)
            brahma_append_string_to_array_list(&cmd, args.cxx ? "clang++" : "clang");
        #else
            brahma_append_string_to_array_list(&cmd, args.cxx ? "g++" : "gcc");
        #endif

        brahma_append_string_to_array_list(&cmd, "-Wall");
        brahma_append_string_to_array_list(&cmd, "-Werror");
        brahma_append_string_to_array_list(&cmd, args.cxx ? "-std=c++20" : "-std=c17");
        brahma_append_string_to_array_list(&cmd, "-ffast-math");
        brahma_append_string_to_array_list(&cmd, "-O0");
        brahma_append_string_to_array_list(&cmd, args.debugInfo ? "-DDEBUG" : "-DNDEBUG");
        if (args.debugInfo)
            brahma_append_string_to_array_list(&cmd, "-g");

        #if defined(__APPLE__)
            // a bundle may leave symbols for the executable that loads it; ld64 checks them against it at link time
            brahma_append_string_to_array_list(&cmd, "-bundle");
            brahma_append_string_to_array_list(&cmd, "-bundle_loader");
            brahma_append_string_to_array_list(&cmd, brahma_sprintf("%s/brahma", intermediateDir));
        #else
            // the executable is linked with -rdynamic, so the undefined symbols resolve against it at load time
            brahma_append_string_to_array_list(&cmd, "-shared");
            brahma_append_string_to_array_list(&cmd, "-fPIC");
        #endif

        brahma_append_string_to_array_list(&cmd, unitPath);
        brahma_append_string_to_array_list(&cmd, "-o");
        brahma_append_string_to_array_list(&cmd, dllPath);
    }
    #endif

    return cmd;
}

static bool brahma_libs_pkgs_find_symbol(Brahma_Dynamic_Library library, const char* name, void* outFunction, size_t functionSize)
{
    void* symbol = brahma_find_dynamic_library_symbol(library, name);
    if (!symbol)
    {
        brahma_log(BRAHMA_LOG_ERROR "The lib/pkg dll has no '%s'.\n", name);
        return false;
    }

    // data to function pointer, without the cast warnings
    memcpy(outFunction, &symbol, functionSize);
    return true;
}

// the runtime is initialised; every allocation is freed when it shuts down, so only `out` may outlive this
static bool brahma_load_libs_pkgs_with_runtime(Brahma_Libs_Pkgs_Args args, Brahma_Libs_Pkgs* out)
{
    int64_t startTime = brahma_get_time_monotonic(), time = 0, lastTime = startTime;

    if (!args.intermediateDir || !args.intermediateDir[0])
    {
        brahma_log(BRAHMA_LOG_ERROR "No intermediate output directory specified. Use as: *.exe -intermediate_output intermediateOutputDirectory.\n");
        return false;
    }

    const char* intermediateDir = brahma_clean_dir(args.intermediateDir);
    const char* libsPkgsDir     = brahma_sprintf("%s/__LibsPkgs", intermediateDir);
    const char* historyPath     = brahma_sprintf("%s/brahma_libs_pkgs_previous.bin", libsPkgsDir);
    const char* dllPath         = brahma_sprintf("%s/" BRAHMA_LIBS_PKGS_DLL_NAME, libsPkgsDir);
    const char* unitPath        = brahma_sprintf("%s/brahma_libs_pkgs.%s", libsPkgsDir, args.cxx ? "cpp" : "c");

    if (!brahma_ensure_dir(brahma_sprintf("%s", libsPkgsDir)))
    {
        brahma_log(BRAHMA_LOG_ERROR "Failed to create the lib/pkg directory at '%s'.\n", libsPkgsDir);
        return false;
    }

    // the history file is read while the search dirs are walked
    const uint8_t* history     = NULL;
    size_t         historySize = 0;
    bool           historyRead = false;

    Brahma_Job_Handle historyHandle;
    {
        Brahma_Read_File_Job job;
        job.path        = historyPath;
        job.outContents = &history;
        job.outSize     = &historySize;
        job.outRead     = &historyRead;

        Brahma_Job_Handle noDependency = { 0 };
        historyHandle = brahma_queue_read_file_job(&job, noDependency);
    }

    // find the entries; sorted per search dir, so the directory listing order never counts as a change
    Brahma_String_Array_List          searchDirs = { NULL, 0, 0 };
    Brahma_Libs_Pkgs_Entry_Array_List entries    = { NULL, 0, 0 };
    for (int i = 1; i < args.argc && strcmp(args.argv[i], "--"); i++)
    {
        if (strcmp(args.argv[i], "-lib_search_dir") || i + 1 >= args.argc)
            continue;

        const char* searchDir = brahma_clean_dir(args.argv[++i]);
        brahma_append_string_to_array_list(&searchDirs, searchDir);

        size_t firstEntry = entries.count;

        Brahma_Libs_Pkgs_Visitor_Payload payload;
        payload.entries   = &entries;
        payload.owningDir = NULL;
        brahma_iterate_directory(searchDir, false, &payload, brahma_libs_pkgs_visitor);

        // insertion sort, by path; ~50 entries
        for (size_t j = firstEntry + 1; j < entries.count; j++)
        {
            Brahma_Libs_Pkgs_Entry entry = entries.data[j];
            size_t k = j;
            for (; k > firstEntry && strcmp(entries.data[k - 1].path, entry.path) > 0; k--)
                entries.data[k] = entries.data[k - 1];
            entries.data[k] = entry;
        }
    }

    if (!searchDirs.count)
    {
        brahma_log(BRAHMA_LOG_ERROR "No search directories specified with -lib_search_dir. Use as: *.exe -lib_search_dir directory (can be specified multiple times).\n");
        brahma_wait_for_jobs(historyHandle);
        return false;
    }

    // read every entry; one job each, the entries array is final from here on
    {
        Brahma_Job_Handle* handles = BRAHMA_PUSH_STRUCT_ARRAY(Brahma_Job_Handle, entries.count + 1);
        for (size_t i = 0; i < entries.count; i++)
        {
            Brahma_Libs_Pkgs_Entry* entry = &(entries.data[i]);

            Brahma_Read_File_Job job;
            job.path        = entry->path;
            job.outContents = &(entry->contents);
            job.outSize     = &(entry->size);
            job.outRead     = &(entry->read);

            Brahma_Job_Handle noDependency = { 0 };
            handles[i] = brahma_queue_read_file_job(&job, noDependency);
        }

        handles[entries.count] = historyHandle;
        brahma_wait_for_jobs(brahma_combine_job_handles(handles, entries.count + 1));
    }

    bool failed = false;
    for (size_t i = 0; i < entries.count; i++)
    {
        if (!entries.data[i].read)
        {
            brahma_log(BRAHMA_LOG_ERROR "Failed to read '%s'.\n", entries.data[i].path);
            failed = true;
        }
    }

    if (failed)
        return false;

    uint8_t* blob     = NULL;
    uint32_t flags    = (args.cxx ? 1u : 0u) | (args.debugInfo ? 2u : 0u);
    size_t   blobSize = brahma_libs_pkgs_build_history(&searchDirs, &entries, flags, &blob);

    uint64_t dllSize = 0, dllModificationTime = 0;
    bool upToDate = historyRead
        && historySize == blobSize
        && !memcmp(history, blob, blobSize)
        && brahma_get_file_info(dllPath, &dllSize, &dllModificationTime);

    PROFILE_SECTION_END("libs/pkgs: find");

    if (!upToDate)
    {
        brahma_log(BRAHMA_LOG_INFO "Building the lib/pkg dll from %zu files.\n", entries.count);

        // no history until this build is known to be good, so a failure anywhere below rebuilds next time
        remove(historyPath);

        // the path of this header, as given to the compiler when the build tool was built
        char* brahmaHeaderPath = brahma_sprintf("%s", __FILE__);
        for (char* c = brahmaHeaderPath; *c; c++) { if (*c == '\\') *c = '/'; }

        if (!brahma_libs_pkgs_write_unit(unitPath, brahmaHeaderPath, &entries))
        {
            brahma_log(BRAHMA_LOG_ERROR "Failed to write the lib/pkg unit to '%s'.\n", unitPath);
            return false;
        }

        Brahma_String_Array_List cmd = brahma_libs_pkgs_compile_args(args, intermediateDir, libsPkgsDir, unitPath, dllPath);
        if (!cmd.count)
            return false; // no toolchain; already logged

        Brahma_Process process = brahma_start_process(cmd, NULL);
        if (!process)
        {
            brahma_log(BRAHMA_LOG_ERROR "Failed to start the compiler ('%s') for the lib/pkg dll.\n", cmd.data[0]);
            return false;
        }

        char* output   = NULL;
        int   exitCode = brahma_wait_for_process(process, &output);
        if (exitCode != 0)
        {
            brahma_log(BRAHMA_LOG_ERROR "Failed to compile the lib/pkg dll (exit code %d); a `._lib.h` or `._pkg.h` file is broken:\n%s\n",
                exitCode, (output ? output : ""));
            return false;
        }

        PROFILE_SECTION_END("libs/pkgs: compile");
    }

    Brahma_Dynamic_Library library = brahma_load_dynamic_library(dllPath);
    if (!library)
    {
        brahma_log(BRAHMA_LOG_ERROR "Failed to load the lib/pkg dll '%s'.\n", dllPath);
        return false;
    }

    if (!brahma_libs_pkgs_find_symbol(library, "brahma_get_package_count",    &(out->getPackageCount), sizeof(out->getPackageCount))
        || !brahma_libs_pkgs_find_symbol(library, "brahma_get_library_count",    &(out->getLibraryCount), sizeof(out->getLibraryCount))
        || !brahma_libs_pkgs_find_symbol(library, "brahma_create_all_packages",  &(out->createPackages),  sizeof(out->createPackages))
        || !brahma_libs_pkgs_find_symbol(library, "brahma_create_all_libraries", &(out->createLibraries), sizeof(out->createLibraries)))
    {
        return false;
    }

    PROFILE_SECTION_END("libs/pkgs: load");

    // recorded only once the new dll is known to load
    if (!upToDate)
    {
        const char* tmpPath = brahma_sprintf("%s.tmp", historyPath);
        FILE*       file    = fopen(tmpPath, "wb");
        bool        written = file && fwrite(blob, 1, blobSize, file) == blobSize;
        written = (file && fclose(file) == 0) && written;

        if (!written || !brahma_replace_file(tmpPath, historyPath))
            brahma_log(BRAHMA_LOG_WARNING "Failed to write '%s'; the lib/pkg dll will be rebuilt next time.\n", historyPath);

        PROFILE_SECTION_END("libs/pkgs: write history");
    }

    brahma_log(BRAHMA_LOG_PROFILE "'libs/pkgs': %s, %.2f ms in total.\n", upToDate ? "up to date" : "rebuilt",
        (double) (brahma_get_time_monotonic() - startTime) / 1000000.0);

    return true;
}

bool brahma_load_libs_pkgs(Brahma_Libs_Pkgs_Args args, Brahma_Libs_Pkgs* out)
{
    memset(out, 0, sizeof(*out));

    brahma_initialise_internal_logger(brahma_exec_log);
    brahma_initialise_internal_allocator();
    {
        Brahma_Job_System_Args jobSystemArgs;
        jobSystemArgs.singleThreaded   = args.singleThreaded;
        jobSystemArgs.reportJobTimings = args.reportJobTimings;
        brahma_initialise_job_system(jobSystemArgs);
    }

    bool loaded = brahma_load_libs_pkgs_with_runtime(args, out);

    brahma_shutdown_job_system();
    brahma_shutdown_internal_allocator();
    brahma_shutdown_internal_logger();

    return loaded;
}

#undef BRAHMA_LIBS_PKGS_DLL_NAME
#undef BRAHMA_LIBS_PKGS_HISTORY_MAGIC
#undef BRAHMA_LIBS_PKGS_ENTRY_LIBRARY
#undef BRAHMA_LIBS_PKGS_ENTRY_PACKAGE
#undef BRAHMA_LIBS_PKGS_LIBRARY_SUFFIX
#undef BRAHMA_LIBS_PKGS_PACKAGE_SUFFIX

#endif//defined(BRAHMA_EXEC)

// =============================================================================================================================
// Lib/pkg listing (used by the unit that the build tool generates for the lib/pkg dll).
#if defined(BRAHMA_LIBS_PKGS)

#if defined(_WIN32)
    #define BRAHMA_LIBS_PKGS_EXPORT __declspec(dllexport)
#else
    #define BRAHMA_LIBS_PKGS_EXPORT __attribute__((visibility("default")))
#endif

// found by name by the build tool, after it loads the dll
BRAHMA_LIBS_PKGS_EXPORT size_t brahma_get_package_count(void);
BRAHMA_LIBS_PKGS_EXPORT size_t brahma_get_library_count(void);
BRAHMA_LIBS_PKGS_EXPORT void brahma_create_all_packages(Brahma_Platform platform, Brahma_Architecture architecture, bool includeDebugInfo, Brahma_Package_Array_List* packages);
BRAHMA_LIBS_PKGS_EXPORT void brahma_create_all_libraries(Brahma_Library_Array_List* libraries, const Brahma_Package* package);

#define BRAHMA_BEGIN_LISTING_PACKAGES() \
    void brahma_create_all_packages(Brahma_Platform platform, Brahma_Architecture architecture, bool includeDebugInfo, Brahma_Package_Array_List* packages) { \
        Brahma_Package currentPackage; \
        (void) currentPackage;

#define BRAHMA_END_LISTING_PACKAGES() \
    }

#define BRAHMA_BEGIN_LISTING_LIBRARIES() \
    void brahma_create_all_libraries(Brahma_Library_Array_List* libraries, const Brahma_Package* package) { \
        Brahma_Library currentLibrary; \
        (void) currentLibrary;

#define BRAHMA_END_LISTING_LIBRARIES() \
    }

#define BRAHMA_PACKAGE_COUNT(x) \
    size_t brahma_get_package_count(void) { return x; }

#define BRAHMA_LIBRARY_COUNT(x) \
    size_t brahma_get_library_count(void) { return x; }

#define BRAHMA_ADD_PACKAGE(owningFile_, packageName) \
    memset(&currentPackage, 0, sizeof(currentPackage)); \
    currentPackage.name = #packageName; \
    currentPackage.owningFile = owningFile_; \
    currentPackage.platform = platform; \
    currentPackage.architecture = architecture; \
    currentPackage.includeDebugInfo = includeDebugInfo; \
    brahma_implement_package_##packageName(&currentPackage); \
    brahma_append_package_to_array_list(packages, currentPackage);

#define BRAHMA_ADD_LIBRARY(owningDir_, owningFile_, libraryName) \
    memset(&currentLibrary, 0, sizeof(currentLibrary)); \
    currentLibrary.name = #libraryName; \
    currentLibrary.owningFile = owningFile_; \
    currentLibrary.owningDir = owningDir_; \
    brahma_implement_library_##libraryName(package, &currentLibrary); \
    brahma_append_library_to_array_list(libraries, currentLibrary);

#endif//defined(BRAHMA_LIBS_PKGS)

#ifdef __cplusplus
} // extern "C"
#endif

#endif//BRAHMA_H
