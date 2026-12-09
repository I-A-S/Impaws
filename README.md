<div align="center">
  <img src="logo.png" alt="Impaws Logo" width="170" style="border-radius: 1.15rem;"/>
  <br/>

  <img src="https://img.shields.io/badge/license-Apache_2.0-darkblue.svg" alt="License"/>
  <img src="https://img.shields.io/badge/standard-C%2B%2B20-darkred.svg" alt="C++ Standard"/>
  <img src="https://img.shields.io/badge/compiler-MSVC | Clang | GCC-darkgreen.svg" alt="Compiler"/>
  <img src="https://img.shields.io/badge/platforms-Linux | Windows | macOS | WASM-darkslateblue.svg" alt="Platforms"/>

  <p style="padding-top: 0.2rem;">
    <b>Impaws: Modern Asset Importer Library</b>
  </p>
</div>

Impaws is a C++20 library for importing 3D assets: meshes, materials, scenes, skeletons and animations. It is written the [Rigid C++](https://github.com/I-A-S/Rigid-Cpp) way, with no exceptions, no RTTI and explicit allocators, and is built on [Auxid](https://github.com/auxid-org/Auxid).

> **Status:** early development. The build, tests and CI are in place; the importers are not written yet, and there is no stable API.

## Building and testing

You need CMake 3.28 or newer, Ninja, and one of these compilers: Clang, Clang-CL, MSVC, or GCC 15.2+. Clone with submodules:

```bash
git clone --recursive https://github.com/I-A-S/Impaws.git
```

Then build and run the tests:

```bash
cmake --preset impaws-x64-linux
cmake --build --preset impaws-x64-linux --config Release
ctest --preset impaws-x64-linux --output-on-failure
```

| Target | Presets |
| --- | --- |
| Linux x64 | `impaws-x64-linux` (Clang), `impaws-x64-linux-gcc` |
| Linux ARM64 | `impaws-arm64-linux` (Clang cross), `impaws-arm64-linux-gcc` (GCC cross) |
| macOS | `impaws-arm64-darwin` (Homebrew LLVM: `brew install llvm ninja`) |
| Windows x64 | `impaws-x64-windows-msvc`, `impaws-x64-windows-clang`, `impaws-x64-windows-mingw-gcc`, `impaws-x64-windows` (Visual Studio) |
| Windows ARM64 | `impaws-arm64-windows-msvc`, `impaws-arm64-windows-clang`, `impaws-arm64-windows` (Visual Studio) |
| WebAssembly | `impaws-wasm32-emscripten` |

AppleClang doesn't work; use Homebrew LLVM on macOS. GCC 15.2 currently crashes when it compiles Auxid in Release. Debug builds are fine.

[CI](.github/workflows/ci.yaml) builds and tests every push and pull request to `main` on Linux (Clang), macOS, Windows (MSVC and MinGW) and WebAssembly.

## Dependencies

Auxid and the vendored libraries below are git submodules or files under `vendor/`. GLM, meshoptimizer and earcut.hpp are fetched by CMake at configure time, pinned to release tags.

| Library | License |
| --- | --- |
| [Auxid](https://github.com/auxid-org/Auxid) | Apache-2.0 or MIT |
| [ufbx](https://github.com/ufbx/ufbx) | MIT or public domain |
| [cgltf](https://github.com/jkuhlmann/cgltf) | MIT |
| [Wuffs](https://github.com/google/wuffs) | Apache-2.0 |
| [MikkTSpace](https://github.com/mmikk/MikkTSpace) | zlib |
| [stb_image_resize2](https://github.com/nothings/stb) | MIT or public domain |
| [GLM](https://github.com/g-truc/glm) | MIT or Happy Bunny |
| [meshoptimizer](https://github.com/zeux/meshoptimizer) | MIT |
| [earcut.hpp](https://github.com/mapbox/earcut.hpp) | ISC |

## Who wrote what

[AI-Human-Map.md](AI-Human-Map.md) records how much of the code in each area of Impaws was written by AI and how much by IASoft engineers. Run `python3 tools/authorship_map.py` when you change the code. CI checks it.

## License

Impaws is licensed under the [Apache License, Version 2.0](LICENSE).

Unless you explicitly state otherwise, any contribution you submit for inclusion in Impaws is licensed as above, without any additional terms or conditions.

The libraries listed under [Dependencies](#dependencies) keep their own licenses.
