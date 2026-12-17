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

		void ImportMeshToCustomFile(const Mesh& mesh, const std::string& path);

		void ImportTextureToCustomFile(const std::string& fileName, const std::string& path);

		void ImportModelToJsonFile(GameObject& gameObject, std::string name = "gameObject");

		json SerializeGameObject(GameObject& gameObject, const std::filesystem::path& jsonPath, const std::filesystem::path& assetDirectory, const std::filesystem::path& objectDirectory);

		void ImportSceneToJsonFile(Engine::Scene& scene, std::string name);

		std::string GetOrCreateMetaFile(const std::filesystem::path& path, ResourceType type, const std::string& resourceUUID = "", const std::string& assetPath = "");
	private:
		int64_t GetCurrentTimestamp();

		int64_t GetTimestampFromMetaFile(const std::filesystem::path& path);
	};
}