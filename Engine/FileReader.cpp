#include "FileReader.h"
#include "../Editor/Log.h"
#include "Resources/Mesh.h"
#include <iostream>
#include <fstream>
#include "Components/TransformComponent.h"
#include "Components/MeshComponent.h"
#include "Components/MaterialComponent.h"
#include "../Editor/App.h"
#include "Modules/ResourceManager.h"

json FileReader::GetFile(const char* path) {
	std::ifstream file(path);
	json to_json;
	file >> to_json;
	if (to_json.empty()) {
		//log: the json file is not correct
		return json();
	}

	return to_json;
}

RenderSettings FileReader::GetRenderSettings()
{
	json file = GetFile("Editor/configFile/render_settings.json");

	int x = file["currentResolution"]["x"];
	int y = file["currentResolution"]["y"];

	return RenderSettings(x, y);
}

void FileReader::SetRenderSettings(const RenderSettings& renderSettings)
{
	const char* path = "Editor/configFile/render_settings.json";
	json renderSettingsFile = GetFile(path);

	renderSettingsFile["currentResolution"]["x"] = renderSettings.windowsSizeX;
	renderSettingsFile["currentResolution"]["y"] = renderSettings.windowsSizeY;

	std::ofstream out(path);
	out << std::setw(4) << renderSettingsFile << std::endl;
}

EditorSettings FileReader::GetEditorSettings()
{
	json file = GetFile("Editor/configFile/editor_settings.json");

	bool showAbout = file["showAbout"];
	bool showConfig = file["showConfig"];
	bool showScene = file["showScene"];
	bool showInspector = file["showInspector"];
	bool showConsole = file["showConsole"];
	bool showHierarchy = file["showHierarchy"];
	bool showAssets = file["showAssets"];

	return EditorSettings(showAbout, showConfig, showScene, showInspector, showConsole, showHierarchy, showAssets);
}

void FileReader::SetEditorSettings(const EditorSettings& editorSettings)
{
	const char* path = "Editor/configFile/editor_settings.json";
	json editorSettingsFile = GetFile(path);

	editorSettingsFile["showAbout"] = editorSettings.showAbout;
	editorSettingsFile["showConfig"] = editorSettings.showConfig;
	editorSettingsFile["showScene"] = editorSettings.showScene;
	editorSettingsFile["showInspector"] = editorSettings.showInspector;
	editorSettingsFile["showConsole"] = editorSettings.showConsole;
	editorSettingsFile["showHierarchy"] = editorSettings.showHierarchy;

	std::ofstream out(path);
	out << std::setw(4) << editorSettingsFile << std::endl;
}

WindowSettings FileReader::GetWindowSettings() {
	json file = GetFile("Editor/configFile/window_settings.json");

	bool fullScreen = file["fullScreen"];
	bool resizable = file["resizable"];
	bool borderless = file["borderless"];

	return WindowSettings(fullScreen, resizable, borderless);
}

