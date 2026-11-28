#!/bin/bash
# Build macOS VST3 and standalone bundles with Apple Clang and JUCE 8.
set -euo pipefail
cd "$(dirname "$0")"

usage() {
    cat <<'EOF'
Usage: bash ./build-macos.sh [build|tests|smoke|configure|clean]
  build      Build the VST3 and standalone app (default).
  tests      Build and run the headless DSP checks; JUCE is optional.
  smoke      Build and run the processor/editor smoke checks and screenshots.
  configure  Configure the macOS build tree without building a target.
  clean      Remove build-macos/ before building (may precede any target).

Requires macOS, Xcode Command Line Tools, CMake 3.22+, and JUCE 8.0.6.
Set GLITCHLINE_JUCE_DIR to use an existing JUCE checkout.
GLITCHLINE_MACOS_ARCHITECTURES defaults to 'arm64;x86_64'.
MACOSX_DEPLOYMENT_TARGET defaults to 11.0; JOBS defaults to the CPU count.
EOF
}

CLEAN=false
if [ "${1:-}" = clean ]; then
    CLEAN=true
    shift
fi
ACTION="${1:-build}"
case "$ACTION" in
    -h|--help) usage; exit 0 ;;
    build|tests|smoke|configure) ;;
    *) usage >&2; exit 1 ;;
esac
if [ "$#" -gt 1 ]; then
    usage >&2
    exit 1
fi

if [ "$(uname -s)" != Darwin ]; then
    echo "This script requires macOS. Use ./build.ps1 for Windows." >&2
    exit 1
fi
if ! command -v cmake >/dev/null 2>&1; then
    echo "CMake 3.22+ is required. Install it with: brew install cmake" >&2
    exit 1
fi
if ! xcrun --find clang++ >/dev/null 2>&1; then
    echo "Apple's developer tools are required. Run: xcode-select --install" >&2
    exit 1
fi

ROOT="$PWD"
BUILD_DIR="$ROOT/build-macos"
JUCE_DIR="${GLITCHLINE_JUCE_DIR:-}"
if [ -z "$JUCE_DIR" ]; then
    for candidate in "$ROOT/.tools/JUCE" "$ROOT/.tools/JUCE-8.0.6" \
                     "$ROOT/../SightLine/.tools/JUCE-8.0.6" \
                     "$ROOT/../humline/.tools/JUCE-8.0.6"; do
        if [ -f "$candidate/CMakeLists.txt" ]; then
            JUCE_DIR="$candidate"
            break
        fi
    done
fi
JUCE_DIR="${JUCE_DIR:-$ROOT/.tools/JUCE-8.0.6}"
HAVE_JUCE=false
if [ -f "$JUCE_DIR/CMakeLists.txt" ]; then
    HAVE_JUCE=true
fi
if [ "$HAVE_JUCE" = false ] && [ "$ACTION" != tests ]; then
    echo "JUCE 8.0.6 not found at $JUCE_DIR." >&2
    echo "Clone it with:" >&2
    echo "  git clone --depth 1 --branch 8.0.6 https://github.com/juce-framework/JUCE.git .tools/JUCE-8.0.6" >&2
    echo "or set GLITCHLINE_JUCE_DIR to an existing checkout." >&2
    exit 1
fi

JOBS="${JOBS:-$(sysctl -n hw.logicalcpu 2>/dev/null || echo 4)}"
if [ "$ACTION" != configure ] && ! [[ "$JOBS" =~ ^[1-9][0-9]*$ ]]; then
    echo "JOBS must be a positive integer." >&2
    exit 1
fi
if [ "$CLEAN" = true ]; then
    rm -rf "$BUILD_DIR"
fi

# Use a separate tree so the Windows build and its cached toolchain stay usable.
# Configure every time so changed JUCE paths and architecture settings take effect.
CMAKE_ARGS=(
    -S "$ROOT" -B "$BUILD_DIR" -G "Unix Makefiles"
    -DCMAKE_BUILD_TYPE=Release
    -DCMAKE_C_COMPILER="$(xcrun --find clang)"
    -DCMAKE_CXX_COMPILER="$(xcrun --find clang++)"
    -DCMAKE_OSX_ARCHITECTURES="${GLITCHLINE_MACOS_ARCHITECTURES:-arm64;x86_64}"
    -DCMAKE_OSX_DEPLOYMENT_TARGET="${MACOSX_DEPLOYMENT_TARGET:-11.0}"
    -DGLITCHLINE_JUCE_DIR="$JUCE_DIR"
)
if [ "$HAVE_JUCE" = true ]; then
    CMAKE_ARGS+=(-DGLITCHLINE_DSP_ONLY=OFF)
else
    CMAKE_ARGS+=(-DGLITCHLINE_DSP_ONLY=ON)
fi
cmake "${CMAKE_ARGS[@]}"

case "$ACTION" in
    configure)
        ;;
    tests)
        cmake --build "$BUILD_DIR" --parallel "$JOBS" --target GlitchlineTests
        "$BUILD_DIR/GlitchlineTests"
        ;;
    smoke)
        cmake --build "$BUILD_DIR" --parallel "$JOBS" --target GlitchlineSmoke
        "$BUILD_DIR/GlitchlineSmoke" --snapshot "$ROOT/docs/screenshots/glitchline.png"
        ;;
    build)
        cmake --build "$BUILD_DIR" --parallel "$JOBS" --target Glitchline_VST3 Glitchline_Standalone
        echo
        echo "Built:"
        find "$BUILD_DIR" -maxdepth 4 \( -name 'glitchline.vst3' -o -name 'glitchline.app' \) -print
        ;;
esac
