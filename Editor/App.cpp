#include <iostream>
#include <sstream>
#include <iomanip>

#include "App.h"
#include "Log.h"
//Editor modules include
#include "Modules/Editor.h"
#include "Modules/ModelLoader.h"
#include "Modules/TextureLoader.h"
#include "Modules/Importer.h"

//Modules includes
#include "../Engine/Modules/Windows.h"
#include "../Engine/Modules/Render.h"
#include "../Engine/Modules/Input.h"
#include "../Engine/Modules/Scene.h"
#include "../Engine/Modules/Camera.h"
#include "../Engine/Modules/ShaderManager.h"
#include "../Engine/Modules/ResourceManager.h"
#include "../Engine/Modules/TimeManager.h"

App::App() {
	std::cout << "adding modules-----------" << std::endl;

	//Editor Modules
	editor = std::make_shared<Editor::EditorModule>();
	modelLoader = std::make_shared<Editor::ModelLoader>();
	textureLoader = std::make_shared<Editor::TextureLoader>();
	importer = std::make_shared<Editor::Importer>();

	//Modules
	windows = std::make_shared<Engine::Windows>();
	input = std::make_shared<Engine::Input>();
	render = std::make_shared<Engine::Render>();
	scene = std::make_shared<Engine::Scene>();
	camera = std::make_shared<Engine::Camera>();
	shaderManager = std::make_shared<Engine::ShaderManager>();
	resourceManager = std::make_shared<Engine::ResourceManager>();
	timeManager = std::make_shared<Engine::TimeManager>();

	//add the modules in the list
	//App Modules
	AddModule(std::static_pointer_cast<Engine::Module>(windows));
	AddModule(std::static_pointer_cast<Engine::Module>(input));
	AddModule(std::static_pointer_cast<Engine::Module>(camera));

	//Scene
	
	AddModule(std::static_pointer_cast<Engine::Module>(shaderManager));
	AddModule(std::static_pointer_cast<Engine::Module>(scene));
		//Render always last
	AddModule(std::static_pointer_cast<Engine::Module>(render));

	AddModule(std::static_pointer_cast<Engine::Module>(editor));
	AddModule(std::static_pointer_cast<Engine::Module>(modelLoader));
	AddModule(std::static_pointer_cast<Engine::Module>(textureLoader));
	AddModule(std::static_pointer_cast<Engine::Module>(importer));
	AddModule(std::static_pointer_cast<Engine::Module>(resourceManager));
	AddModule(std::static_pointer_cast<Engine::Module>(timeManager));
}

App& App::GetInstance() {
	static App instance; // Guaranteed to be destroyed and instantiated on first use
	return instance;
}

void App::AddModule(std::shared_ptr<Engine::Module> module) {
	module->Init();
	moduleList.push_back(module);
}

bool App::Awake() {
	LOG("ENGINE AWAKE----------");
	bool result = true;
	for (const auto& module : moduleList) {
		//module->LoadParameters(configFile.child("config").child(module.get()->name.c_str())); from the json, this is an example code using xml it prob won't work with nlohmann
		result = module->Awake();
		if (!result) {
			break;
		}
	}
	return result;
}

bool App::Start() {
	LOG("ENGINE START----------HELLO WORLD");
	bool result = true;
	for (const auto& module : moduleList) {
		result = module->Start();
		if (!result) {
			break;
		}
	}
	return result;
}

bool App::Update() {
	bool result = true;
	PrepareUpdate();

	if (result) {
		result = PreUpdate();
	}
	if (result) {
		result = DoUpdate();
	}
	if (result) {
		result = PostUpdate();
	}

	FinishUpdate();
	return result;
}

bool App::CleanUp() {
	LOG("ENGINE CLEAN UP----------");
	bool result = true;
	result = scene->CleanUp();
	moduleList.reverse();
	for (const auto& module : moduleList) {
		if (module == scene) {
			continue;
		}
		result = module->CleanUp();
		if (!result) {
			break;
		}
	}
	log.~Log();
	return result;
}
void App::PrepareUpdate() {
	SDL_GetCurrentTime(&currentTime);
	//FPS Update
	fps = 1.0f / dt;
	if (ms_log.size() > 59) {
		ms_log.erase(ms_log.begin());
	}
	ms_log.emplace_back(dt * 1000);

	if (fps_log.size() > 59) {
		fps_log.erase(fps_log.begin());
	}
	fps_log.emplace_back(fps);
}

void App::FinishUpdate() {
	prevTime = currentTime;
	SDL_GetCurrentTime(&currentTime);

	float current_dt = (currentTime - prevTime) / 1000000000.0f;
	
	float max_dt;
	if (max_fps != 0) {
		max_dt = 1000 / max_fps;
	}
	else max_dt = 0;

	if (current_dt < max_dt && max_dt != 0.0f) {
		SDL_Delay(max_dt - current_dt);
	}
	SDL_GetCurrentTime(&currentTime);
	dt = (currentTime - prevTime) / 1000000000.0f;
	prevTime = currentTime;

	timeSinceStartup += dt;
	frameCount += 1;
}

bool App::PreUpdate() {
	bool result = true;
	for (const auto& module : moduleList) {
		result = module->PreUpdate();
		if (!result) {
			break;
		}
	}
	return result;
}

bool App::DoUpdate() {
	bool result = true;
	for (const auto& module : moduleList) {
		result = module->Update();
		if (!result) {
			break;
		}
	}
	return result;
}

bool App::PostUpdate() {
	bool result = true;
	for (const auto& module : moduleList) {
		result = module->PostUpdate();
		if (!result) {
			break;
		}
	}
	return result;
}