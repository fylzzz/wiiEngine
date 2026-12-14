#include "ModuleAPI.h"
#include "EditScene.h"

#include "raylib.h"
#include "imgui.h"
#include "rlImGui.h"

#include "SceneManager.h"
#include "Input.h"
#include "WeightTest.h"

#include <cstring>
#include <string>

static constexpr int GAME_W = 640, GAME_H = 480;

struct EditorState {
	RenderTexture2D viewport{};
	SceneManager scenes;
	InputState input;
	bool playing = false;
	bool viewportFocused = false;
	std::string roundTripStatus;
	EditScene edit;
	char saveAsName[64] = "untitled";
};

// ---------------------------------------------------------------
//  Round-trip test
// ---------------------------------------------------------------
static bool FilesEqual(const char* a, const char* b)
{
	int na = 0, nb = 0;
	unsigned char* da = LoadFileData(a, &na);
	unsigned char* db = LoadFileData(b, &nb);
	bool eq = da && db && na == nb && std::memcmp(da, db, na) == 0;
	UnloadFileData(da);
	UnloadFileData(db);
	return eq;
}

static std::string RunRoundTripTest(World& src)
{
	bool saved = src.save("sd:/test_a.scene");

	World check;
	check.init();
	bool loaded = saved && check.load("sd:/test_a.scene");
	bool resaved = loaded && check.save("sd:/test_b.scene");
	bool same = resaved && FilesEqual("assets/test_a.scene", "assets/test_b.scene");

	Writer wa;
	src.writeTo(wa);

	World memCheck;
	memCheck.init();
	Reader ra(wa.data());
	bool memLoaded = memCheck.readFrom(ra);

	Writer wb;
	if (memLoaded) memCheck.writeTo(wb);
	bool memSame = memLoaded && wa.data() == wb.data();

	memCheck.unloadAllResources();
	memCheck.unloadAllSprites();
	memCheck.unloadAllAnims();

	check.unloadAllResources();
	check.unloadAllSprites();
	check.unloadAllAnims();

	return TextFormat("save:%d  load:%d  resave:%d  identical:%d  mem:%d", saved, loaded, resaved, same, memSame);
}

// ---------------------------------------------------------------
//  Module callbacks
// ---------------------------------------------------------------
static void* ModuleInit(const HostServices* host)
{
	// Use the host's ImGui context and allocator: one context, shared by both sides.
	ImGui::SetAllocatorFunctions(host->imguiAlloc, host->imguiFree, host->imguiAllocUser);
	ImGui::SetCurrentContext(host->imguiContext);

	auto* s = new EditorState();
	s->viewport = LoadRenderTexture(GAME_W, GAME_H);
	s->edit.newScene();
	return s;
}

static void ModuleUpdate(void* p, float dt)
{
	auto* s = static_cast<EditorState*>(p);

	if (s->playing) {
		if (s->viewportFocused) PollInput(s->input);
		else s->input.held = s->input.pressed = s->input.released = 0;

		s->scenes.update(dt, s->input);
		ApplyInputOutput(s->input);
	}
	else {
		s->edit.pollHotReload(dt);
		if (s->viewportFocused && IsMouseButtonDown(MOUSE_BUTTON_RIGHT))
			UpdateCamera(&s->edit.camera, CAMERA_FREE);   // hold RMB: mouse look + WASD
	}

	BeginTextureMode(s->viewport);
	ClearBackground(BLACK);
	if (s->playing) s->scenes.render(dt);
	else s->edit.render();
	EndTextureMode();
}

static void ModuleDrawUI(void* p)
{
	auto* s = static_cast<EditorState*>(p);

	ImGui::DockSpaceOverViewport();

	// TOOLBAR
	ImGui::Begin("Toolbar");
	if (!s->playing) {
		if (ImGui::Button("Play")) {
			s->scenes.registerScene<WeightTest>(0);   // fresh instance every run
			s->scenes.switchTo(0);
			s->input = InputState{};
			s->playing = true;
		}
	}
	else {
		if (ImGui::Button("Stop")) {
			s->scenes.stop();
			s->playing = false;
		}
		else {
			ImGui::SameLine();
			if (ImGui::Button("Round-trip test"))
				s->roundTripStatus = RunRoundTripTest(s->scenes.current()->world);
		}
	}
	if (!s->roundTripStatus.empty())
		ImGui::TextUnformatted(s->roundTripStatus.c_str());
	ImGui::End();

	// SCENES
	ImGui::Begin("Scene");
	if (ImGui::Button("New")) s->edit.newScene();
	ImGui::SameLine();
	if (ImGui::Button("Save")) s->edit.save();

	ImGui::InputText("##saveas", s->saveAsName, sizeof(s->saveAsName));
	ImGui::SameLine();
	if (ImGui::Button("Save As"))
		s->edit.saveAs(std::string("sd:/") + s->saveAsName + ".scene");

	ImGui::Separator();
	ImGui::Text("Current: %s", s->edit.path().empty() ? "(unsaved)" : s->edit.path().c_str());
	ImGui::TextUnformatted(s->edit.status().c_str());

	ImGui::Separator();
	ImGui::TextUnformatted("Scenes in assets/");
	FilePathList files = LoadDirectoryFilesEx("assets", ".scene", false);
	for (unsigned i = 0; i < files.count; ++i) {
		std::string gamePath = std::string("sd:/") + GetFileName(files.paths[i]);
		if (ImGui::Selectable(gamePath.c_str(), gamePath == s->edit.path()))
			s->edit.open(gamePath);
	}
	UnloadDirectoryFiles(files);
	ImGui::End();

	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	ImGui::Begin("Viewport");
	s->viewportFocused = ImGui::IsWindowFocused();
	rlImGuiImageRenderTextureFit(&s->viewport, true);
	ImGui::End();
	ImGui::PopStyleVar();
}

static void ModuleShutdown(void* p)
{
	auto* s = static_cast<EditorState*>(p);
	if (s->playing) s->scenes.stop();
	s->edit.shutdown();
	UnloadRenderTexture(s->viewport);
	delete s;
}

// ---------------------------------------------------------------
//  The only export
// ---------------------------------------------------------------
static const ModuleAPI kModuleAPI = {
	ENGEN7_MODULE_API_VERSION,
	ModuleInit,
	ModuleUpdate,
	ModuleDrawUI,
	ModuleShutdown,
};

ENGEN7_MODULE_EXPORT const ModuleAPI* EnGen7_GetModuleAPI()
{
	return &kModuleAPI;
}