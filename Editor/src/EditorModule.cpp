#include "ModuleAPI.h"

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

	check.unloadAllResources();
	check.unloadAllSprites();
	check.unloadAllAnims();

	return TextFormat("save:%d  load:%d  resave:%d  identical:%d", saved, loaded, resaved, same);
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

	BeginTextureMode(s->viewport);
	ClearBackground(BLACK);
	if (s->playing) s->scenes.render(dt);
	else DrawText("Stopped", 10, 10, 20, GRAY);
	EndTextureMode();
}

static void ModuleDrawUI(void* p)
{
	auto* s = static_cast<EditorState*>(p);

	ImGui::DockSpaceOverViewport();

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