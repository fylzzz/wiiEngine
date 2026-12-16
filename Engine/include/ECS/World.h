#pragma once

#include "EntityManager.h"
#include "ComponentManager.h"
#include "SystemManager.h"
#include "ResourceManager.h"
#include "SpriteManager.h"
#include "AnimationManager.h"
#include "AudioManager.h"
#include "Serializer.h"
#include "Types.h"
#include "Reflection.h"

#include <memory>


struct ComponentSerializer {
	void  (*serialize)  (Writer& w, void* arrayPtr, Entity e) = nullptr;
	void  (*deserialize)(Reader& r, void* arrayPtr, Entity e) = nullptr;
	bool  (*has)        (void* arrayPtr, Entity e) = nullptr;
	void* arrayPtr = nullptr;
	void (*reflect)(void* arrayPtr, Entity e, FieldVisitor& v) = nullptr;
};

class World {
	public:
		void init();

		// Entity API calls
		Entity createEntity();
		void destroyEntity(Entity e);
		void destroyAllEntities();
		template<typename T> void forEachEntity(T&& fn);

		// Component API calls
		template<typename T> void registerComponent();
		template<typename T> void addComponent(Entity e, T component);
		template<typename T> void removeComponent(Entity e);
		template<typename T> T& getComponent(Entity e);
		template<typename T> ComponentType getComponentType() const;
		template<typename T> bool hasComponent(Entity e);
		template<typename T> void forEachComponent(Entity e, T&& fn);
		bool reflectComponent(ComponentType id, Entity e, FieldVisitor& v);

		// System API calls
		template<typename T> std::shared_ptr<T> registerSystem();
		template<typename T> void setSystemSignature(Signature sig);

		// Resouce API calls
		ResourceId loadModel(const char* path);
		Model& getModel(ResourceId id);
		BoundingBox& getModelBoundingBox(ResourceId id);
		void unloadAllResources();

		// Sprite API calls
		SpriteId loadSprite(const char* path);
		Image& getSprite(SpriteId id);
		Texture2D& getSpriteTexture(SpriteId id);
		void unloadAllSprites();

		// Animation API calls
		AnimId loadAnim(std::string name, const char* path, int frameCount, int fps);
		AnimationClip& getAnim(AnimId id);
		void unloadAllAnims();

		// Audio API calls
		AudioId loadAudio(std::string name, const char* path);
		int playAudio(AudioId id, int volL, int volR);

		// Serializer API calls
		template<typename T> void registerComponentSerializer();
		bool save(const char* path);
		bool load(const char* path);

		void writeTo(Writer& w);
		bool readFrom(Reader& r);

	private:
		std::unique_ptr<EntityManager> mEntityManager;
		std::unique_ptr<ComponentManager> mComponentManager;
		std::unique_ptr<SystemManager> mSystemManager;
		std::unique_ptr<ResourceManager> mResourceManager;
		std::unique_ptr<SpriteManager> mSpriteManager;
		std::unique_ptr<AnimationManager> mAnimationManager;
		std::unique_ptr<AudioManager> mAudioManager;

		std::array<ComponentSerializer, MAX_COMPONENTS> mSerializers{};
};


template<typename T>
void World::forEachEntity(T&& fn) {
	for (Entity e = 0; e < MAX_ENTITIES; ++e)
		if (mEntityManager->getSignature(e).any())
			fn(e);
}

template<typename T>
void World::registerComponent() {
	mComponentManager->registerComponent<T>();
}

template<typename T>
void World::addComponent(Entity e, T component) {
	mComponentManager->addComponent<T>(e, component);

	Signature sig = mEntityManager->getSignature(e);
	sig.set(mComponentManager->getComponentType<T>());
	mEntityManager->setSignature(e, sig);
	mSystemManager->entitySignatureChanged(e, sig);
}

template<typename T>
void World::removeComponent(Entity e) {
	mComponentManager->removeComponent<T>(e);

	Signature sig = mEntityManager->getSignature(e);
	sig.reset(mComponentManager->getComponentType<T>());
	mEntityManager->setSignature(e, sig);
	mSystemManager->entitySignatureChanged(e, sig);
}

template<typename T>
T& World::getComponent(Entity e) {
	return mComponentManager->getComponent<T>(e);
}

template<typename T>
ComponentType World::getComponentType() const {
	return mComponentManager->getComponentType<T>();
}

template<typename T>
bool World::hasComponent(Entity e) {
	ComponentType id = mComponentManager->getComponentType<T>();
	if (mSerializers[id].has == nullptr) return false;
	return mSerializers[id].has(mSerializers[id].arrayPtr, e);
}

template<typename T>
void World::forEachComponent(Entity e,  T&& fn) {
	Signature sig = mEntityManager->getSignature(e);
	const auto& types = mComponentManager->types();
	for (ComponentType id = 0; id < types.count(); ++id) {
		if (sig.test(id)) {
			fn(id, types.name(id));
		}
	}
}

template<typename T>
std::shared_ptr<T> World::registerSystem() {
	return mSystemManager->registerSystem<T>();
}

template<typename T>
void World::setSystemSignature(Signature sig) {
	mSystemManager->setSignature<T>(sig);
}

template<typename T>
void World::registerComponentSerializer() {
	ComponentType id = mComponentManager->getComponentType<T>();

	mSerializers[id].arrayPtr = mComponentManager->getRawArray<T>();

	mSerializers[id].has = [](void* ptr, Entity e) -> bool {
		return static_cast<ComponentArray<T>*>(ptr)->hasComponent(e);
		};

	mSerializers[id].serialize = [](Writer& w, void* ptr, Entity e) {
		const T& comp = static_cast<ComponentArray<T>*>(ptr)->getComponent(e);
		serialize(w, comp);
		};

	mSerializers[id].deserialize = [](Reader& r, void* ptr, Entity e) {
		T comp{};
		deserialize(r, comp);
		if constexpr (requires { comp.entityId; })
			comp.entityId = e;              // owner isn't stored in the file
		static_cast<ComponentArray<T>*>(ptr)->insertComponent(e, comp);
		};

	if constexpr (Reflectable<T>) {
		mSerializers[id].reflect = [](void* ptr, Entity e, FieldVisitor& v) {
			T& comp = static_cast<ComponentArray<T>*>(ptr)->getComponent(e);
			FieldVisitorAdapter a{ v };
			::reflect(a, comp);
		};
	}
}