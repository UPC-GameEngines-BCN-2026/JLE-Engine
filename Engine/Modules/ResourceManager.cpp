#include "ResourceManager.h"
#include "../../Editor/App.h"
#include "../../Editor/Log.h"
#include <iostream>
#include <fstream>
#include <Windows.h>
#include <unordered_map>
#include <string>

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

Resource* Engine::ResourceManager::LoadResourceFromDB(std::string uuid)
{

	auto it = m_resourceDB.find(uuid);
	if (it != m_resourceDB.end())
	{

		return CreateResource(it->second.libraryPath.c_str(), uuid, it->second.resourceType);

	}
	// Option 1: Throw assert/crash, we cannot continue if it does not find an asset.

	// Option 2: Throw assert/crash, load dummy asset to keep the engine/game running.

	return nullptr;
}

Resource* Engine::ResourceManager::RequestResource(std::string uuid)
{
	//Find if the resource is already loaded & increment reference
	std::unordered_map<std::string, Resource*>::iterator it =
		m_loadedResources.find(uuid);
	if (it != m_loadedResources.end())
	{
		it->second->IncrementReferenceCount();
		return it->second;
	}
	// If it isn't loaded, request loading it using ResourceDB file
	Resource* resource = LoadResourceFromDB(uuid);
	m_loadedResources.emplace(uuid, resource);
	return resource;
}

Resource* Engine::ResourceManager::CreateResource(const char* libraryFile, std::string uuid, ResourceType resourceType)
{

	Resource* resource = nullptr;
	switch (resourceType)
	{

	case ResourceType::MODEL:
	{

		// TODO: Decouple resource manager with serializers
		//Model* model = ModelSerializer::DeSerialize(libraryFile);
		//resource = static_cast<Resource*>(model);
		break;

	}
	// TODO: Do the same for rest of resources
	// case ResourceType::TEXTURE:
	// case ResourceType::MESH:

	}
	if (resource != nullptr)
	{

		resource->SetType(resourceType);
		resource->SetUUID(uuid);
		resource->IncrementReferenceCount();

	}
	return resource;

}