# How do I inject macro definitions?

Add them to the library in its `._lib.h` file. Each definition is a name and a value.

```c
BRAHMA_IMPLEMENT_LIBRARY(Renderer)
{
    Brahma_String_KVP maxLights = { "RENDERER_MAX_LIGHTS", "16" };
    brahma_append_definition_to_paged_list(&library->interfaceDefinitions, maxLights);

    Brahma_String_KVP shaderDir = { "RENDERER_SHADER_DIR", "\"Shaders/\"" };
    brahma_append_definition_to_paged_list(&library->internalDefinitions, shaderDir);
}
```

- `interfaceDefinitions` apply to the library and to every library that depends on it.
- `internalDefinitions` apply to the library only.

Common uses are feature switches, limits, version numbers, and export or import macros.

Some further details:

- The `._lib.h` file is C code. Add a definition only for some builds, for example when `package->includeDebugInfo` is set.
- Packages have `definitions` too. They apply to every library in the package.
- A value that spans lines needs backslash continuations.
