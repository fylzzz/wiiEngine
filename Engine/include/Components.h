#pragma once


#include <map>
#include <string>
#include <vector>

#include <raylib.h>
#include <raymath.h>
#include "ResourceManager.h"
#include "SpriteManager.h"
#include "AnimationManager.h"
#include "Serializer.h"
#include "TypeId.h"
#include "ComponentRegistry.h"

struct EngineTransform {
    ENGEN7_COMPONENT(EngineTransform)
    PROPERTY(Vector3, pos) {};
    PROPERTY(Vector3, sca) {};
    PROPERTY(Vector3, rot) {};
};
ENGEN7_REGISTER_COMPONENT(EngineTransform)

// --------------------
// Render Components
// --------------------

enum class RenderShape2D {Rectangle, Circle, Triangle, Ellipse};

struct PrimitiveRenderable2D {
    ENGEN7_COMPONENT(PrimitiveRenderable2D)
    RenderShape2D shape = RenderShape2D::Rectangle;
    Color color = WHITE;
    union {
        struct { int width, height; } rectangle;
        struct { float radius; } circle;
        struct { Vector2 v1, v2, v3; } triangle;
        struct { float radiusH, radiusV; } ellipse;
    };
};
ENGEN7_REGISTER_COMPONENT(PrimitiveRenderable2D)

struct Renderable2D {
    ENGEN7_COMPONENT(Renderable2D)
    SpriteId spriteId;
    Color color;
};
ENGEN7_REGISTER_COMPONENT(Renderable2D)

struct Animator2D {
    ENGEN7_COMPONENT(Animator2D)
    std::string currentAnim;
    std::map<std::string, AnimId> animClips;
    int currentFrame = 0;
    float frameTimer = 0.0f;
    bool finished = false;
    Color color = WHITE;
};
ENGEN7_REGISTER_COMPONENT(Animator2D)

enum class RenderShape {Cube, Sphere, Cylinder, Capsule, Plane, Model, ModelWires};

struct Renderable {
    ENGEN7_COMPONENT(Renderable)
    RenderShape shape = RenderShape::Cube;
    Color color = WHITE;
    union {
        struct { float width, height, length; } cube;
        struct { float radius; } sphere;
        struct { float topRadius, bottomRadius, height; int slices; } cylinder;
        struct { float height; float radius; int slices, rings; } capsule;
        struct { Vector2 size; } plane;
        struct { ResourceId modelId; float scale; } model;
    };

    Renderable() : shape(RenderShape::Cube), color(WHITE) {
        cube.width = cube.height = cube.length = 1.0f;
    }
};
ENGEN7_REGISTER_COMPONENT(Renderable)

struct SkyDome {
    ENGEN7_COMPONENT(SkyDome)
    Mesh domeMesh = GenMeshSphere(1.0f, 32, 32);
    Model skyDome = LoadModelFromMesh(domeMesh);
    SpriteId domeSprite;
    Color color = WHITE;
};

// ---------------------
// Physics Components
// ---------------------

enum RbType { Dynamic, Kinematic, Static };

struct RigidBody2D {
    ENGEN7_COMPONENT(RigidBody2D)
    PROPERTY(RbType, type) {};
    PROPERTY(float, mass) {};
    PROPERTY(Vector2, velocity) {};
};
ENGEN7_REGISTER_COMPONENT(RigidBody2D)

struct Collider2D {
    ENGEN7_COMPONENT(Collider2D)
    PROPERTY(Entity, entityId) {};
    PROPERTY(Rectangle, bounds) {};
    PROPERTY(Vector2, offset) {};
};
ENGEN7_REGISTER_COMPONENT(Collider2D)

struct BoxCollider {
    ENGEN7_COMPONENT(BoxCollider)
    PROPERTY(Entity, entityId) {};
    PROPERTY(BoundingBox, bounds) {};
    Vector3 halfExtents;
    Vector3 center;
    bool isColliding = false;

    void UpdateFromBounds() {
        halfExtents = {
            (bounds.max.x - bounds.min.x) * 0.5f,
            (bounds.max.y - bounds.min.y) * 0.5f,
            (bounds.max.z - bounds.min.z) * 0.5f
        };
        center = {
            (bounds.min.x + bounds.max.x) * 0.5f,
            (bounds.min.y + bounds.max.y) * 0.5f,
            (bounds.min.z + bounds.max.z) * 0.5f
        };
    }
};
ENGEN7_REGISTER_COMPONENT(BoxCollider)

struct MeshCollider {
    ENGEN7_COMPONENT(MeshCollider)
    PROPERTY(Entity, entityId) {};
    bool isColliding = false;
    std::vector<Vector3> localVertices;
    std::vector<Vector3> vertices;
    
    Vector3 FindFurthestPoint(Vector3 direction) const {
        Vector3 maxPoint;
        float maxDistance = -__FLT_MAX__;

        for (Vector3 vertex : vertices) {
            float distance = Vector3DotProduct(vertex, direction);
            if (distance > maxDistance) {
                maxDistance = distance;
                maxPoint = vertex;
            }
        }

        return maxPoint;
    }

    std::vector<Vector3> GetModelVertices(const Model& model) {
        std::vector<Vector3> mVertices;

        for (int m = 0; m < model.meshCount; m++) {
            const Mesh& mesh = model.meshes[m];
            if (mesh.vertices == nullptr) continue;

            mVertices.reserve(mVertices.size() + mesh.vertexCount);

            for (int v = 0; v < mesh.vertexCount; v++) {
                Vector3 pos = {
                    mesh.vertices[v * 3 + 0],
                    mesh.vertices[v * 3 + 1],
                    mesh.vertices[v * 3 + 2]
                };
                mVertices.push_back(pos);
            }
        }

        return mVertices;
    }

    void UpdateWorldVertices(const Vector3& pos) {
        vertices.resize(localVertices.size());
        for (size_t i = 0; i < localVertices.size(); i++) {
            vertices[i] = Vector3Add(localVertices[i], pos);
        }
    }

};
ENGEN7_REGISTER_COMPONENT(MeshCollider)


// ---------------------------------------------------------------
//  Serialization: authored data only. Defined in ComponentSerialization.cpp
// ---------------------------------------------------------------
void serialize(Writer& w, const EngineTransform& c);        void deserialize(Reader& r, EngineTransform& c);
void serialize(Writer& w, const PrimitiveRenderable2D& c);  void deserialize(Reader& r, PrimitiveRenderable2D& c);
void serialize(Writer& w, const Renderable2D& c);           void deserialize(Reader& r, Renderable2D& c);
void serialize(Writer& w, const Animator2D& c);             void deserialize(Reader& r, Animator2D& c);
void serialize(Writer& w, const Renderable& c);             void deserialize(Reader& r, Renderable& c);
void serialize(Writer& w, const RigidBody2D& c);            void deserialize(Reader& r, RigidBody2D& c);
void serialize(Writer& w, const Collider2D& c);             void deserialize(Reader& r, Collider2D& c);
void serialize(Writer& w, const BoxCollider& c);            void deserialize(Reader& r, BoxCollider& c);
void serialize(Writer& w, const MeshCollider& c);           void deserialize(Reader& r, MeshCollider& c);