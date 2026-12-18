#include "TextureLoader.h"
#include "../../Engine/Resources/Mesh.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <iostream>
#include <filesystem>
#include <glad/glad.h>
#include <SDL3/SDL.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "../Log.h"
#include <il.h>

Editor::TextureLoader::TextureLoader() : Module() {
	m_name = "TextureLoader";
}

Editor::TextureLoader::~TextureLoader() {

}
bool Editor::TextureLoader::Awake() {
	ilInit();
	LOG("DevIL initialized");

	return true;
}

bool Editor::TextureLoader::CleanUp() {
	ilShutDown();

	return true;
}

Texture* Editor::TextureLoader::InitMaterial(const aiScene* pScene, const std::string& filename, unsigned int materialIndex, bool& hasTexture) {
	//Extract the directory part from the file name
	std::filesystem::path filePath = filename;
	std::filesystem::path fileDir = filePath.parent_path();

	if (!pScene || materialIndex >= pScene->mNumMaterials) {
		LOG("TextureLoader -> InitMaterial(): Invalid material index");
		return nullptr;
	}
	const aiMaterial* pMaterial = pScene->mMaterials[materialIndex];
	if (pMaterial->GetTextureCount(aiTextureType_DIFFUSE) == 0) {
		return nullptr;
	}
	aiString path;
	if (pMaterial->GetTexture(aiTextureType_DIFFUSE, 0, &path, NULL, NULL, NULL, NULL, NULL) != AI_SUCCESS) {
		return nullptr;
	}
	std::string p(path.C_Str());
	if (p.empty()) {
		LOG("No Textures path in this model");
		return nullptr;
	}
	std::replace(p.begin(), p.end(), '\\', '/');
	std::filesystem::path dirTextPath = std::filesystem::path("Assets/textures") / std::filesystem::path(p).filename();
			//Load texture
	Texture* newTexture = new Texture(dirTextPath.string());
	if (!LoadFromFile(newTexture, newTexture->m_fileName, hasTexture)) {
		LOG("TextureLoader -> InitMaterials(): Error loading texture: " + dirTextPath.string());
		delete newTexture;
		return nullptr;
	}
	else {
		LOG("TextureLoader -> InitMaterials(): Loaded texture: " + dirTextPath.string());
	}
		
	return newTexture;
}

bool Editor::TextureLoader::LoadFromFile(Texture* tex,const std::string& fileName, bool& hasTexture) {
	tex->m_fileName = fileName;
	hasTexture = LoadTexture(tex, fileName);
	return hasTexture;
}

bool Editor::TextureLoader::ChangeTexture(std::vector<Texture*>& m_Tex, unsigned int materialIndex, const std::string& fileName, bool& hasTexture) {
	if (materialIndex >= m_Tex.size()) {
		m_Tex.resize(materialIndex + 1, nullptr);
	}

	if (m_Tex[materialIndex] == nullptr) {
		m_Tex[materialIndex] = new Texture(fileName);
	}
	// change material
	if (!LoadFromFile(m_Tex[materialIndex], fileName, hasTexture)) {
		LOG("TextureLoader -> ChangeTexture(): Error loading texture: " + fileName);
		delete m_Tex[materialIndex];
		m_Tex[materialIndex] = nullptr;
		hasTexture = false;
		return false;
	}

	return true;
}

bool Editor::TextureLoader::LoadCheckers(Texture* tex) {
	return LoadTexture(tex, m_checkersPath);
}

bool Editor::TextureLoader::ReturnFromCheckers(Texture* tex) {
	return LoadTexture(tex, tex->m_fileName);
}

bool Editor::TextureLoader::LoadTexture(Texture* tex, const std::string& fileName) {
	ILuint imageID = 0;
	ilGenImages(1, &imageID);
	ilBindImage(imageID);

	if (!ilLoadImage(fileName.c_str())) {
		LOG("cwd: " + std::filesystem::current_path().string());
		LOG("exists: " + std::to_string(std::filesystem::exists(fileName)));
		LOG("DevIL error: " + std::to_string(ilGetError()));
		LOG("Failed to load Texture:" + fileName);
		ilDeleteImages(1, &imageID);
		return false;
	}

	tex->m_byteSize = ilGetInteger(IL_IMAGE_SIZE_OF_DATA);

	ilConvertImage(IL_RGBA, IL_UNSIGNED_BYTE);

	glGenTextures(1, &tex->m_textureObj);
	glBindTexture(GL_TEXTURE_2D, tex->m_textureObj);

	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, ilGetInteger(IL_IMAGE_WIDTH), ilGetInteger(IL_IMAGE_HEIGHT), 0, GL_RGBA, GL_UNSIGNED_BYTE, ilGetData());
	
	glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	//UVs
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

	glGenerateMipmap(GL_TEXTURE_2D);

	// Release the CPU-side image.
	ilDeleteImages(1, &imageID);

	glBindTexture(GL_TEXTURE_2D, 0);

	return (tex->m_textureObj != 0);
}