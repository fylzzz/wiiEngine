#include "EditScene.h"
#include "Components.h"
#include "Path.h"


void EditScene::release() {
	if (!mWorld) return;
	mWorld->unloadAllResources();
	mWorld->unloadAllSprites();
	mWorld->unloadAllAnims();
	mRender.reset();
	mWorld.reset();
}

void EditScene::reset() {
	release();

	mWorld = std::make_unique<World>();
	mWorld->init();

	mRender = mWorld->registerSystem<RenderSystem>();
	mRender->world = mWorld.get();
	mRender->camera = &camera;

	Signature sig;
	sig.set(mWorld->getComponentType<EngineTransform>());
	mWorld->setSystemSignature<RenderSystem>(sig);
}

void EditScene::newScene() {
	reset();
	mPath.clear();
	mModTime = 0;
	mStatus = "New Scene";

	camera.position = { 0.0f, 5.0f, 15.0f };
	camera.target = { 0.0f, 0.0f, 0.0f };
	camera.up = { 0.0f, 1.0f, 0.0f };
	camera.fovy = 60.0f;
	camera.projection = CAMERA_PERSPECTIVE;
}

bool EditScene::open(const std::string& path) {
	reset();
	if (!mWorld->load(path.c_str())) {
		reset();
		mStatus = "Failed to load: " + path;
		return false;
	}
	mPath = path;
	mModTime = currentModTime();
	mStatus = "Opened: " + path;
	return true;
}

bool EditScene::save() {
	if (mPath.empty()) {
		mStatus = "No path - use Save As";
		return false;
	}
	return saveAs(mPath);
}

bool EditScene::saveAs(const std::string& path) {
	if (!mWorld->save(path.c_str())) {
		mStatus = "Failed to save: " + path;
		return false;
	}
	mPath = path;
	mModTime = currentModTime();
	mStatus = "Saved: " + path;
	return true;
}

void EditScene::shutdown() {
	release();
}

long EditScene::currentModTime() const {
	std::string full = ResolvePath(mPath.c_str());
	return FileExists(full.c_str()) ? GetFileModTime(full.c_str()) : 0;
}

void EditScene::pollHotReload(float dt) {
	if (mPath.empty()) return;

	mPollTimer += dt;
	if (mPollTimer < 0.5f) return;
	mPollTimer = 0.0f;

	long t = currentModTime();
	if (t != 0 && t != mModTime) {
		std::string p = mPath;
		if (open(p)) {
			mStatus = "Reloaded: " + p + " (changed on disk)";
		}
	}
}

void EditScene::render() {
	mRender->SetDrawMode3D(&camera);
	DrawGrid(20, 1.0f);
	mRender->update(0.0f);
}