#pragma once
#include <iostream>
#include <fstream>
#include <nlohmann/json.hpp>
#include <filesystem>
#include "../../Engine/Module.h"
#include "../../Engine/GameObject.h"
#include "../../Engine/Modules/Scene.h"
#include "../../Engine/Resource.h"
#include <string>

using json = nlohmann::json;

class Mesh;
namespace Editor {
	class Importer : public Engine::Module {
	public:
		Importer();

		~Importer();

		bool ImportMeshToCustomFile(const Mesh& mesh, const std::string& path);

		bool ImportTextureToCustomFile(const std::string& fileName, const std::string& path);

		bool ImportModelToJsonFile(GameObject& gameObject, std::string name = "gameObject", const std::string& assetPath = "");

		json SerializeGameObject(GameObject& gameObject, const std::filesystem::path& jsonPath, const std::filesystem::path& assetDirectory, const std::filesystem::path& objectDirectory, json* meta = nullptr);

		void ImportSceneToJsonFile(Engine::Scene& scene, std::string name);

		std::string GetOrCreateMetaFile(const std::filesystem::path& path, ResourceType type, const std::string& resourceUUID, const std::string& assetPath);

		std::string GetOrCreateSubResource(json& meta, const std::string& resourceKey, ResourceType resourceType);

		bool SaveMetaFile(const std::filesystem::path& metaPath, const json& meta);
	private:
		int64_t GetCurrentTimestamp();

		int64_t GetTimestampFromMetaFile(const std::filesystem::path& path);
	};
}