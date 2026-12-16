#pragma once

#include "World.h"
#include "RenderSystem.h"

#include <memory>
#include <string>


class EditScene {
	public:
		void newScene();
		bool open(const std::string& path);
		bool save();
		bool saveAs(const std::string& path);
		void shutdown();

		void pollHotReload(float dt);
		void render();

		World* world() { return mWorld.get(); };
		const std::string& path() const { return mPath; };
		const std::string& status() const { return mStatus; };

		Camera3D camera{};
		Entity currentSelection = MAX_ENTITIES;
		Color selectionOriginalColor{};

		void writeState(Writer& w);
		bool readState(Reader& r);

	private:
		void reset();
		void release();
		long currentModTime() const;

		std::unique_ptr<World> mWorld;
		std::shared_ptr<RenderSystem> mRender;
		std::string mPath;
		std::string mStatus;
		long mModTime = 0;
		float mPollTimer = 0.0f;
};