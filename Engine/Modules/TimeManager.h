#pragma once

#include "../Module.h"

namespace Engine {
	class TimeManager : public Engine::Module {
	public:
		TimeManager() {}
		~TimeManager() {}

		bool Update();
		void Pause();
		void Continue();
		void Reset();

		void PlayOneFrame();

		float GetGameTimeScale() { return timeScale; }
		void SetGameTimeScale(float timeScale) { this->timeScale = timeScale; }

		float GetGameDeltaTime() { return gameDeltaTime; }
		float GetGameTime() { return gameTimeSinceStartup; }

	private:
		float timeScale = 1.0f;
		float gameDeltaTime = 0.0f;
		float gameTimeSinceStartup = 0.0f;
		bool update = 0;
	};
}