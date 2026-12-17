> [!WARNING]
> In a VERY early stage of development! Expect unfinished, broken and buggy code.

# About this project
A cross-platform game engine written (mostly) from scratch in C. Features software rendering, hardware rendering, GUI, a profiler and other things. Striving to be a small and performant engine with minimal dependencies. As for what 'ttt' stands for: it's a mystery.

Currently supported platforms:
- Windows
- Android
- WASM

# Project directories
- `src`: Source code. Also contains Windows platform layer implementation
- `assets`: Images, font data, etc.
- `build`: Compiled binaries and build-related files.
- `android`: Android platform layer implementation.
- `wasm`: WASM platform layer implementation. Also contains simple HTTP server code for local testing.

Some directories are basically smaller side projects - either experiments or small helper programs:
- `asset_builder`: Produces pre-rendered font bitmaps and packs them into a single asset file.
- `amalgam`: A program that combines .h and .c files into a large single file - an 'amalgam'.
- `tls`: Minimal TLS 1.2 implementation that can communicate with to an actual HTTPS server. Unfinished.

# Building on Windows
Run `build.bat` to build the project. MSVC compiler is required, and `cl` must be available in the environment.

Run `run.bat` to run the project.

# TODO list

- REGRESSION TESTS
- Sound
- Hardware rendering on ALL supported platforms
- Multithreading on ALL supported platforms
- ...
