#include "FileReader.h"
#include "../Editor/Log.h"
#include "Mesh.h"
#include <iostream>
#include <fstream>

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

	return EditorSettings(showAbout, showConfig, showScene, showInspector, showConsole, showHierarchy);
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
Mesh FileReader::GetMeshFromCustomFile(const char* path) {
	Mesh mesh;
	unsigned int vertexCount, texCount, indexCount, triangleNormalsCount, vertexNormalsCount, vertexLayout;
	std::ifstream meshFile(path, std::ios::binary);
	if (!meshFile.is_open())
	{
		LOG("Could not open mesh file: " + std::string(path));
		return mesh;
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
	return mesh;
}

Texture* FileReader::GetTextureFromCustomFile(const char* path) {
	Texture* texture = new Texture(path);
	unsigned int width, height;
	std::ifstream textureFile(path, std::ios::binary);
	if (!textureFile.is_open())
	{
		LOG("Could not open texture file: " + std::string(path));
		return texture;
	}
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

	glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	//UVs
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

	glGenerateMipmap(GL_TEXTURE_2D);

	glBindTexture(GL_TEXTURE_2D, 0);
	LOG("Read from custom texture file: " + std::string(path));
	return texture;
}