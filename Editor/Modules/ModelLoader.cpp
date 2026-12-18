#include "ModelLoader.h"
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
#include "../../Engine/Components/MeshComponent.h"
#include "../../Engine/Components/TransformComponent.h"
#include "../../Engine/Components/MaterialComponent.h"
#include "TextureLoader.h"
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/matrix_decompose.hpp>
#include "imgui.h"
#include "ImGuizmo.h"

#define ARRAY_SIZE_IN_ELEMENTS(a) (sizeof(a)/sizeof(a[0]))
#define ASSIMP_LOAD_FLAGS (aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_FlipUVs | aiProcess_JoinIdenticalVertices | aiProcess_GenBoundingBoxes)

//scene
#include "../../Engine/Modules/Scene.h"
#include "../../Engine/Octree.h"

Editor::ModelLoader::ModelLoader() : Module() {
	m_name = "ModelLoader";
}

Editor::ModelLoader::~ModelLoader() {

}

std::unique_ptr<GameObject> Editor::ModelLoader::LoadMesh(const std::string& filename) {
	std::filesystem::path fileName = filename;

	Assimp::Importer importer;

	//search for model and texture
	const aiScene* pScene = importer.ReadFile(filename.c_str(), ASSIMP_LOAD_FLAGS);
	
	if (!pScene) {
		LOG("Error parsing " + filename + ": " + importer.GetErrorString());
		return nullptr;
	}

	auto root = ProcessNode(pScene->mRootNode, pScene, filename);
	if (!root) {
		LOG("Failed to init the model");
		return nullptr;
	}
	root->m_name = fileName.stem().string();
	glBindVertexArray(0);

	return root;
}

Mesh Editor::ModelLoader::LoadPrimitive(const std::vector<float>& vertices, const std::vector<int>& indices) {
	Mesh newMesh;

	glGenVertexArrays(1, &newMesh.m_VAO);
	glGenBuffers(1, &newMesh.m_VBO);
	glGenBuffers(1, &newMesh.m_EBO);

	glBindVertexArray(newMesh.m_VAO);

	glBindBuffer(GL_ARRAY_BUFFER, newMesh.m_VBO);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, newMesh.m_EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(int), indices.data(), GL_STATIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(2);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));

	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	//primitive vertices <-> mesh positions
	for (size_t i = 0; i + 7 < vertices.size(); i += 8) {
		newMesh.m_Positions.emplace_back(vertices[i], vertices[i + 1], vertices[i + 2]);
	}

	return newMesh;
}
bool Editor::ModelLoader::InitFromScene(Mesh& mesh, const aiScene* pScene, const std::string& filename, const unsigned int meshIndex) {
	const aiMesh* paiMesh = pScene->mMeshes[meshIndex];
	unsigned int numVertices = paiMesh->mNumVertices;
	unsigned int numIndices = paiMesh->mNumFaces * 3;
	ReserveSpace(mesh, numVertices, numIndices);
	InitSingleMesh(mesh, paiMesh);
	mesh.PopulateBuffers();
	return true;
}

void Editor::ModelLoader::CountVerticesAndIndices(Mesh& mesh, const aiScene* pScene, unsigned int& numVertices, unsigned int& numIndices, const unsigned int meshIndex) {
	mesh.materialIndex = pScene->mMeshes[meshIndex]->mMaterialIndex;
	mesh.numIndices = pScene->mMeshes[meshIndex]->mNumFaces * 3;
	mesh.baseVertex = numVertices;
	mesh.baseIndex = numIndices;

	numVertices += pScene->mMeshes[meshIndex]->mNumVertices;
	numIndices += mesh.numIndices;
}

void Editor::ModelLoader::ReserveSpace(Mesh& mesh, unsigned int numVertices, unsigned int numIndices) {
	mesh.m_Positions.reserve(numVertices);
	mesh.m_vertexNormals.reserve(numVertices);
	mesh.m_TextCoords.reserve(numVertices);
	mesh.m_Indices.reserve(numIndices);
}

