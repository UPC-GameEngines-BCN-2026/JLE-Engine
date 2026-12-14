#pragma once
#include "../Module.h"
#include <iostream>
#include <nlohmann/json.hpp>
#include <fstream>

#include "../settings.h"
#include "../Engine/Resources/Mesh.h"
#include "../Engine/Resources/Texture.h"
#include "GameObject.h"
#include "Modules/Scene.h"

using json = nlohmann::json;

class FileReader {
public:
	FileReader() {};
	~FileReader() {}

	static RenderSettings GetRenderSettings();
	static void SetRenderSettings(const RenderSettings& renderSettings);

	static EditorSettings GetEditorSettings();
	static void SetEditorSettings(const EditorSettings& editorSettings);

	static WindowSettings GetWindowSettings();
	static void SetWindowSettings(const WindowSettings& windowSettings);

	//Custom files>> We need to be able to call load/save methods on the Engine side
	static bool GetMeshFromCustomFile(const char* path, Mesh& mesh);
	static Texture* GetTextureFromCustomFile(const char* path);

	static std::unique_ptr<GameObject> GetGameObjectFromJsonFile(const std::filesystem::path& path);

	static std::unique_ptr<Engine::Scene> GetSceneFromJsonFile(const std::filesystem::path& path);
private:
	static json GetFile(const char* path);

	static std::unique_ptr<GameObject> DeserializeGameObject(const json& data, const std::filesystem::path& jsonDirectory);

	static std::unique_ptr<Engine::Scene> DeserializeScene(const json& data, const std::filesystem::path& jsonDirectory);
};