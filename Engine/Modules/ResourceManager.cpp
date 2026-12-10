#include "ResourceManager.h"
#include "../../Editor/App.h"
#include "../../Editor/Log.h"
#include <iostream>
#include <fstream>
#include <Windows.h>

Engine::ResourceManager::ResourceManager() {
	m_name = "ResourceManager";
}

Engine::ResourceManager::~ResourceManager() {

}

bool Engine::ResourceManager::Awake() {
	wchar_t path[] = L"Library";
	if (CreateDirectoryW(path, NULL) || ERROR_ALREADY_EXISTS == GetLastError())
	{
		LOG("Created Library");
	}
	else
	{
		LOG("Failed to create a Library");
		return false;
	}
	//Mirror the Assets into that folder
	return true;
}

bool Engine::ResourceManager::PostUpdate() {
	//after every second check the Assets folder and update it in case the user decides to change through the file explorer instead of through the editor
	return true;
}

bool Engine::ResourceManager::CleanUp(){
	return true;
}

void Engine::ResourceManager::MirrorAssetsFolder() {

}