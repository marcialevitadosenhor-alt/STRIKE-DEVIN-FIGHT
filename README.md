# STRIKE DEVIN FIGHT

Development foundation for an original fighting game, with a portable C++ combat core and an early Xbox 360 RGH frontend.

## Current verified state
- Host combat core builds with CMake and GCC 14 (C++23).
- Automated host tests cover roster preservation, attacks, guard, grabs, special meter/cooldown, João transformation, combo count, stun, counter, CPU action selection and round results.
- Xbox frontend source is an early text-rendered prototype. It is not a 3D game and no XEX is included or claimed tested.
- Blender generator scripts are included under `tools/blender/`; syntax checked only. Blender execution and FBX/BLEND output remain unverified.
- Asset archive preserved under `assets/source/STRIKE_DEVIN_modelos.zip`; static OBJ/MTL/PNG exports are not rigged.

## Host build and tests
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

## Xbox 360 RGH build
The frontend targets the community `xenosworks/xsdk` toolchain. The SDK/toolchain is external and must be installed and verified separately. Configure with its toolchain file and `-DSTRIKE_BUILD_XBOX360=ON`. A host test does not prove XEX compatibility; physical RGH/JTAG testing is mandatory.

## Layout
- `src/game/` portable combat rules.
- `src/platform/xbox360/` early Xbox frontend.
- `tests/` host regression tests.
- `tools/blender/` character generation scripts.
- `assets/source/` preserved original model archive.
- `docs/` roadmap and asset audit.
