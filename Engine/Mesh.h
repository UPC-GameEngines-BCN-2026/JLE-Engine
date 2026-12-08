#pragma once
#include <assimp/scene.h>
#include <assimp/postprocess.h>

// OpenGL
#include <glad/glad.h>
#include <SDL3/SDL.h>

//GLM
#include "glm/glm.hpp"

class MaterialComponent;

#define INVALID_MATERIAL 0xFFFFFFFF

struct Vector2f {
	union {
		struct {
			float x, y;
		};
		struct {
			float data[2];
		};
	};
	Vector2f() : Vector2f(0, 0) {}
	Vector2f(float x, float y) : x(x), y(y) {}
};
//struct MeshEntry {
//	MeshEntry() {
//		numIndices = 0;
//		baseVertex = 0;
//		baseIndex = 0;
//		materialIndex = INVALID_MATERIAL;
//	}
//	
//};
#define FACE_NORMAL_LENGTH 1

struct FaceNormal {
	glm::vec3 normal;
	glm::vec3 position;
	float length;
	FaceNormal() {
		normal = { 0,0,0 };
		position = { 0,0,0 };
		length = 0;
	}
	FaceNormal(const glm::vec3& normal, const glm::vec3& position, const float& length) {
		this->normal = normal;
		this->position = position;
		this->length = length;
	}
};
enum class VertexLayoutType {
	Pos,
	PosN,
	PosNUV
};

struct VertexAttribute {
	unsigned int index = 0;
	unsigned int numComponents = 0;
	size_t offset = 0;

	VertexAttribute(unsigned int index, unsigned int numComponents, size_t offset) : index(index), numComponents(numComponents), offset(offset) {}
};

struct VertexLayout {
	VertexLayoutType type = VertexLayoutType::Pos;
	std::vector<VertexAttribute> attributes;
	unsigned int stride = 0;

	void SetLayout(VertexLayoutType type);
};

struct BoundingBox {
	glm::vec3 min{ 0.0f };
	glm::vec3 max{ 0.0f };
};

class Mesh {
public:
	Mesh() {};
	~Mesh();

	void Clear();
	void Render(MaterialComponent* materialComponent);
	void PopulateBuffers();
public:
	GLuint m_VAO = 0;
	GLuint m_VBO = 0;
	GLuint m_EBO = 0;

	unsigned int numIndices;
	unsigned int baseVertex;
	unsigned int baseIndex;
	unsigned int materialIndex;

	std::vector<glm::vec3> m_Positions; //vertex positions
	std::vector<Vector2f> m_TextCoords; //UVs 
	std::vector<unsigned int> m_Indices;


	//triangle normals
	std::vector<FaceNormal> m_triangleNormals;

	GLuint m_FaceNormalsVAO = 0;
	GLuint m_FaceNormalsVBO = 0;

	void PopulateFaceNormalsBuffers();

	//vertex normals
	std::vector<glm::vec3> m_vertexNormals;

	GLuint m_VertexNormalsVAO = 0;
	GLuint m_VertexNormalsVBO = 0;

	void PopulateVertexNormalBuffers();

	VertexLayout m_vertexLayout;

	BoundingBox m_BoundingBox;

private:
	std::vector<float> PutAllStridesIntoOneVector();
};