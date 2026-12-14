#include "raylib.h"
#include "imgui.h"
#include "rlImGui.h"
#include "ModuleLoader.h"

#include <cstdio>
#include <vector>


static const char* DLL_PATH = "engine.dll";
static const char* COPY_PATH = "engine_loaded.dll";

struct ModuleHost {
	LoadedModule mod;
	void* state = nullptr;
	std::vector<uint8_t> saved;
	char status[512] = "Not loaded";
	int reloadCount = 0;

	long dllTime = 0;
	float watchTimer = 0.0f;
	float settleTimer = 0.0f;
	int retries = 0;
	bool requested = false;
};

static bool Reload(ModuleHost& h, const HostServices& services) {
	if (h.state) {
		const uint8_t* data = nullptr;
		size_t size = 0;
		h.mod.api->saveState(h.state, &data, &size);
		h.saved.assign(data, data + size);

		h.mod.api->shutdown(h.state);
		h.state = nullptr;
	}
	UnloadModule(h.mod);

	char err[512];
	if (!LoadModule(DLL_PATH, COPY_PATH, h.mod, err, sizeof(err))) {
		std::snprintf(h.status, sizeof(h.status), "Load failed: %s", err);
		TraceLog(LOG_ERROR, "%s", h.status);
		return false;
	}

	h.state = h.mod.api->init(&services);
	if (!h.saved.empty()) {
		h.mod.api->loadState(h.state, h.saved.data(), h.saved.size());
		h.saved.clear();
	}

	++h.reloadCount;
	std::snprintf(h.status, sizeof(h.status), h.reloadCount == 1 ? "Loaded" : "Reloaded (#%d", h.reloadCount - 1);
	return true;
}

static void WatchModule(ModuleHost& h, float dt) {
	h.watchTimer += dt;
	if (h.watchTimer >= 0.25f) {
		h.watchTimer = 0.0f;
		long t = FileExists(DLL_PATH) ? GetFileModTime(DLL_PATH) : 0;
		if (t != 0 && t != h.dllTime) {
			h.dllTime = t;
			h.settleTimer = 0.5f;
			h.retries = 0;
		}
	}

	if (h.settleTimer > 0.0f) {
		h.settleTimer -= dt;
		if (h.settleTimer <= 0.0f) {
			h.requested = true;
		}
	}
}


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

	ModuleHost h;
	h.dllTime = FileExists(DLL_PATH) ? GetFileModTime(DLL_PATH) : 0;
	Reload(h, services);

	while (!WindowShouldClose()) {
		float dt = GetFrameTime();
		if (dt > 0.1f) dt = 0.1f;

		WatchModule(h, dt);
		if (IsKeyPressed(KEY_F5)) {
			h.requested = true;
		}
		if (h.requested) {
			h.requested = false;
			bool ok = Reload(h, services);

			if (!ok && ++h.retries < 5) {
				h.settleTimer = 0.5f;
			}
		}

		if (h.state) {
			h.mod.api->update(h.state, dt);
		}

		BeginDrawing();
		ClearBackground(DARKGRAY);
		rlImGuiBegin();
		if (h.state) {
			h.mod.api->drawUI(h.state);
		}
		else {
			ImGui::Begin("Module");
			ImGui::TextWrapped("%s", h.status);
			if (ImGui::Button("Reload (F5)")) h.requested = true;
			ImGui::End();
		}
		rlImGuiEnd();
		EndDrawing();
	}

	if (h.state) h.mod.api->shutdown(h.state);
	UnloadModule(h.mod);

	rlImGuiShutdown();
	CloseAudioDevice();
	CloseWindow();
}