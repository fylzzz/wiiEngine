#pragma once

#include "../src/ModuleAPI.h"

struct LoadedModule {
	void* handle = nullptr;
	const ModuleAPI* api = nullptr;
};

bool LoadModule(const char* dllPath, const char* copyPath, LoadedModule& out, char* err, size_t errSize);
void UnloadModule(LoadedModule& m);