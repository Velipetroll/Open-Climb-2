#!/usr/bin/env bash
set -euo pipefail

# Open Climb 2 - Automated setup & build script (Linux)
# Usage:
#   ./setup.sh [path/to/game.apk] [--force-assets] [--skip-build]

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

APK_PATH=""
FORCE_ASSETS=0
SKIP_BUILD=0

for arg in "$@"; do
    case "$arg" in
        --force-assets) FORCE_ASSETS=1 ;;
        --skip-build)   SKIP_BUILD=1 ;;
        -h|--help)
            sed -n '3,6p' "$0" | sed 's/^# \{0,1\}//'
            exit 0
            ;;
        *)
            if [[ -z "$APK_PATH" ]]; then
                APK_PATH="$arg"
            else
                echo "Error: unexpected argument '$arg'" >&2
                exit 1
            fi
            ;;
    esac
done

TMP_DIR="$(mktemp -d)"
cleanup() { rm -rf "$TMP_DIR"; }
trap cleanup EXIT

echo "=== Open Climb 2 Setup ==="

# 1. Check required CLI tools
MISSING=()
for tool in git cmake ninja python3 unzip pkg-config protoc; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        MISSING+=("$tool")
    fi
done
if ! command -v clang++ >/dev/null 2>&1 && ! command -v g++ >/dev/null 2>&1; then
    MISSING+=("c++-compiler")
fi

