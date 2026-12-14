#include "Mesh.h"
#include "Mesh.h"
#include <iostream>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

// OpenGL
#include <glad/glad.h>
#include <SDL3/SDL.h>

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "../Components/MaterialComponent.h"

#define ARRAY_SIZE_IN_ELEMENTS(a) (sizeof(a)/sizeof(a[0]))

#define ASSIMP_LOAD_FLAGS (aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_FlipUVs | aiProcess_JoinIdenticalVertices)
#define COLOR_TEXTURE_UNIT GL_TEXTURE0

#define POSITION_LOCATION 0
#define TEX_COORD_LOCATION 1
#define NORMAL_LOCATION 2

void VertexLayout::SetLayout(VertexLayoutType type) {
	this->type = type;

	attributes.clear();
	stride = 0;

	attributes.emplace_back(0, 3, stride);
	stride += 3 * sizeof(float);

	if (type == VertexLayoutType::PosN ||
		type == VertexLayoutType::PosNUV) {
		attributes.emplace_back(1, 3, stride);
		stride += 3 * sizeof(float);
	}

	if (type == VertexLayoutType::PosNUV) {
		attributes.emplace_back(2, 2, stride);
		stride += 2 * sizeof(float);
	}
}
Mesh::Mesh() {

}

Mesh::~Mesh() {
	//Clear();
}

void Mesh::Render(MaterialComponent* materialComponent) {
	glBindVertexArray(m_VAO);

	if (materialComponent && materialComponent->m_Texture) {
		materialComponent->m_Texture->Bind(COLOR_TEXTURE_UNIT);
	}

	glDrawElements(GL_TRIANGLES,
		m_Indices.size(),
		GL_UNSIGNED_INT,
		nullptr
	);

	glBindVertexArray(0);
}

void Mesh::Clear() {
	if (m_VAO != 0) {
		glDeleteVertexArrays(1, &m_VAO);
		m_VAO = 0;
	}
	if (m_VBO != 0) {
		glDeleteBuffers(1, &m_VBO);
		m_VBO = 0;
	}

	if (m_EBO != 0) {
		glDeleteBuffers(1, &m_EBO);
		m_EBO = 0;
	}
	if (m_FaceNormalsVBO != 0) {
		glDeleteBuffers(1, &m_FaceNormalsVBO);
		m_FaceNormalsVBO = 0;
	}

	if (m_FaceNormalsVAO != 0) {
		glDeleteVertexArrays(1, &m_FaceNormalsVAO);
		m_FaceNormalsVAO = 0;
	}

	if (m_VertexNormalsVBO != 0) {
		glDeleteBuffers(1, &m_VertexNormalsVBO);
		m_VertexNormalsVBO = 0;
	}

	if (m_VertexNormalsVAO != 0) {
		glDeleteVertexArrays(1, &m_VertexNormalsVAO);
		m_VertexNormalsVAO = 0;
	}
}

void Mesh::PopulateFaceNormalsBuffers() {
	if (m_triangleNormals.empty()) return;

	std::vector<glm::vec3> vertices;
	for (const auto& triangleNormal : m_triangleNormals) {
		vertices.emplace_back(triangleNormal.position);
		vertices.emplace_back(triangleNormal.position + triangleNormal.normal * triangleNormal.length);
	}

	if (m_FaceNormalsVAO == 0) {
		glGenVertexArrays(1, &m_FaceNormalsVAO);
		glGenBuffers(1, &m_FaceNormalsVBO);
	}

	glBindVertexArray(m_FaceNormalsVAO);
	glBindBuffer(GL_ARRAY_BUFFER, m_FaceNormalsVBO);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3), vertices.data(), GL_STATIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);

	glBindVertexArray(0);
}

void Mesh::PopulateVertexNormalBuffers()
{
	if (m_vertexNormals.empty()) return;

	std::vector<glm::vec3> vertices;
	size_t i = 0;
	for (const auto& vertexNormal : m_vertexNormals) {
		vertices.emplace_back(m_Positions[i]);
		vertices.emplace_back(m_Positions[i] + vertexNormal);
		++i;
	}

	if (m_VertexNormalsVAO == 0) {
		glGenVertexArrays(1, &m_VertexNormalsVAO);
		glGenBuffers(1, &m_VertexNormalsVBO);
	}

	glBindVertexArray(m_VertexNormalsVAO);
	glBindBuffer(GL_ARRAY_BUFFER, m_VertexNormalsVBO);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3), vertices.data(), GL_STATIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);

	glBindVertexArray(0);
}

void Mesh::PopulateBuffers() {
	glGenVertexArrays(1, &m_VAO);
	glGenBuffers(1, &m_VBO);
	glGenBuffers(1, &m_EBO);
	glBindVertexArray(m_VAO);

	std::vector<float> allVerticesData = PutAllStridesIntoOneVector();
	glBindVertexArray(m_VAO);
	glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(float) * allVerticesData.size(), allVerticesData.data(), GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(unsigned int) * m_Indices.size(), m_Indices.data(), GL_STATIC_DRAW);

	for (auto& attribute : m_vertexLayout.attributes) {
		glEnableVertexAttribArray(attribute.index);
		glVertexAttribPointer(attribute.index, attribute.numComponents, GL_FLOAT, GL_FALSE, m_vertexLayout.stride, (void*)attribute.offset);
	}
	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

std::vector<float> Mesh::PutAllStridesIntoOneVector() {
	std::vector<float> ret;
	ret.reserve(m_Positions.size() * (m_vertexLayout.stride / sizeof(float)));
	for (unsigned int a = 0; a < m_Positions.size(); a++) {
		ret.push_back(m_Positions[a].x);
		ret.push_back(m_Positions[a].y);
		ret.push_back(m_Positions[a].z);
		if (m_vertexLayout.type == VertexLayoutType::PosN ||
			m_vertexLayout.type == VertexLayoutType::PosNUV) {
			ret.push_back(m_vertexNormals[a].x);
			ret.push_back(m_vertexNormals[a].y);
			ret.push_back(m_vertexNormals[a].z);
		}
		if (m_vertexLayout.type == VertexLayoutType::PosNUV) {
			ret.push_back(m_TextCoords[a].x);
			ret.push_back(m_TextCoords[a].y);
		}
	}
	return ret;
}