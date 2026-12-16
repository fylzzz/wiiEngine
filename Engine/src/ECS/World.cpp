#include "World.h"
#include "Path.h"
#include "System.h"
#include "EngineComponents.h"


void World::init() {
	mEntityManager = std::make_unique<EntityManager>();
	mComponentManager = std::make_unique<ComponentManager>();
	mSystemManager = std::make_unique<SystemManager>();
	mResourceManager = std::make_unique<ResourceManager>();
    mSpriteManager = std::make_unique<SpriteManager>();
    mAnimationManager = std::make_unique<AnimationManager>();
    mAudioManager = std::make_unique<AudioManager>();

    RegisterEngineComponents(*this);
}

Entity World::createEntity() {
	return mEntityManager->create();
}

void World::destroyEntity(Entity e) {
	mEntityManager->destroy(e);
	mComponentManager->entityDestroyed(e);
	mSystemManager->entityDestroyed(e);
}

void World::destroyAllEntities() {
    for (Entity e = 0; e < MAX_ENTITIES; ++e) {
        if (mEntityManager->getSignature(e).any()) {
            destroyEntity(e);
        }
    }
}

bool World::reflectComponent(ComponentType id, Entity e, FieldVisitor& v) {
    if (!mSerializers[id].reflect) return false;
    mSerializers[id].reflect(mSerializers[id].arrayPtr, e, v);
    return true;
}

ResourceId World::loadModel(const char* path) {
	return mResourceManager->loadModel(path);
}

Model& World::getModel(ResourceId id) {
	return mResourceManager->getModel(id);
}

BoundingBox& World::getModelBoundingBox(ResourceId id) {
    return mResourceManager->getModelBoundingBox(id);
}

void World::unloadAllResources() {
	return mResourceManager->unloadAll();
}

SpriteId World::loadSprite(const char* path) {
    return mSpriteManager->loadSprite(path);
}

Image& World::getSprite(SpriteId id) {
    return mSpriteManager->getSprite(id);
}

Texture2D& World::getSpriteTexture(SpriteId id) {
    return mSpriteManager->getTexture(id);
}

void World::unloadAllSprites() {
    return mSpriteManager->unloadAll();
}

AnimId World::loadAnim(std::string name, const char* path, int frameCount, int fps) {
    return mAnimationManager->loadAnim(name, path, frameCount, fps);
}

AnimationClip& World::getAnim(AnimId id) {
    return mAnimationManager->getAnim(id);
}

void World::unloadAllAnims() {
    return mAnimationManager->unloadAll();
}

AudioId World::loadAudio(std::string name, const char* path) {
    return mAudioManager->loadAudio(name, path);
}

int World::playAudio(AudioId id, int volL, int volR) {
    return mAudioManager->playAudio(id, volL, volR);
}

void World::writeTo(Writer& w) {
    w.u32(SCENE_MAGIC);
    w.u16(SCENE_VER);


    // fill asset table
    w.u16(mResourceManager->count());
    for (uint16_t i = 0; i < mResourceManager->count(); ++i) {
        w.str(mResourceManager->path(i));
    }

    w.u16(mSpriteManager->count());
    for (uint16_t i = 0; i < mSpriteManager->count(); ++i) {
        w.str(mSpriteManager->path(i));
    }

    w.u16(mAnimationManager->count());
    for (uint16_t i = 0; i < mAnimationManager->count(); ++i) {
        const AnimationClip& a = mAnimationManager->getAnim(i);
        w.str(a.name);
        w.str(mAnimationManager->path(i));
        w.u16(uint16_t(a.frameCount));
        w.u16(uint16_t(a.fps));
    }


    // fill component table
    const auto& types = mComponentManager->types();
    std::array<uint8_t, MAX_COMPONENTS> tableIndex;
    tableIndex.fill(INVALID_TYPE_ID);
    uint8_t tableCount = 0;
    for (ComponentType t = 0; t < types.count(); ++t) {
        if (mSerializers[t].serialize) {
            tableIndex[t] = tableCount++;
        }
    }
    w.u8(tableCount);

    for (ComponentType t = 0; t < types.count(); ++t) {
        if (tableIndex[t] != INVALID_TYPE_ID) {
            w.str(types.name(t));
        }
    }


    // fill world entity list
    uint32_t count = 0;
    for (Entity e = 0; e < MAX_ENTITIES; ++e) {
        if (mEntityManager->getSignature(e).any()) {
            ++count;
        }
    }
    w.u32(count);

    for (Entity e = 0; e < MAX_ENTITIES; ++e) {
        Signature sig = mEntityManager->getSignature(e);
        if (sig.none()) continue;

        uint8_t n = 0;
        for (ComponentType t = 0; t < types.count(); ++t) {
            if (sig.test(t) && tableIndex[t] != INVALID_TYPE_ID) {
                ++n;
            }
        }
        w.u32(e);
        w.u8(n);

        for (ComponentType t = 0; t < types.count(); ++t) {
            if (!sig.test(t) || tableIndex[t] == INVALID_TYPE_ID) continue;

            w.u8(tableIndex[t]);
            size_t sizeAt = w.reserveU32();
            size_t start = w.position();
            mSerializers[t].serialize(w, mSerializers[t].arrayPtr, e);
            w.patchU32(sizeAt, uint32_t(w.position() - start));
        }
    }
}

