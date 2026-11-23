#pragma once
#include "../../Engine/Module.h"
#include "../../Engine/Mesh.h"
#include "../../Engine/GameObject.h"
#include "glm/glm.hpp"
#include <memory>
#include <vector>
class Mesh;
/// <summary>
/// Also known as Assimp loader
/// </summary>
class ModelLoader : public Module {
public:
	ModelLoader();

	~ModelLoader();

	std::unique_ptr<GameObject> LoadMesh(const std::string& filename);

	Mesh LoadPrimitive(const std::vector<float>& vertices, const std::vector<int>& indices);

	void LoadFaceNormals(Mesh& mesh);

private:
	bool InitFromScene(Mesh& mesh, const aiScene* pScene, const std::string& filename, const unsigned int meshIndex);

	void CountVerticesAndIndices(Mesh& mesh, const aiScene* pScene, unsigned int& numVertices, unsigned int& numIndices, const unsigned int meshIndex);

	void ReserveSpace(Mesh& mesh, unsigned int numVertices, unsigned int numIndices);

	void InitSingleMesh(Mesh& mesh, const aiMesh* paiMesh);

	void PopulateBuffers(Mesh& mesh);

	std::vector<float> PutAllStridesIntoOneVector(const Mesh& mesh);

	std::unique_ptr<GameObject> ProcessNode(const aiNode* node,	const aiScene* pScene, const std::string& filename);

	void ApplyNodeTransform(GameObject* gameObject,	const aiMatrix4x4& transformation);
private:
	//FaceNormal
	FaceNormal GetNormal(const glm::vec3& A, const glm::vec3 B, const glm::vec3 C);
};