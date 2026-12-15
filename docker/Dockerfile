# EnGen7 dev environment
#  - Wii builds:     devkitPPC (from the official devkitPro image) + the libogc2/portlibs vendored in the repo
#  - Editor builds:  MinGW-w64 cross-compiler -> Windows EnGen7Editor.exe + engine.dll
#
# Tip: once this works, pin the base image (e.g. devkitpro/devkitppc:<date-tag> or @sha256:...)
# so every machine gets the exact same devkitPPC that libogc2 was built against.
FROM devkitpro/devkitppc:latest

ARG RAYLIB_TAG=6.0
ARG IMGUI_COMMIT=9dbcb2f1cc0e8a3ffac51d7f9d28efdb228db14b
ARG RLIMGUI_COMMIT=5c17e70e98ae9f50ca94bdcad0e3b3536b46a203

RUN apt-get update \
 && apt-get install -y --no-install-recommends \
        make git ca-certificates \
        gcc-mingw-w64-x86-64-posix g++-mingw-w64-x86-64-posix \
 && rm -rf /var/lib/apt/lists/*

# Desktop third-party libs, pinned to the same versions as thirdparty/ on Will's PC.
# They live in the image, so the repo doesn't need thirdparty/ checked in for container builds.
ENV ENGEN7_THIRDPARTY=/opt/engen7/thirdparty
RUN set -eux; mkdir -p "$ENGEN7_THIRDPARTY"; cd "$ENGEN7_THIRDPARTY"; \
    git clone --depth 1 --branch "$RAYLIB_TAG" https://github.com/raysan5/raylib.git raylib; \
    for spec in "imgui ocornut/imgui $IMGUI_COMMIT" "rlImgui raylib-extras/rlImgui $RLIMGUI_COMMIT"; do \
        set -- $spec; git init -q "$1"; \
        git -C "$1" fetch -q --depth 1 "https://github.com/$2.git" "$3"; \
        git -C "$1" checkout -q FETCH_HEAD; \
    done; \
    # raylib as a Windows DLL (raylib.dll + libraylibdll.a), same names the Editor Makefile expects
    make -C raylib/src -j"$(nproc)" PLATFORM=PLATFORM_DESKTOP OS=Windows_NT PLATFORM_SHELL=sh \
        CC=x86_64-w64-mingw32-gcc-posix AR=x86_64-w64-mingw32-ar RAYLIB_LIBTYPE=SHARED; \
    rm -rf raylib/.git raylib/examples raylib/projects imgui/.git rlImgui/.git

# The Wii Makefiles include /opt/devkitpro/libogc2/wii_rules. Point that at the libogc2 copy
# vendored in the repo, so the toolchain always matches whatever version is committed.
RUN ln -s /workspace/libogc2 /opt/devkitpro/libogc2 \
 && git config --system --add safe.directory '*'

COPY build.sh /usr/local/bin/engen7
RUN chmod +x /usr/local/bin/engen7

WORKDIR /workspace
CMD ["bash"]