void FileReader::SetWindowSettings(const WindowSettings& windowSettings)
{
	const char* path = "Editor/configFile/window_settings.json";
	json windowSettingsFile = GetFile(path);

	windowSettingsFile["fullScreen"] = windowSettings.fullScreen;
	windowSettingsFile["resizable"] = windowSettings.resizable;
	windowSettingsFile["borderless"] = windowSettings.borderless;

	std::ofstream out(path);
	out << std::setw(4) << windowSettingsFile << std::endl;
}
bool FileReader::GetMeshFromCustomFile(const char* path, Mesh& mesh) {
	unsigned int vertexCount, texCount, indexCount, triangleNormalsCount, vertexNormalsCount, vertexLayout;
	std::ifstream meshFile(path, std::ios::binary);
	if (!meshFile.is_open())
	{
		LOG("Could not open mesh file: " + std::string(path));
		return false;
	}

	meshFile.read((char*)(&vertexCount), sizeof(vertexCount));
	meshFile.read((char*)(&texCount), sizeof(texCount));
	meshFile.read((char*)(&indexCount), sizeof(indexCount));
	meshFile.read((char*)(&triangleNormalsCount), sizeof(triangleNormalsCount));
	meshFile.read((char*)(&vertexNormalsCount), sizeof(vertexNormalsCount));
	meshFile.read((char*)(&vertexLayout), sizeof(vertexLayout));

	mesh.m_Positions.resize(vertexCount);
	mesh.m_TextCoords.resize(texCount);
	mesh.m_Indices.resize(indexCount);
	mesh.m_triangleNormals.resize(triangleNormalsCount);
	mesh.m_vertexNormals.resize(vertexNormalsCount);
	mesh.m_vertexLayout.SetLayout((VertexLayoutType)vertexLayout);

	meshFile.read((char*)(&mesh.m_BoundingBox.min.x), sizeof(float));
	meshFile.read((char*)(&mesh.m_BoundingBox.min.y), sizeof(float));
	meshFile.read((char*)(&mesh.m_BoundingBox.min.z), sizeof(float));
	meshFile.read((char*)(&mesh.m_BoundingBox.max.x), sizeof(float));
	meshFile.read((char*)(&mesh.m_BoundingBox.max.y), sizeof(float));
	meshFile.read((char*)(&mesh.m_BoundingBox.max.z), sizeof(float));
	for (int a = 0; a < mesh.m_Positions.size(); a++) {
		meshFile.read((char*)(&mesh.m_Positions[a].x), sizeof(mesh.m_Positions[a].x));
		meshFile.read((char*)(&mesh.m_Positions[a].y), sizeof(mesh.m_Positions[a].y));
		meshFile.read((char*)(&mesh.m_Positions[a].z), sizeof(mesh.m_Positions[a].z));
	}
	for (int a = 0; a < mesh.m_TextCoords.size(); a++) {
		meshFile.read((char*)(&mesh.m_TextCoords[a].x), sizeof(mesh.m_TextCoords[a].x));
		meshFile.read((char*)(&mesh.m_TextCoords[a].y), sizeof(mesh.m_TextCoords[a].y));
	}
	for (int a = 0; a < mesh.m_Indices.size(); a++) {
		meshFile.read((char*)(&mesh.m_Indices[a]), sizeof(mesh.m_Indices[a]));
	}
	for (int a = 0; a < mesh.m_triangleNormals.size(); a++) {
		meshFile.read((char*)(&mesh.m_triangleNormals[a].normal.x), sizeof(mesh.m_triangleNormals[a].normal.x));
		meshFile.read((char*)(&mesh.m_triangleNormals[a].normal.y), sizeof(mesh.m_triangleNormals[a].normal.y));
		meshFile.read((char*)(&mesh.m_triangleNormals[a].normal.z), sizeof(mesh.m_triangleNormals[a].normal.z));
		meshFile.read((char*)(&mesh.m_triangleNormals[a].position.x), sizeof(mesh.m_triangleNormals[a].position.x));
		meshFile.read((char*)(&mesh.m_triangleNormals[a].position.y), sizeof(mesh.m_triangleNormals[a].position.y));
		meshFile.read((char*)(&mesh.m_triangleNormals[a].position.z), sizeof(mesh.m_triangleNormals[a].position.z));
		meshFile.read((char*)(&mesh.m_triangleNormals[a].length), sizeof(mesh.m_triangleNormals[a].length));
	}
	for (int a = 0; a < mesh.m_vertexNormals.size(); a++) {
		meshFile.read((char*)(&mesh.m_vertexNormals[a].x), sizeof(mesh.m_vertexNormals[a].x));
		meshFile.read((char*)(&mesh.m_vertexNormals[a].y), sizeof(mesh.m_vertexNormals[a].y));
		meshFile.read((char*)(&mesh.m_vertexNormals[a].z), sizeof(mesh.m_vertexNormals[a].z));
	}
	meshFile.close();
	LOG("Read from custom mesh file: " + std::string(path));
	mesh.PopulateBuffers();
	if (!mesh.m_triangleNormals.empty()) {
		mesh.PopulateFaceNormalsBuffers();
	}
	if (!mesh.m_vertexNormals.empty()) {
		mesh.PopulateVertexNormalBuffers();
	}
	return true;
}

