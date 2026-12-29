<p align="center">
  <img src="logo.svg" alt="Open Climb 2" width="460" />
</p>

# Open Climb 2

> *Open Climb 2 is an independent, fan-made C++20 PC engine inspired by Hill Climb Racing. It is not affiliated with or endorsed by Fingersoft.*

> **Disclaimer:** Open Climb 2 is an independent, non-commercial C++20 PC engine reimplementation created for preservation and research. This repository contains **no copyrighted game assets, binaries, or keys** — you must supply assets extracted from your own legitimate copy.

## Features
- Native x86-64 C++20 engine supporting **Linux** and **Windows**
- Full offline gameplay (Adventure, Cups, Super Cups, Garage, Upgrades, Customization, Replays/Ghosts, Shop)
- Responsive window resizing, keyboard & mouse wheel support, cross-platform autosave on close/signal

## Requirements
- CMake >= 3.20, Ninja, C++20 compiler (Clang or GCC)
- `protobuf` + `protoc`, OpenGL, OpenAL, GLFW3, FreeType, libpng, libjpeg, zlib, libvorbis, libogg, jsoncpp
- Cocos2d-x v3 cloned into `third_party/cocos2d-x/`

## Setup & Build (Linux)
> *Note: For best compatibility, assets from `0.43.0` builds are recommended (other versions may differ in layout or data format).*

```bash
# 1. Extract your own assets into ./assets/Common (or set HCR2_ASSET_ROOT)
# 2. Extract fnx.key from your own copy:
python3 tools/extract_fnx_key.py /path/to/your/libcocos2dcpp.so assets/fnx.key

# 3. Configure & build
cmake -B build_linux -G Ninja -DCMAKE_BUILD_TYPE=Release
ninja -C build_linux -j $(nproc) hcr2_pc_clean

# 4. Run
./build_linux/hcr2_pc_clean
```

## Controls
- `D` / `Right Arrow`: Gas
- `A` / `Left Arrow`: Brake / Reverse
- `Esc`: Pause / Back
- Mouse Wheel: Scroll menus & switch vehicles in Garage
