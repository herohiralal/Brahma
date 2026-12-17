# How do I use C++ code in library or package files?

Add `-cxx` to the build command. Brahma then compiles every `._lib.h` and `._pkg.h` file as C++20.

```
brahma.bat -cxx -lib_search_dir C:\Proj\Code -intermediate_output C:\Proj\Intermediate -out C:\Proj\Binaries
```

All library and package files are compiled together. With `-cxx`, every one of them must compile as C++. Your sources are not affected. They pick C or C++ by their extension.

## Customise

- Write library and package files that are valid in both C and C++. They then work with or without `-cxx`.
