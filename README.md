# EnGen7

A small C++20 game engine for the **Nintendo Wii**, written on raylib, with a desktop build and an ImGui editor for Windows.

EnGen7 is a homebrew engine built around a custom Entity-Component-System. Each game is a set of `Scene` classes that compile against the shared `Engine/` sources. One codebase builds to a Wii `.dol` (devkitPPC + libogc2) and to a Windows executable (MinGW), so you can iterate on the desktop and then run the same scene on hardware.

<!-- Screenshot / GIF here: e.g. docs/editor.png and a capture running on Wii -->

---

## Features

**ECS core**
- Entities are `uint32_t` IDs (up to 5,000), with 32 component types tracked by a `std::bitset` signature
- Components are stored in packed `ComponentArray<T>` storage
- Systems subscribe to signatures and get their entity sets updated automatically as components are added or removed
- `World` is the single front-end for entities, components, systems, resources, sprites, animations, audio and serialization

**Scenes**
- `Scene` base class with `init / update / render / shutdown`
- `SceneManager` registers up to 16 scenes and switches between them, giving each one a fresh `World`

**Rendering** (raylib, OpenGL 1.1 path via opengx on Wii)
- 3D primitives (cube, sphere, cylinder, capsule, plane), OBJ models, wireframes and a textured sky dome
- 2D primitives, sprites and frame-based sprite animation (`Animator2D` + `AnimationSystem`)

**Physics & collision**
- **3D:** octree broadphase → AABB overlap → **GJK** narrowphase against convex mesh colliders
- **Raycasts:** `PhysicsRay` with slab-method ray-vs-AABB tests; `rayTest` returns the entity that was hit
- **2D:** quadtree broadphase, AABB colliders, simple rigid bodies (dynamic / kinematic / static)
- Debug drawing of colliders, coloured by collision state

**Input**
- Platform-agnostic `InputState` (held / pressed / released bitmasks)
- Wii Remote buttons and rumble through wiiuse
- **Wii Balance Board** support: per-sensor readings and total weight
- On desktop, keyboard/mouse map to Wii Remote buttons and **WASD simulates the Balance Board**, so board-driven scenes run without hardware

**Audio**
- 16-bit PCM WAV loading via dr_wav, played through ASND on Wii and raylib audio on desktop
- `MusicStream` for streamed, looping music tracks

**Scene serialization**
- Big-endian binary `.scene` format (magic `EG7S`, versioned) that reads the same on PowerPC and x86
- Per-component `serialize` / `deserialize` functions, registered with `world.registerComponentSerializer<T>()`
- Asset references (models, sprites, animations) are written as an index table, not raw pointers
- `sd:/` paths resolve to the SD card on Wii and to `assets/` on desktop

**EnGen7 Editor (Windows)**
- Dear ImGui + rlImGui docking UI around a 640×480 game viewport
- Play / Stop runs the scene inside the editor
- Built-in **save → load → re-save round-trip test** that checks scene serialization is byte-identical

---

## Repository layout

```
Engine/            Engine core
  include/ECS/       World, managers, ComponentArray, Scene, SceneManager, Serializer
  include/Systems/   RenderSystem, PhysicsSystem, AnimationSystem, MusicStream
  include/           Components.h, Input.h, Path.h
  src/               Implementations (+ Platform/Wii)
Editor/            EnGen7 Editor (Windows, ImGui)
GFSAcademyGame/    Balance Board space shooter (current main game target)
XPracDemo/         3D physics test scenes
Game/              Earlier 48-hour game-jam build (first-aid minigames)
ControllerTest/    Input/hardware test bed
thirdparty/        imgui, rlImGui, raylib (desktop)
libogc2/ portlibs/ Wii toolchain libraries (raylib + opengx for Wii)
raylib4gamecube/   raylib console port (submodule)
```
---

## Branches

**main**
- A stable version of the engine for making games. May not always contain the most up-to-date features. Game/ contains an example of how to setup and create a project