void Editor::ModelLoader::InitSingleMesh(Mesh& mesh, const aiMesh* paiMesh) {
	const aiVector3D Zero3D(0.0f, 0.0f, 0.0f);
	mesh.m_BoundingBox.max = { paiMesh->mAABB.mMax.x, paiMesh->mAABB.mMax.y, paiMesh->mAABB.mMax.z };
	mesh.m_BoundingBox.min = { paiMesh->mAABB.mMin.x, paiMesh->mAABB.mMin.y, paiMesh->mAABB.mMin.z };

	//populate the vertex attribute vectors
	for (unsigned int i = 0; i < paiMesh->mNumVertices; i++) {
		const aiVector3D& pPos = paiMesh->mVertices[i];
		const aiVector3D& pNormal = paiMesh->mNormals[i];
		const aiVector3D& pTextCoord = paiMesh->HasTextureCoords(0) ? paiMesh->mTextureCoords[0][i] : Zero3D;

		mesh.m_Positions.push_back({ pPos.x, pPos.y, pPos.z });
		mesh.m_vertexNormals.push_back({ pNormal.x, pNormal.y, pNormal.z });
		mesh.m_TextCoords.push_back(Vector2f(pTextCoord.x, pTextCoord.y));
	}

	//populate the index buffer
	for (unsigned int i = 0; i < paiMesh->mNumFaces; i++) {
		const aiFace& face = paiMesh->mFaces[i];
		assert(face.mNumIndices == 3);
		mesh.m_Indices.push_back(face.mIndices[0]);
		mesh.m_Indices.push_back(face.mIndices[1]);
		mesh.m_Indices.push_back(face.mIndices[2]);
	}
}

FaceNormal Editor::ModelLoader::GetNormal(const glm::vec3& A, const glm::vec3 B, const glm::vec3 C) { //TODO: move the FaceNormal code to mesh and load the FaceNormal vector after creating the mesh
	//calculate normal
	glm::vec3 vector1 = B - A;
	glm::vec3 vector2 = C - A;

	glm::vec3 normal = glm::cross(vector1, vector2);
	normal = glm::normalize(normal);

	//calculate incenter
	float a = glm::distance(B, C);
	float b = glm::distance(A, C);
	float c = glm::distance(A, B);

	if (a + b + c == 0.0f) return FaceNormal({ 0,0,0 }, { 0,0,0 }, 1);

	glm::vec3 position = (a * A + b * B + c * C) / (a + b + c);

	return FaceNormal(normal, position, 1);
}

void Editor::ModelLoader::LoadFaceNormals(Mesh& mesh) {
	mesh.m_triangleNormals.clear();

	const auto& vertices = mesh.m_Positions;
	for (unsigned int i = 0; i + 2 < mesh.m_Indices.size(); i += 3) {
		unsigned int i1 = mesh.m_Indices[i];
		unsigned int i2 = mesh.m_Indices[i + 1];
		unsigned int i3 = mesh.m_Indices[i + 2];
		if (i1 >= vertices.size() || i2 >= vertices.size() || i3 >= vertices.size()) {
			continue;
		}
		mesh.m_triangleNormals.emplace_back(GetNormal(vertices[i1], vertices[i2], vertices[i3]));
	}
}

