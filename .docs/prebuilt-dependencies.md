# How do I declare prebuilt dependencies?

Add them to `externalDependencies` in the library's `._lib.h` file. Each entry needs a prefix.

```c
BRAHMA_IMPLEMENT_LIBRARY(Audio)
{
    brahma_append_string_to_paged_list(&library->externalDependencies, "relpath:Lib/fmod.lib");
    brahma_append_string_to_paged_list(&library->externalDependencies, "global:user32.lib");
}
```

| Prefix | Meaning |
| --- | --- |
| `relpath:` | A path relative to the library's directory. |
| `abspath:` | An absolute path. |
| `global:` | A library the linker finds by name, such as `user32.lib` or `m`. |
| `framework:` | An Apple framework, such as `Metal`. |

Every output that uses the library links these dependencies.

Some further details:

- Copy files next to the output with `filesToCopyNextToOutput`. Use it for prebuilt dynamic libraries.

    ```c
    Brahma_String_KVP dll = { "Lib/fmod.dll", "fmod.dll" }; // source, destination
    brahma_append_files_to_copy_to_paged_list(&library->filesToCopyNextToOutput, dll);
    ```

- Check `package->platform` to pick a different dependency per platform.
