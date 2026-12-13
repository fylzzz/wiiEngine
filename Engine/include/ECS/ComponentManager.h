#pragma once

#include "ComponentArray.h"
#include "Types.h"
#include "TypeId.h"

#include <array>
#include <memory>


class ComponentManager {
public:
    template<typename T>
    void registerComponent() {
        ComponentType id = mTypes.add<T>();
        mArrays[id] = std::make_shared<ComponentArray<T>>();
    }

    template<typename T>
    ComponentType getComponentType() const {
        ComponentType id = mTypes.idOf<T>();
        assert(id != INVALID_TYPE_ID && "Component not registered.");
        return id;
    }

    template<typename T>
    void addComponent(Entity e, T component) {
        getArray<T>()->insertComponent(e, component);
    }

    template<typename T>
    void removeComponent(Entity e) {
        getArray<T>()->removeComponent(e);
    }

    template<typename T>
    T& getComponent(Entity e) {
        return getArray<T>()->getComponent(e);
    }

    template<typename T>
    ComponentArray<T>* getRawArray() {
        return static_cast<ComponentArray<T>*>(mArrays[getComponentType<T>()].get());
    }

    const TypeRegistry<MAX_COMPONENTS>& types() const { return mTypes; }

    void entityDestroyed(Entity e);

private:
    // Fixed-size arrays indexed directly by ComponentType — no map needed.
    std::array<std::shared_ptr<IComponentArray>, MAX_COMPONENTS> mArrays{};
    TypeRegistry<MAX_COMPONENTS> mTypes;

    template<typename T>
    std::shared_ptr<ComponentArray<T>> getArray() const {
        return std::static_pointer_cast<ComponentArray<T>>(mArrays[getComponentType<T>()]);
    }

};