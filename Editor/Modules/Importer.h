#pragma once
#include "../../Engine/Module.h"
#include "../../Engine/GameObject.h"
#include <string>
class Mesh;
namespace Editor {
	class Importer : public Engine::Module {
	public:
		Importer();

		~Importer();

		void ImportMeshToCustomFile(const Mesh& mesh, std::string name = "mesh");

		void ImportTextureToCustomFile(const std::string& fileName, std::string name = "texture");

		void ImportModelToCustomFile(const GameObject& gameObject, std::string name = "gameObject");

		void ImportSceneToCustomFile(std::string name = "scene");
	private:

	};
}