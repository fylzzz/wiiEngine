#pragma once

#include <cstddef>
#include <cstdint>


#if defined(_WIN32)
	#define ENGEN7_MODULE_EXPORT extern "C" __declspec(dllexport)
#else
	#define ENGEN7_MODULE_EXPORT extern "C"
#endif


constexpr uint32_t ENGEN7_MODULE_API_VERSION = 1;

struct ImGuiContext;

struct HostServices {
	ImGuiContext* imguiContext;
	void* (*imguiAlloc)(size_t size, void* user);
	void (*imguiFree)(void* ptr, void* user);
	void* imguiAllocUser;
};

struct ModuleAPI {
	uint32_t apiVersion;
	void* (*init)(const HostServices* host);
	void (*update)(void* state, float dt);
	void (*drawUI)(void* state);
	void (*shutdown)(void* state);
};

using GetModuleAPIFn = const ModuleAPI* (*)();
#define ENGEN7_GET_MODULE_API "EnGen7_GetModuleAPI"