Texture* FileReader::GetTextureFromCustomFile(const char* path) {
	std::ifstream textureFile(path, std::ios::binary);
	if (!textureFile.is_open())
	{
		LOG("Could not open texture file: " + std::string(path));
		return nullptr;
	}
	Texture* texture = new Texture(path);
	unsigned int width, height;
	textureFile.read((char*)(&texture->m_byteSize),sizeof(texture->m_byteSize));
	textureFile.read((char*)(&width), sizeof(width));
	textureFile.read((char*)(&height),sizeof(height));
	const unsigned int channels = 4;
	const unsigned long long dataSize = width * height * channels; //all pixels
	std::vector<unsigned char> pixels(dataSize);
	textureFile.read((char*)(pixels.data()), dataSize);
	textureFile.close();
	glGenTextures(1, &texture->m_textureObj);
	glBindTexture(GL_TEXTURE_2D, texture->m_textureObj);

	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	//UVs
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

	glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

	glGenerateMipmap(GL_TEXTURE_2D);

	glBindTexture(GL_TEXTURE_2D, 0);
	LOG("Read from custom texture file: " + std::string(path));
	return texture;
}
std::unique_ptr<GameObject> FileReader::GetGameObjectFromJsonFile(const std::filesystem::path& path) {
	std::ifstream file(path);
	if (!file.is_open()) {
		LOG("Failed to open game object file: " + path.string());
		return nullptr;
	}
	json data;
	file >> data;
	file.close();

	return DeserializeGameObject(data, path.parent_path());
}
std::unique_ptr<GameObject> FileReader::DeserializeGameObject(const json& data, const std::filesystem::path& jsonDirectory) {
	auto gameObject = std::make_unique<GameObject>(data.value("name", "GameObject"),data.value("id", ""));
	gameObject->m_active = data.value("active", true);

	if (data.contains("transform")) {
		const auto& transformData = data["transform"];

		auto* transform = static_cast<TransformComponent*>(gameObject->GetComponent(ComponentType::TRANSFORM));

		if (!transform) {
			gameObject->CreateComponents({ ComponentType::TRANSFORM });
			transform = static_cast<TransformComponent*>(gameObject->GetComponent(ComponentType::TRANSFORM));
		}
		if (transform) {
			const auto& position = transformData["position"];
			const auto& rotation = transformData["rotation"];
			const auto& scale = transformData["scale"];

			transform->m_position = glm::vec3(position[0], position[1], position[2]);
			transform->SetRotationEuler({ rotation[0], rotation[1], rotation[2]});
			transform->m_scale = glm::vec3(scale[0], scale[1], scale[2]);
		}
	}
	if (data.contains("mesh")) {
		std::string meshUUID = data["mesh"].get<std::string>();
		gameObject->CreateComponents({ ComponentType::MESH });

		auto* meshComponent = static_cast<MeshComponent*>(gameObject->GetComponent(ComponentType::MESH));

		if (meshComponent) {
			meshComponent->SetMeshResource(App::GetInstance().resourceManager.get(), meshUUID);
			if (meshComponent->m_mesh) {
				LOG("Got mesh from path: " + meshUUID);
			}
			else {
				LOG_ERROR("failed to get mesh from path: " + meshUUID);
			}
		}
	}
	if (data.contains("texture")) {
		std::string textureUUID = data["texture"].get<std::string>();
		gameObject->CreateComponents({ ComponentType::MATERIAL });

		auto* materialComponent = static_cast<MaterialComponent*>(gameObject->GetComponent(ComponentType::MATERIAL));

		if (materialComponent) {
			materialComponent->SetTextureResource(App::GetInstance().resourceManager.get(), textureUUID);
			materialComponent->m_hasTexture = (materialComponent->m_Texture != nullptr);
			if (materialComponent->m_Texture) {
				LOG("Loaded texture resource: " + textureUUID);
			}
			else {
				LOG_ERROR("Failed to load texture resource: " + textureUUID);
			}
		}
	}
	if (data.contains("camera")) {
		gameObject->CreateComponents({ ComponentType::CAMERA });
	}
	if (data.contains("children") && data["children"].is_array()) {
		for (const auto& childPathData : data["children"]) {
			std::unique_ptr<GameObject> child;
			if (childPathData.is_string()) {
				std::filesystem::path childPath = jsonDirectory / childPathData.get<std::string>();
				child = GetGameObjectFromJsonFile(childPath);
			}
			else if (childPathData.is_object()) {
				child = DeserializeGameObject(childPathData, jsonDirectory);
			}
			//ONLY IF the gameobject is serilzed, return it
			if (child) {
				gameObject->AddChild(std::move(child));
			}
		}
	}

	return gameObject;
}

std::unique_ptr<Engine::Scene> FileReader::GetSceneFromJsonFile(const std::filesystem::path& path) {
	std::ifstream file(path);

	if (!file.is_open()) {
		LOG("Failed to open scene file: " + path.string());
		return nullptr;
	}

	json data;
	file >> data;
	file.close();

	return DeserializeScene(data, path.parent_path());
}

std::unique_ptr<Engine::Scene> FileReader::DeserializeScene(const json& data, const std::filesystem::path& jsonDirectory) {
	auto scene = std::make_unique<Engine::Scene>();
	std::unique_ptr<GameObject> root;
	if (data["root"].is_string()) {
		std::filesystem::path rootPath = jsonDirectory / data["root"].get<std::string>();
		root = GetGameObjectFromJsonFile(rootPath);
	}
	else if (data["root"].is_object()) {
		root = DeserializeGameObject(data["root"], jsonDirectory);
	}
	//ONLY IF the gameobject is serilzed, return it
	if (root) {
		scene->AddGameObject(root);
	}
	else {
		LOG_ERROR("Failed to deserialize scene root");
		return nullptr;
	}
	return scene;
}