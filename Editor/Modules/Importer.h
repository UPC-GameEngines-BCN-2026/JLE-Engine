#pragma once
#include "../../Engine/Module.h"
class Mesh;
class Importer : public Module {
public:
	Importer();

	~Importer();

	bool Awake();

	void ImportMeshToCustomFile(const Mesh& mesh, std::string name = "mesh");
private:

};