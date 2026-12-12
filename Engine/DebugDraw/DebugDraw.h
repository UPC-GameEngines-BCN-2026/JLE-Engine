#pragma once

#include <vector>
#include "glm/glm.hpp"
#include <glad/glad.h>
#include "../AABB.h"

enum class OwnerAABB {
	GAME_OBJECT = 0,
	NODE
};

class DebugDraw {
public:
	DebugDraw() { Init(); }
	~DebugDraw() {}

	void AddAABB(const AABB& aabb, const OwnerAABB& ownerType);
	void AddFrustrum(const std::vector<glm::vec3>& vertex);
	void Init();
	void RenderDebug(const GLuint& program, const glm::mat4& modelViewProj);

private:
	std::vector<glm::vec3> m_GameObjectsAABBVertices;
	std::vector<glm::vec3> m_NodesAABBVertices;
	std::vector<glm::vec3> m_FrustrumVertices;

	GLuint m_VAO;
	GLuint m_VBO;
};