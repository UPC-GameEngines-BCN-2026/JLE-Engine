#pragma once
#include "../../Engine/Module.h"
class Mesh;
namespace Editor {
	class Importer : public Module {
	public:
		Importer();

		~Importer();

		bool Awake();

		void ImportMeshToCustomFile(const Mesh& mesh, std::string name = "mesh");
	private:

	};
}