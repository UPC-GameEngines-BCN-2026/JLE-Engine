#pragma once
#include "../../Engine/Module.h"
#include "../../Engine/Resources/Texture.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <vector>
class Texture;

namespace Editor {
	class TextureLoader : public Engine::Module {
	public:
		TextureLoader();

		~TextureLoader();

		bool Awake();
		bool CleanUp();

		//Textures from the fbx
		Texture* InitMaterial(const aiScene* pScene, const std::string& filename, unsigned int materialIndex, bool& hasTexture);

		bool LoadFromFile(Texture* tex, const std::string& fileName, bool& hasTexture);

		bool ChangeTexture(std::vector<Texture*>& m_Tex, unsigned int materialIndex, const std::string& fileName, bool& hasTexture);

		bool LoadCheckers(Texture* tex);

		bool ReturnFromCheckers(Texture* tex);

		bool LoadTexture(Texture* tex, const std::string& fileName);

		std::string GetCheckersPath() { return m_checkersPath; }
	private:

		std::string m_checkersPath = "Data/PrimitiveTextures/checkerboard.dds";
	};
}