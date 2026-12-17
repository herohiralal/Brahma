# BRAHMA

"Brahma", as in the revered creator of everything.

This mini-library is supposed to be a small and portable build tool / build system. It divides up your source code into different libraries and then builds them as required.

## Why use Brahma?

Brahma has been designed ground up with these guiding principles:
- **Ease of Integration:** 
  - Integrate painlessly into any project. 
  - Does not require any third-party tools, just C/C++ build tools you'll be using anyway.
  - It's just 3 source files that can be dropped in anywhere. 
  - No need to learn any concept of this library unless you're interested in the usecase it covers.
  - The documentation itself is quite simple, direct, unambiguous and straightforward.
- **Easy Customisations:**
  - Easily and directly modify the source as needed without any license restrictions.
    - Clean procedural C code without requiring any obsessive manual memory management.
    - Easy-to-use job system for quickly declaring and queueing multithreaded jobs.
  - Define libraries/packages using the same language that you need to build your project in (C/C++).
- **Performance:**
  - All steps run on a multithreaded job system to allow for efficient CPU core usage.
  - Front-allocated memory usage for predictable and analysable memory requirements.
  - Incremental builds utilise a compact and cache-efficient history layout for quick diffing.
  - Aims for sub-200ms incremental builds for projects with ~100k lines on the author's 2018 Windows computer.

## QuickStart

- You need a C compiler for your host platform:
  - Windows: Visual Studio with the "Desktop development with C++" workload.
  - Linux: `gcc`, `g++` and `ar`.
  - macOS: the Xcode command line tools.
- Download `brahma-some-version.zip` from the [latest release](https://github.com/herohiralal/Brahma/releases/latest).
- Extract it somewhere next to your project.
- Build a single file using `brahma.bat -quick main.c` (Windows) or `brahma.sh -quick main.c` (OSX/Linux).
  - The program goes to `Binaries/<platform>-<arch>-dbg/`, next to `main.c`.
  - Temporary files go to `Intermediate/__Brahma/`.
- Build every file in a directory using `brahma.bat -quick .` (Windows) or `brahma.sh -quick .` (OSX/Linux).
  - This will compile all `*.c`/`*.cpp` files in the current directory.
- See [args](#args) for more args. Some examples:
  - Release Build: add `-optimised -nodebuginfo` args.
  - Change Output Dir: `-out <dir>` or `-intermediate_output <dir>` args.
- For larger projects, [split your code into libraries](.docs/modularise-code.md).

## How do I...

- [modularise my code?](.docs/modularise-code.md)
- [declare prebuilt dependencies?](.docs/prebuilt-dependencies.md)
- [make a release build?](#args) (`-optimised`/`-nodebuginfo`)
- [build for a different platform or architecture?](#args) (`-plagform`/`-arch`)
- [make it generate LSP-related files?](#args) (`-clangd`)
- [inject macro definitions?](.docs/macro-definitions.md)
- [indicate to the build system that a library can't be compiled?](.docs/library-errors.md)
- [make my project output multiple artifacts?](.docs/multiple-artifacts.md)
- [use C++ code in library or package definitions?](#args) (`-cxx`)

## Args

The scripts (`brahma.bat`/`brahma.sh`) pass every arg to Brahma. Only `-lib_search_dir`, `-intermediate_output` and `-out` are required. `-quick` replaces all three.

Give `-lib_search_dir` and `-intermediate_output` as absolute paths. Relative paths don't work yet.

Simple args:

| Arg | What it does |
| --- | --- |
| `-quick <file or dir>` | Builds one file, or the files directly in one directory. |
| `-out <dir>` | Sets the output directory. Outputs go to `<dir>/<platform>-<arch>-dbg/`. |
| `-intermediate_output <dir>` | Sets the directory for temporary files. |
| `-clean` | Rebuilds everything. By default, only what changed is rebuilt. |
| `-optimised` | Turns on optimisation. |
| `-nodebuginfo` | Turns off debug info. Outputs go to a `-rel` directory instead of `-dbg`. |
| `-warnings` | Shows compiler warnings. |
| `-warn_as_err` | Treats warnings as errors. |
| `-run` | Runs the program after building it. Put it last, or right before `--`. |
| `-- <args>` | Passes the remaining args to the program. Implies `-run`. |

Advanced args:

| Arg | What it does |
| --- | --- |
| `-lib_search_dir <dir>` | Adds a directory to search for libraries and packages. Can repeat. See [libraries](.docs/modularise-code.md). |
| `-package <name>` | Picks the package to build. Defaults to the first one. A library name also works. See [packages](.docs/multiple-artifacts.md). |
| `-run <entry point>` | Runs a dynamic library package by calling `int <entry point>(char** argv, int argc)` in it. |
| `-platform <name>` | Sets the target platform: `windows`, `linux`, `osx`, `android` or `ios`. Defaults to the host. See [cross compilation](#cross-compilation). |
| `-arch <name>` | Sets the target architecture: `x86`, `x64`, `arm32` or `arm64`. Defaults to the host. |
| `-clangd <dir>` | Writes a `.clangd` file into the directory. |
| `-cxx` | Compiles library and package files as C++. Note that this requires _all_ library/package definition files to be C++ compatible. |

Args for debugging Brahma itself:

| Arg | What it does |
| --- | --- |
| `-debug_build_tool` | Builds Brahma with debug info, so you can run it in a debugger. The script stops after building Brahma. |
| `-single_threaded` | Runs every job on one thread. |
| `-job_timings` | Reports how long each job took. |

## Cross-Compilation

Use `-platform` and `-arch` to pick the target. Each target needs its own toolchain. Brahma finds the toolchain itself.

Brahma can't build for another platform yet. Each host builds only for itself:

| Host | Targets | Toolchain |
| --- | --- | --- |
| **Windows** | `windows` with `x64`, `x86` or `arm64` | MSVC, from Visual Studio. Install the MSVC build tools for each target architecture. |
| **Linux** | `linux`, host architecture only | `gcc`, `g++` and `ar`. |
| **macOS** | `osx`, host architecture only | `clang`, `clang++` and `ar`, from the Xcode command line tools. |
| **Android** | `android` with `arm32`, `arm64`, `x64` or `x86` | _currently unsupported_ |
| **iOS** | `ios` with `arm64` | _currently unsupported_ |

> `-run` only works when compiling for the host platform + architecture
