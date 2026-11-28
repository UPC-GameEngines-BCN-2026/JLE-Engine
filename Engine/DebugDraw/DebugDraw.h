#pragma once

#include <vector>
#include "glm/glm.hpp"
#include <glad/glad.h>
#include "../AABB.h"

class DebugDraw {
public:
	DebugDraw() { Init(); }
	~DebugDraw() {}

	void AddAABB(const AABB& aabb);
	void Init();
	void RenderDebug(const GLuint& program, const glm::mat4& modelViewProj);

private:
	std::vector<glm::vec3> m_Vertices;

	GLuint m_VAO;
	GLuint m_VBO;
};