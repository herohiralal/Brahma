# How do I modularise my code?

- Split your code into libraries. 
- A library is a directory with a `<Name>._lib.h` file in it.
- Headers go in `Interface/`. Sources go in `Internal/`.

```
Code/
    Core/
        Core._lib.h
        Interface/Core.h
        Internal/Core.c
    App/
        App._lib.h
        Internal/Main.c
```

The `._lib.h` file declares the library. It also lists the libraries it depends on.

```c
// Code/App/App._lib.h

// include `Brahma.h` if LSP support is desired; optional
#include "../../Brahma.h"

BRAHMA_IMPLEMENT_LIBRARY(App) // note that this name must match the dir & file name
{
    brahma_append_string_to_paged_list(&library->interfaceDependencies, "Core");
}
```

Pass the parent directory with `-lib_search_dir`:

```
brahma.bat -lib_search_dir C:\Proj\Code -package App -intermediate_output C:\Proj\Intermediate -out C:\Proj\Binaries
```

Use absolute paths for `-lib_search_dir` and `-intermediate_output`. Relative paths don't work yet.

This builds `App` and everything it depends on into an executable.

Some further details:

- If there is only one library, `-package` is optional.
- The name in `BRAHMA_IMPLEMENT_LIBRARY` must match the file name. It must be a valid C identifier.
- Repeat `-lib_search_dir` to search more directories.
- Use `internalDependencies` for a dependency that only your sources use. Your dependents don't see its headers.
- Use `interfaceDependencies` when your headers include the dependency's headers. Your dependents see them too.
- The `._lib.h` file is C code. It can check `package->platform` or `package->includeDebugInfo` and act on them.
