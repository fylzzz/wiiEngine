# EnGen7 in Docker

One image with everything needed to build EnGen7 on any machine with Docker:

| Target | Toolchain in the image | Output |
|---|---|---|
| Wii (`Engine`, `XPracDemo`, `GFSAcademyGame`) | devkitPPC + gamecube-tools (`elf2dol`, `gxtexconv`, `wiiload`), using the repo's own `libogc2/` and `portlibs/` | `.dol` / `.elf` |
| Editor | MinGW-w64 cross-compiler, raylib 6.0 (built as `raylib.dll`), imgui and rlImGui pinned to your current commits | `Editor/EnGen7Editor.exe`, `Editor/engine.dll` + runtime DLLs |

## Setup on a new machine

```sh
git clone https://github.com/fylzzz/wiiEngine.git
cd wiiEngine
docker compose build        # first time only, ~a few minutes
```

## Building

```powershell
.\engen7.ps1 editor     # Windows (PowerShell)
.\engen7.ps1 wii
```
```sh
./engen7.sh editor      # Linux / macOS / WSL
./engen7.sh wii
```

Targets: `wii`, `xprac`, `gfs`, `editor`, `module`, `all`, `clean`, `run-wii` / `run-xprac` / `run-gfs`, `shell`.

## Editor hot reload

The container writes its build output into the repo folder you mounted, so on Windows:

1. Run `Editor\EnGen7Editor.exe` on the host.
2. Edit engine/editor code, then run `.\engen7.ps1 module`.
3. The new `engine.dll` lands in `Editor\` and the running editor reloads it.

On macOS/Linux the editor builds but needs Wine to run, since it's a Windows app.

## Sending to a Wii

Set `WIILOAD=tcp:<wii-ip>` in your shell, or in a `.env` file next to `compose.yaml`, then run `.\engen7.ps1 run-xprac`.

## Notes

- Container objects go to `Editor/build-docker/`, kept apart from your MSYS `Editor/build/`.
- **Switching between Docker and native MSYS builds:** both copy different `libstdc++-6.dll` / `libgcc_s_seh-1.dll` / `libwinpthread-1.dll` files into `Editor/`. The Makefile copies with `cp -u`, which skips the copy when the existing file is newer, so delete those three DLLs when you switch.
- `libogc2` comes from the repo: `/opt/devkitpro/libogc2` in the container is a symlink to `/workspace/libogc2`.
- Bind mounts from an NTFS folder are slowish with Docker Desktop. Cloning into WSL (`\\wsl$\...`) builds much faster, and the `.exe` still runs from there.
- VS Code: "Reopen in Container" uses `.devcontainer/` and gives you the same toolchain for IntelliSense.
