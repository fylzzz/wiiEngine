#include "EngineComponents.h"
#include "Components.h"
#include <algorithm>


void RegisterEngineComponents(World& w)
{
	auto& r = ComponentRegistry();
	std::sort(r.begin(), r.end(), [](auto& a, auto& b) { return a.hash < b.hash; });
	for (auto& c : r) c.fn(w);
}

void ApplyComponentMethods(World& w, Entity e, Signature sig)
{
	if (!sig.test(w.getComponentType<Renderable>())) return;

	const Renderable& rend = w.getComponent<Renderable>(e);
	bool isModel = rend.shape == RenderShape::Model || rend.shape == RenderShape::ModelWires;
	if (!isModel || rend.model.modelId == INVALID_RESOURCE) return;

	if (sig.test(w.getComponentType<BoxCollider>())) {
		BoxCollider& box = w.getComponent<BoxCollider>(e);
		box.bounds = w.getModelBoundingBox(rend.model.modelId);
		box.UpdateFromBounds();
	}
	if (sig.test(w.getComponentType<MeshCollider>())) {
		MeshCollider& mesh = w.getComponent<MeshCollider>(e);
		mesh.localVertices = mesh.GetModelVertices(w.getModel(rend.model.modelId));
	}
}