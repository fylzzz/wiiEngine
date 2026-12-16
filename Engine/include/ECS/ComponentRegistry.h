#pragma once

#include <vector>
#include "TypeId.h"
#include "World.h"


struct ComponentRegistrar { TypeKey hash; void (*fn)(World&); };

inline std::vector<ComponentRegistrar>& ComponentRegistry() {
	static std::vector<ComponentRegistrar> r;
	return r;
}

inline bool AddComponentRegistrar(TypeKey hash, void (*fn)(World&)) {
	ComponentRegistry().push_back({ hash, fn });
	return true;
}

template<class T>
void RegisterComponentType(World& w) {
	w.registerComponent<T>();
	w.registerComponentSerializer<T>();
}

#define ENGEN7_REGISTER_COMPONENT(T) inline const bool _engen7_reg_##T = AddComponentRegistrar(T::TypeHash, &RegisterComponentType<T>);