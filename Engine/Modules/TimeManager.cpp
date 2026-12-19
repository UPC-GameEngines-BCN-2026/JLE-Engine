#include "../../Editor/App.h"
#include "TimeManager.h"


bool Engine::TimeManager::Update() {
	if (!update) return true;
	float dt = App::GetInstance().GetDT();
	gameDeltaTime = dt * timeScale;
	gameTimeSinceStartup += gameDeltaTime;
	return true;
}

void Engine::TimeManager::Reset() {
	Pause();
	gameDeltaTime = 0.0f;
	gameTimeSinceStartup = 0.0f;
}

void Engine::TimeManager::PlayOneFrame()
{
	update = true;
	Update();
	update = false;
}

void Engine::TimeManager::Pause() {
	update = false;
}

void Engine::TimeManager::Continue() {
	update = true;
}