#!/usr/bin/env bash
# engen7 <target> [extra make args]
#   wii          Engine        -> Engine/output/Engine.dol
#   xprac        XPracDemo     -> XPracDemo/output/XPracDemo.dol
#   gfs          GFSAcademyGame
#   editor       Editor host + engine.dll (Windows)
#   module       engine.dll only (hot reload while the editor is running)
#   all          everything above
#   clean        clean every target
#   run-<wii|xprac|gfs>   build, then send the .dol to the Wii with wiiload (set WIILOAD=tcp:<wii-ip>)
set -euo pipefail
cd "${ENGEN7_ROOT:-/workspace}"

TP="${ENGEN7_THIRDPARTY:-/opt/engen7/thirdparty}"
MINGW=x86_64-w64-mingw32
JOBS="$(nproc)"

[ -e libogc2/wii_rules ] || { echo "libogc2/ not found - run this from the wiiEngine repo root (mounted at /workspace)"; exit 1; }

dll() { "$MINGW-g++-posix" -print-file-name="$1"; }

editor_make() {
    # Command-line vars override the Makefile's := values, so the Makefile itself stays MSYS-friendly.
    # BUILD=build-docker keeps container objects away from your native MSYS build/ folder.
    make -C Editor -j"$JOBS" \
        CXX="$MINGW-g++-posix" CC="$MINGW-gcc-posix" \
        BUILD=build-docker \
        RAYLIB_DIR="$TP/raylib/src" IMGUI_DIR="$TP/imgui" RLIMGUI_DIR="$TP/rlImgui" \
        RUNTIME_DLLS="$TP/raylib/src/raylib.dll $(dll libstdc++-6.dll) $(dll libgcc_s_seh-1.dll) $(dll libwinpthread-1.dll)" \
        "$@"
}

wii_make() { local dir="$1"; shift; make -C "$dir" -j"$JOBS" "$@"; }

target="${1:-all}"; shift || true
case "$target" in
    wii)       wii_make Engine "$@" ;;
    xprac)     wii_make XPracDemo "$@" ;;
    gfs)       wii_make GFSAcademyGame "$@" ;;
    editor)    editor_make all "$@" ;;
    module)    editor_make module "$@" ;;
    run-wii)   wii_make Engine "$@" && wii_make Engine run ;;
    run-xprac) wii_make XPracDemo "$@" && wii_make XPracDemo run ;;
    run-gfs)   wii_make GFSAcademyGame "$@" && wii_make GFSAcademyGame run ;;
    all)       wii_make Engine && wii_make XPracDemo && wii_make GFSAcademyGame && editor_make all ;;
    clean)     for d in Engine XPracDemo GFSAcademyGame; do make -C "$d" clean; done; editor_make clean ;;
    *)         sed -n '2,12p' "$0"; exit 1 ;;
esac