std::unique_ptr<GameObject> Editor::ModelLoader::ProcessNode(const aiNode* node, const aiScene* pScene, const std::string& filename) {
	auto gameObject = std::make_unique<GameObject>();
	gameObject->m_name = node->mName.C_Str();
	gameObject->CreateComponents({ ComponentType::TRANSFORM});
	ApplyNodeTransform(gameObject.get(), node->mTransformation);
	if (node->mNumMeshes != 0) {
		for (int a = 0; a < node->mNumMeshes; a++) {
			auto meshChild = std::make_unique<GameObject>();
			meshChild->m_name = pScene->mMeshes[node->mMeshes[a]]->mName.C_Str();
			meshChild->CreateComponents({ ComponentType::TRANSFORM, ComponentType::MESH, ComponentType::MATERIAL });

			auto* meshChildmeshComponent = static_cast<MeshComponent*>(meshChild->GetComponent(ComponentType::MESH));

			meshChildmeshComponent->m_mesh = new Mesh();
			meshChildmeshComponent->m_importMeshIndex =	node->mMeshes[a];

			if (pScene->mMeshes[node->mMeshes[a]]->HasNormals() && pScene->mMeshes[node->mMeshes[a]]->HasTextureCoords(0)) {
				meshChildmeshComponent->m_mesh->m_vertexLayout.SetLayout(VertexLayoutType::PosNUV);
			}
			else if (pScene->mMeshes[node->mMeshes[a]]->HasNormals()) {
				meshChildmeshComponent->m_mesh->m_vertexLayout.SetLayout(VertexLayoutType::PosN);
			}
			else {
				meshChildmeshComponent->m_mesh->m_vertexLayout.SetLayout(VertexLayoutType::Pos);
			}
			InitFromScene(*meshChildmeshComponent->m_mesh, pScene, filename, node->mMeshes[a]);
			//triangle/face normals
			LoadFaceNormals(*meshChildmeshComponent->m_mesh);
			meshChildmeshComponent->m_mesh->PopulateFaceNormalsBuffers();
			meshChildmeshComponent->m_mesh->PopulateVertexNormalBuffers();

			auto* materialComponent = static_cast<MaterialComponent*>(meshChild->GetComponent(ComponentType::MATERIAL));
			unsigned int materialIndex = pScene->mMeshes[node->mMeshes[a]]->mMaterialIndex;

			materialComponent->m_Texture = App::GetInstance().textureLoader->InitMaterial(pScene, filename, materialIndex, materialComponent->m_hasTexture);

			if(!materialComponent->m_hasTexture){
				materialComponent->m_Texture = new Texture(App::GetInstance().textureLoader->GetCheckersPath());
				App::GetInstance().textureLoader->LoadFromFile(materialComponent->m_Texture, App::GetInstance().textureLoader->GetCheckersPath(), materialComponent->m_hasTexture);
			}
			meshChild->SetParent(gameObject.get());

			/*ApplyNodeTransform(meshChild.get(), node->mTransformation);*/
			gameObject->GetChildren().push_back(std::move(meshChild));
		}
	}
	for (unsigned int a = 0; a < node->mNumChildren; a++) {
		auto child = ProcessNode(node->mChildren[a], pScene, filename);
		if (child) {
			child->SetParent(gameObject.get());
			gameObject->GetChildren().push_back(std::move(child));
		}
	}
	return gameObject;
}

void Editor::ModelLoader::ApplyNodeTransform(GameObject* gameObject, const aiMatrix4x4& transformation) {
	/*glm::mat4 matrix(1.0f);
	matrix[0][0] = transformation.a1;
	matrix[1][0] = transformation.a2;
	matrix[2][0] = transformation.a3;
	matrix[3][0] = transformation.a4;

	matrix[0][1] = transformation.b1;
	matrix[1][1] = transformation.b2;
	matrix[2][1] = transformation.b3;
	matrix[3][1] = transformation.b4;

	matrix[0][2] = transformation.c1;
	matrix[1][2] = transformation.c2;
	matrix[2][2] = transformation.c3;
	matrix[3][2] = transformation.c4;

	matrix[0][3] = transformation.d1;
	matrix[1][3] = transformation.d2;
	matrix[2][3] = transformation.d3;
	matrix[3][3] = transformation.d4;

	glm::vec3 scale;
	glm::quat rotation;
	glm::vec3 translation;
	glm::vec3 skew;
	glm::vec4 perspective;
	glm::decompose(matrix, scale, rotation, translation, skew, perspective);

	auto* transform = static_cast<TransformComponent*>(gameObject->GetComponent(ComponentType::TRANSFORM));

	transform->m_position = translation;
	transform->m_scale = scale;
	transform->m_rotation = glm::degrees(glm::eulerAngles(rotation));*/
	glm::mat4 matrix = glm::transpose(glm::make_mat4(&transformation.a1)); // Assimp is row-major

	auto* transform = static_cast<TransformComponent*>(gameObject->GetComponent(ComponentType::TRANSFORM));
	ImGuizmo::DecomposeMatrixToComponents(glm::value_ptr(matrix), glm::value_ptr(transform->m_position), glm::value_ptr(transform->m_rotation), glm::value_ptr(transform->m_scale));
	transform->Update();
}