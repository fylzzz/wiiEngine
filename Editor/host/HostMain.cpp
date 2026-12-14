#include "raylib.h"
#include "imgui.h"
#include "rlImGui.h"
#include "ModuleLoader.h"


int main() {
	SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
	InitWindow(1600, 900, "EnGen7 Editor");
	SetExitKey(KEY_NULL);
	InitAudioDevice();

	rlImGuiSetup(true);
	ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;

	HostServices services{};
	services.imguiContext = ImGui::GetCurrentContext();
	ImGui::GetAllocatorFunctions(&services.imguiAlloc, &services.imguiFree, &services.imguiAllocUser);

	LoadedModule mod;
	char err[512] = {};
	void* state = nullptr;

	if (LoadModule("engine.dll", "engine_loaded.dll", mod, err, sizeof(err))) {
		state = mod.api->init(&services);
	}
	else {
		TraceLog(LOG_ERROR, "%s", err);
	}

	while (!WindowShouldClose()) {
		float dt = GetFrameTime();
		if (dt > 0.1f) dt = 0.1f;

		if (state) mod.api->update(state, dt);


		BeginDrawing();
		ClearBackground(DARKGRAY);
		rlImGuiBegin();
		if (state) {
			mod.api->drawUI(state);
		}
		else {
			ImGui::Begin("Module");
			ImGui::TextUnformatted("engine.dll failed to load:");
			ImGui::TextWrapped("%s", err);
			ImGui::End();
		}
		rlImGuiEnd();
		EndDrawing();
	}

	if (state) mod.api->shutdown(state);
	UnloadModule(mod);

	rlImGuiShutdown();
	CloseAudioDevice();
	CloseWindow();
}