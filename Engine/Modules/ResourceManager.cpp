#include "ResourceManager.h"
#include "../../Editor/App.h"
#include "../../Editor/Log.h"
#include "../../Editor/Modules/Editor.h"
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

	m_resourceDB.clear();
	ScanMetaFiles();

	App::GetInstance().editor->ScansAssets();
	return SaveResourcesDBFile("Library/resource.db");
}

bool Engine::ResourceManager::PostUpdate() {
	//after every second check the Assets folder and update it in case the user decides to change through the file explorer instead of through the editor
	m_timeWait += App::GetInstance().GetDT();

	if (m_timeWait >= m_timeWaitReset) {
		App::GetInstance().editor->ScansAssets();
		m_timeWait = 0.0f;
	}
	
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

bool Engine::ResourceManager::SaveResourcesDBFile(const char* resourceDBFile) {
	json data;
	data["resources"] = json::array();

	for (const auto& pair : m_resourceDB) {
		const ResourceMetadata& metadata = pair.second;
		data["resources"].push_back({{"uuid", metadata.uuid}, {"assetPath", metadata.assetPath}, {"libraryPath", metadata.libraryPath}, {"resourceType", metadata.resourceType}});
	}

	std::ofstream file(resourceDBFile);

	if (!file.is_open()) {
		LOG("Failed to save resource.db");
		return false;
	}
	file << data.dump(4);
	return file.good();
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
	if (resource != nullptr) {
		m_loadedResources.emplace(uuid, resource);
	}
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

Resource* Engine::ResourceManager::CreateResource(const char* libraryFile, std::string uuid, ResourceType resourceType) {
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
		LOG("Unsupported resource, enum: " + std::to_string((int)resourceType));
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

void Engine::ResourceManager::RegisterResource(const ResourceMetadata& metadata) {
	m_resourceDB[metadata.uuid] = metadata;
}

void Engine::ResourceManager::LoadResourcesDBFile(const char* resourceDBFile) {
	std::ifstream file(resourceDBFile);

	if (!file.is_open()) {
		return;
	}

	json data;
	file >> data;
	m_resourceDB.clear();

	for (const auto& entry : data["resources"]) {
		ResourceMetadata metadata;
		metadata.uuid = entry["uuid"];
		metadata.assetPath = entry["assetPath"];
		metadata.libraryPath = entry["libraryPath"];
		metadata.resourceType = entry["resourceType"].get<ResourceType>();
		RegisterResource(metadata);
	}
	LOG("Resource database loaded");
}

const Engine::ResourceMetadata* Engine::ResourceManager::GetResourceMetadata(const std::string& assetPath) const {

	std::string normalizedPath = std::filesystem::path(assetPath).lexically_normal().generic_string();

	for (const auto& pair : m_resourceDB) {
		if (std::filesystem::path(pair.second.assetPath).lexically_normal().generic_string() == normalizedPath) {
			return &pair.second;
		}
	}

	return nullptr;
}

bool Engine::ResourceManager::RemoveDeletedResources() {
	bool Change = false;

	for (auto it = m_resourceDB.begin(); it != m_resourceDB.end();) {

		if (!it->second.assetPath.empty() && !std::filesystem::exists(it->second.assetPath)) {
			if (it->second.resourceType == ResourceType::MODEL) {
				std::filesystem::path modelPath = it->second.libraryPath;
				std::filesystem::remove_all(modelPath.parent_path());
			}
			else {
				std::filesystem::remove(it->second.libraryPath);
			}
			std::filesystem::remove(it->second.assetPath + ".meta");
			LOG("Resource deleted: " + it->second.assetPath);
			it = m_resourceDB.erase(it);
			Change = true;
		}
		else {
			++it;
		}
	}
	for (auto it = m_resourceDB.begin(); it != m_resourceDB.end();) {

		if (it->second.assetPath.empty() && !std::filesystem::exists(it->second.libraryPath)) {
			LOG("Subresource deleted: " + it->second.uuid);
			it = m_resourceDB.erase(it);
			Change = true;
		}
		else {
			++it;
		}
	}
	return Change;
}

void Engine::ResourceManager::ScanMetaFiles() {
	if (!std::filesystem::exists("Assets")) {
		LOG("ASSETS FOLDER NOT FOUND ALERT");
		return;
	}

	for (const auto& entry : std::filesystem::recursive_directory_iterator("Assets")) {

		if (!entry.is_regular_file()) {
			continue;
		}

		if (entry.path().extension() == ".meta") {
			//Make a function to resgister a resource from meta file
			RegisterResourceFromMetaFile(entry.path());
		}
	}

	LOG("ResourceManaher: scanned Assets folder for meta files");
}

void Engine::ResourceManager::RegisterResourceFromMetaFile(const std::filesystem::path& metaPath) {
	if (metaPath.extension() != ".meta") {
		return;
	}

	std::ifstream metaFile(metaPath);

	if (!metaFile.is_open()) {
		LOG_ERROR("Could not open meta file: " + metaPath.string());
		return;
	}

	json meta;
	metaFile >> meta;

	ResourceMetadata metadata;

	metadata.uuid = meta["uuid"].get<std::string>();
	metadata.resourceType = meta["type"].get<ResourceType>();
	metadata.libraryPath = meta["libraryPath"].get<std::string>();

	std::filesystem::path assetPath = metaPath;
	assetPath.replace_extension();

	metadata.assetPath = assetPath.generic_string();

	RegisterResource(metadata);

	if (meta.contains("subResources")) {

		for (const auto& entry : meta["subResources"].items()) {
			const auto& subResource = entry.value();
			ResourceMetadata subMetadata;

			subMetadata.uuid = subResource["uuid"].get<std::string>();
			subMetadata.resourceType = subResource["type"].get<ResourceType>();
			subMetadata.libraryPath = subResource["libraryPath"].get<std::string>();

			subMetadata.assetPath = "";

			RegisterResource(subMetadata);
		}
	}
}