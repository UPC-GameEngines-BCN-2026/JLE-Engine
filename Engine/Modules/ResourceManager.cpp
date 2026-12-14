#include "ResourceManager.h"
#include "../../Editor/App.h"
#include "../../Editor/Log.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <Windows.h>
#include <unordered_map>
#include <string>
#include "../FileReader.h"

Engine::ResourceManager::ResourceManager() {
	m_name = "ResourceManager";
}

Engine::ResourceManager::~ResourceManager() {

}

bool Engine::ResourceManager::Awake() {
	std::filesystem::create_directories("Library");
	return true;
}

bool Engine::ResourceManager::PostUpdate() {
	//after every second check the Assets folder and update it in case the user decides to change through the file explorer instead of through the editor
	return true;
}

bool Engine::ResourceManager::CleanUp(){
	for (auto& pair : m_loadedResources) {
		delete pair.second;
	}

	m_loadedResources.clear();
	m_resourceDB.clear();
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

void Engine::ResourceManager::ReleaseResource(std::string uuid) {
	std::unordered_map<std::string, Resource*>::iterator it = m_loadedResources.find(uuid);

	if (it != m_loadedResources.end()) {
		it->second->DecrementReferenceCount();
		if (it->second->GetReferenceCount() <= 0) {
			delete it->second;
			m_loadedResources.erase(it);
		}
	}
}

Resource* Engine::ResourceManager::CreateResource(const char* libraryFile, std::string uuid, ResourceType resourceType)
{

	Resource* resource = nullptr;
	switch (resourceType)
	{

	case ResourceType::MESH:
	{
		Mesh* mesh = new Mesh();
		if (FileReader::GetMeshFromCustomFile(libraryFile, *mesh)) {
			resource = static_cast<Mesh*>(mesh);
		}
		else {
			delete mesh;
		}
		break;

	}
	case ResourceType::TEXTURE: {
		resource = FileReader::GetTextureFromCustomFile(libraryFile);
		break;
	}
	default: {
		LOG("Unsupported resource, enum: " + resourceType);
		break;
	}

	}
	if (resource != nullptr)
	{

		resource->SetType(resourceType);
		resource->SetUUID(uuid);
		resource->IncrementReferenceCount();

	}
	return resource;

}