bool World::readFrom(Reader& r) {

    if (r.u32() != SCENE_MAGIC) return false;
    if (r.u16() != SCENE_VER) return false;


    // load asset table
    AssetMap map;

    uint16_t n = r.u16();
    for (uint16_t i = 0; i < n && r.ok(); ++i) {
        std::string p = r.str();
        map.models.push_back(loadModel(p.c_str()));
    }

    n = r.u16();
    for (uint16_t i = 0; i < n && r.ok(); ++i) {
        std::string p = r.str();
        map.sprites.push_back(loadSprite(p.c_str()));
    }

    n = r.u16();
    for (uint16_t i = 0; i < n && r.ok(); ++i) {
        std::string name = r.str();
        std::string p = r.str();
        int frames = r.u16();
        int fps = r.u16();
        map.anims.push_back(loadAnim(name.c_str(), p.c_str(), frames, fps));
    }

    if (!r.ok()) return false;
    r.map = &map;


    // load component table
    const auto& types = mComponentManager->types();
    uint8_t tableCount = r.u8();
    std::array<ComponentType, 256> fileToLocal;
    fileToLocal.fill(INVALID_TYPE_ID);

    for (uint8_t i = 0; i < tableCount && r.ok(); ++i) {
        std::string name = r.str(64);
        ComponentType t = types.find(HashTypeName(name.c_str()));
        if (t != INVALID_TYPE_ID && !mSerializers[i].deserialize) {
            t = INVALID_TYPE_ID;
        }
        if (t == INVALID_TYPE_ID) {
            TraceLog(LOG_WARNING, "Scene: unknown component '%s': skipping its data", name.c_str());
        }
        fileToLocal[i] = t;
    }
    if (!r.ok()) return false;


    // load world entites
    uint32_t count = r.u32();
    if (!r.ok() || count > MAX_ENTITIES) return false;

    for (uint32_t i = 0; i < count; ++i) {
        Entity e = r.u32();
        uint8_t compCount = r.u8();
        if (!r.ok() || e >= MAX_ENTITIES) return false;

        Signature sig;
        for (uint8_t c = 0; c < compCount; ++c) {
            uint8_t idx = r.u8();
            uint32_t size = r.u32();
            if (!r.ok() || idx >= tableCount) return false;

            size_t start = r.position();
            ComponentType t = fileToLocal[idx];

            if (t != INVALID_TYPE_ID) {
                mSerializers[t].deserialize(r, mSerializers[t].arrayPtr, e);
                if (r.position() != start + size) {
                    TraceLog(LOG_WARNING, "Scene: entity %u read %u bytes, files has %u", types.name(t).c_str(), unsigned(e), unsigned(r.position() - start), unsigned(size));
                }
                sig.set(t);
            }
            r.seek(start + size);
            if (!r.ok()) return false;
        }

        mEntityManager->restoreEntity(e, sig);
        mSystemManager->entitySignatureChanged(e, sig);
        ApplyComponentMethods(*this, e, sig);
     }

    mEntityManager->rebuildAvailableQueue();
    return r.ok();
}

bool World::save(const char* path) {
    Writer w;
    writeTo(w);
    return w.saveToFile(ResolvePath(path).c_str());
}

bool World::load(const char* path) {
    Reader r;
    if (!r.loadFile(ResolvePath(path).c_str())) return false;
    return readFrom(r);
}