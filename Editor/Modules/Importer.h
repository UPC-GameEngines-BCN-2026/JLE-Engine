#pragma once
#include "../../Engine/Module.h"
#include <string>
class Mesh;
namespace Editor {
	class Importer : public Engine::Module {
	public:
		Importer();

		~Importer();

		void ImportMeshToCustomFile(const Mesh& mesh, std::string name = "mesh");

		void ImportTextureToCustomFile(const std::string& fileName, std::string name = "texture");
	private:

	};
}