# How do I make my project output multiple artifacts?

- Use a package. 
- Conceptually, libraries define the modules of your code. Packages define the output and how to compose the output of different libraries.
- A package lists its primary libraries. 
- Each primary library becomes one output.

Declare a package in a `<Name>._pkg.h` file, directly inside a lib search dir.

```c
// Code/Game._pkg.h
BRAHMA_IMPLEMENT_PACKAGE(Game)
{
    Brahma_Primary_Library game   = { "Game",   BRAHMA_PACKAGE_OUTPUT_TYPE_EXECUTABLE };
    Brahma_Primary_Library editor = { "Editor", BRAHMA_PACKAGE_OUTPUT_TYPE_EXECUTABLE };
    brahma_append_primary_library_to_paged_list(&package->primaryLibraries, game);
    brahma_append_primary_library_to_paged_list(&package->primaryLibraries, editor);
}
```

The name in `BRAHMA_IMPLEMENT_PACKAGE` must match the file name.

Build it with `-package`:

```
brahma.bat -lib_search_dir C:\Proj\Code -package Game -intermediate_output C:\Proj\Intermediate -out C:\Proj\Binaries
```

This makes `Game.exe` and `Game-Editor.exe`. The first output takes the package name. The others add their library name.

Some further details:

- An output can also be a dynamic or static library. Use `BRAHMA_PACKAGE_OUTPUT_TYPE_DYNAMIC_LIBRARY` or `BRAHMA_PACKAGE_OUTPUT_TYPE_STATIC_LIBRARY`.
- Declare as many packages as you need. Pick one with `-package`. Without `-package`, the first one is built.
- `-package` also takes a library name. If no package has that name, Brahma builds that library alone as an executable.
- Packages can inject macro definitions with `package->definitions`. They apply to every library in the package.
- The `._pkg.h` file is C code. It can check `package->platform` and add outputs per platform.
- `-run` runs the first output.