if [[ ${#MISSING[@]} -gt 0 ]]; then
    echo "Missing required tools: ${MISSING[*]}" >&2
    echo "" >&2
    echo "Install dependencies:" >&2
    echo "  Arch Linux:" >&2
    echo "    sudo pacman -S --needed git cmake ninja clang protobuf pkgconf python unzip \\" >&2
    echo "      glfw glew freetype2 libpng libjpeg-turbo libwebp libtiff curl zlib openal \\" >&2
    echo "      libvorbis libogg mpg123 jsoncpp fontconfig libx11" >&2
    echo "  Ubuntu / Debian:" >&2
    echo "    sudo apt install -y git cmake ninja-build clang protobuf-compiler libprotobuf-dev \\" >&2
    echo "      pkg-config python3 unzip libglfw3-dev libglew-dev libfreetype-dev libpng-dev \\" >&2
    echo "      libjpeg-dev libwebp-dev libtiff-dev libcurl4-openssl-dev zlib1g-dev libopenal-dev \\" >&2
    echo "      libvorbis-dev libogg-dev libmpg123-dev libjsoncpp-dev libfontconfig1-dev libx11-dev" >&2
    exit 1
fi

# 2. Download Cocos2d-x v3.7 if not already present
if [[ ! -f "third_party/cocos2d-x/cocos/cocos2d.h" ]]; then
    echo "[1/4] Cloning Cocos2d-x v3.7 into third_party/cocos2d-x..."
    mkdir -p third_party
    rm -rf third_party/cocos2d-x
    git clone --depth 1 --branch cocos2d-x-3.7 https://github.com/cocos2d/cocos2d-x.git third_party/cocos2d-x
else
    echo "[1/4] third_party/cocos2d-x already present (skipping clone)."
fi

# 2b. Fetch Cocos2d-x external source deps (v3-deps-69) if missing
if [[ ! -f "third_party/cocos2d-x/external/ConvertUTF/ConvertUTF.c" ]]; then
    echo "[1/4] Fetching Cocos2d-x external deps (v3-deps-69)..."
    DEPS_DIR="$TMP_DIR/cocos-deps"
    git clone --depth 1 --filter=blob:none --sparse --branch v3-deps-69 \
        https://github.com/cocos2d/cocos2d-x-3rd-party-libs-bin.git "$DEPS_DIR"
    git -C "$DEPS_DIR" sparse-checkout set \
        clipper ConvertUTF edtaa3func flatbuffers json poly2tri tinyxml2 unzip xxhash xxtea
    for dep in clipper ConvertUTF edtaa3func flatbuffers json poly2tri tinyxml2 unzip xxhash xxtea; do
        rm -rf "third_party/cocos2d-x/external/$dep"
        cp -a "$DEPS_DIR/$dep" "third_party/cocos2d-x/external/$dep"
    done
fi

# 2c. Apply C++20/Linux & Open Climb 2 compatibility patches to Cocos2d-x v3.7
if [[ -f "tools/patch_cocos2d.py" ]]; then
    python3 tools/patch_cocos2d.py third_party/cocos2d-x
fi

# 3. Locate user-supplied APK (if not passed explicitly)
if [[ -z "$APK_PATH" ]]; then
    shopt -s nullglob
    APKS=(*.apk)
    shopt -u nullglob
    if [[ ${#APKS[@]} -ge 1 ]]; then
        APK_PATH="${APKS[0]}"
        echo "[2/4] Found APK: $APK_PATH"
    fi
fi

# 4. Extract assets/ and assets/fnx.key
if [[ -n "$APK_PATH" ]]; then
    if [[ ! -f "$APK_PATH" ]]; then
        echo "Error: APK not found: $APK_PATH" >&2
        exit 1
    fi

    if [[ "$FORCE_ASSETS" -eq 1 || ! -d "assets/Common" ]]; then
        echo "[2/4] Extracting assets from $APK_PATH..."
        if [[ "$FORCE_ASSETS" -eq 1 ]]; then
            rm -rf assets
        fi
        mkdir -p assets
        unzip -qo "$APK_PATH" "assets/*" -d .
    else
        echo "[2/4] assets/Common already exists (use --force-assets to re-extract)."
    fi

    if [[ "$FORCE_ASSETS" -eq 1 || ! -f "assets/fnx.key" ]]; then
        echo "[3/4] Extracting assets/fnx.key from $APK_PATH..."
        SO_ENTRY=""
        for candidate in \
            "lib/armeabi-v7a/libcocos2dcpp.so" \
            "lib/arm64-v8a/libcocos2dcpp.so" \
            "lib/x86/libcocos2dcpp.so" \
            "lib/x86_64/libcocos2dcpp.so"; do
            if unzip -l "$APK_PATH" "$candidate" >/dev/null 2>&1; then
                SO_ENTRY="$candidate"
                break
            fi
        done
        if [[ -z "$SO_ENTRY" ]]; then
            SO_ENTRY="$(unzip -Z1 "$APK_PATH" | grep -E '^lib/.*/libcocos2dcpp\.so$' | head -n 1 || true)"
        fi
        if [[ -z "$SO_ENTRY" ]]; then
            echo "Error: libcocos2dcpp.so not found inside $APK_PATH" >&2
            exit 1
        fi
        unzip -qo -j "$APK_PATH" "$SO_ENTRY" -d "$TMP_DIR"
        python3 tools/extract_fnx_key.py "$TMP_DIR/libcocos2dcpp.so" assets/fnx.key
    else
        echo "[3/4] assets/fnx.key already exists."
    fi
else
    # No APK found: support pre-extracted assets/ + loose libcocos2dcpp.so
    if [[ ! -d "assets/Common" ]]; then
        echo "Error: no .apk found in '$SCRIPT_DIR' and assets/Common is missing." >&2
        echo "Place your legitimate game APK in this folder (or pass its path to ./setup.sh)." >&2
        exit 1
    fi
    if [[ ! -f "assets/fnx.key" ]]; then
        if [[ -f "libcocos2dcpp.so" ]]; then
            echo "[3/4] Extracting assets/fnx.key from ./libcocos2dcpp.so..."
            python3 tools/extract_fnx_key.py libcocos2dcpp.so assets/fnx.key
        else
            echo "Error: assets/fnx.key is missing and no .apk or ./libcocos2dcpp.so was found." >&2
            exit 1
        fi
    else
        echo "[2/4] Using existing assets/Common and [3/4] assets/fnx.key."
    fi
fi

# 5. Configure & build
if [[ "$SKIP_BUILD" -eq 0 ]]; then
    echo "[4/4] Configuring & building with CMake + Ninja..."
    cmake -B build_linux -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build_linux --target hcr2_pc_clean -j"$(nproc)"
    echo ""
    echo "=== Ready! ==="
    echo "Run: ./build_linux/hcr2_pc_clean"
    echo "(Delete ./userdata to reset progress and replay the tutorial.)"
else
    echo "[4/4] Skipping build (--skip-build)."
fi
