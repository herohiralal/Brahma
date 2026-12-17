# How do I indicate to the build system that a library can't be compiled?

Set `library->error` to a message in the library's `._lib.h` file. The build fails and shows the message.

```c
BRAHMA_IMPLEMENT_LIBRARY(DirectXRenderer)
{
    if (package->platform != BRAHMA_PLATFORM_WINDOWS)
        library->error = "DirectX is only available on Windows.";
}
```

The error only counts when the library is part of the build. A library that nothing uses doesn't fail the build.

Some further details:

- Use `brahma_sprintf` to build a message with details.
- Packages have an `error` field too. It fails the build when that package is picked.