**editor**
- A version of the engine focused on Windows editor development. Typically contains the most up-to-date engine features, but may not always work as intended

**other branches**
- Focused on development of specific games using the engine. New engine features are typically developed here as required by the games, and will be merged into main and editor at the end of the project

---

## Building

### Wii

**Requirements:** [devkitPro](https://devkitpro.org/) with devkitPPC, plus `DEVKITPPC` set in your environment. The prebuilt libogc2, raylib and opengx libraries the build needs are included in `libogc2/` and `portlibs/`.

```bash
git clone --recursive https://github.com/fylzzz/wiiEngine.git
cd wiiEngine/GFSAcademyGame      # or XPracDemo / Game
make
```

The output goes to `output/<FolderName>.dol`. To run it:
- **Homebrew Channel:** copy the `.dol` to `apps/<name>/boot.dol` on the SD card, along with the game's assets in the SD root (they're loaded from `sd:/`)
- **Over the network:** `make run` (uses `wiiload`)
- **Dolphin:** open the `.dol` directly

### Windows editor

**Requirements:** [MSYS2](https://www.msys2.org/) with the UCRT64 toolchain (`mingw-w64-ucrt-x86_64-gcc`, `make`).

```powershell
cd Editor
./build.ps1          # runs `make` inside the MSYS2 UCRT64 shell
./EnGen7Editor.exe
```

Assets go in `Editor/assets/`. The desktop build defines `ENGEN7_DESKTOP`, and Wii-only code sits behind `#ifdef GEKKO`.

---

## Quick example

```cpp
class MyScene : public Scene {
public:
    std::shared_ptr<RenderSystem> render;
    Camera3D camera{};

    void init() override {
        world.registerComponent<EngineTransform>();
        world.registerComponentSerializer<EngineTransform>();
        world.registerComponent<Renderable>();
        world.registerComponentSerializer<Renderable>();

        render = world.registerSystem<RenderSystem>();
        render->world  = &world;
        render->camera = &camera;

        Signature sig;
        sig.set(world.getComponentType<EngineTransform>());
        world.setSystemSignature<RenderSystem>(sig);

        Entity cube = world.createEntity();
        world.addComponent(cube, EngineTransform{ {0, 0, 0}, {0, 0, 0}, {1, 1, 1} });
        world.addComponent(cube, Renderable{});
    }

    void update(float dt, InputState& input) override {
        if (input.wasPressed(BTN_A)) input.rumble = true;
    }

    void render(float dt) override { /* draw via RenderSystem */ }
    void shutdown() override { world.unloadAllResources(); }
};

// main
SceneManager scenes;
scenes.registerScene<MyScene>(0);
scenes.switchTo(0);
```

Saving and loading a scene:

```cpp
world.save("sd:/level1.scene");
world.load("sd:/level1.scene");
```

---

## Roadmap

- [ ] 3D rigid-body dynamics: collision response (EPA contact generation, impulses) on top of the GJK detection
- [ ] Load scenes from file in the editor, with hot reloading
- [ ] Entity hierarchy and component inspector in the editor
- [ ] Move remaining Wii-specific scene code behind the platform layer

---

## Contributing

This engine is my personal project, aimed at improving my own skills and understanding. Others are free to use, fork, extend and create pull requests for the tools provided.
However, pull requests will only be accepted on a case-by-case basis. Additionally, if you are creating a pull request, please conform to the existing conventions of the engine and only propose changes that are mainly additional features, rather than modifications to the engine

---

## Credits

- [raylib](https://github.com/raysan5/raylib) and [raylib4consoles](https://github.com/raylib4consoles/raylib4gamecube)
- [devkitPro](https://devkitpro.org/): devkitPPC, libogc2, [opengx](https://github.com/devkitpro/opengx)
- [Dear ImGui](https://github.com/ocornut/imgui) and [rlImGui](https://github.com/raylib-extras/rlImGui)
- [dr_wav](https://github.com/mackron/dr_libs)

Developed by Will Bartlett at Griffith Film School.

## License

MIT. See [LICENSE](LICENSE).
