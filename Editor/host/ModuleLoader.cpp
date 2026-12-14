#include "ModuleLoader.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>


bool LoadModule(const char* dllPath, const char* copyPath, LoadedModule& out, char* err, size_t errSize) {
	out = {};

	if (!CopyFileA(dllPath, copyPath, FALSE)) {
		std::snprintf(err, errSize, "Couldn't copy %s to %s (error %lu)", dllPath, copyPath, GetLastError());
		return false;
	}

	HMODULE h = LoadLibraryA(copyPath);
	if (!h) {
		std::snprintf(err, errSize, "LoadLibraryA(%s) failed (error %lu)", copyPath, GetLastError());
		return false;
	}

	FARPROC proc = GetProcAddress(h, ENGEN7_GET_MODULE_API);
	auto getApi = reinterpret_cast<GetModuleAPIFn>(reinterpret_cast<void*>(proc));
	const ModuleAPI* api = getApi ? getApi() : nullptr;

	if (!api) {
		FreeLibrary(h);
		std::snprintf(err, errSize, "%s has no export %s", dllPath, ENGEN7_GET_MODULE_API);
		return false;
	}
	if (api->apiVersion != ENGEN7_MODULE_API_VERSION) {
		FreeLibrary(h);
		std::snprintf(err, errSize, "%s API version %u, host expects %u", dllPath, unsigned(api->apiVersion), unsigned(ENGEN7_MODULE_API_VERSION));
		return false;
	}

	out.handle = h;
	out.api = api;
	return true;
}

void UnloadModule(LoadedModule& m) {
	if (m.handle) {
		FreeLibrary(static_cast<HMODULE>(m.handle));
	}
	m = {};
}