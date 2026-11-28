#include "DebugDraw.h"
#include "glad/glad.h"
#include "../AABB.h"

void DebugDraw::AddAABB(const AABB& aabb) {
	std::vector<glm::vec3> vertices = aabb.GetVertex();
	unsigned int edges[12][2] = {
		{0,1},{0,2},{0,3},{1,4},{1,6},{2,4},
		{2,5},{3,5},{3,6},{4,7},{5,7},{6,7}
	};
	for (const auto& edge : edges) {
		m_Vertices.emplace_back(vertices[edge[0]]);
		m_Vertices.emplace_back(vertices[edge[1]]);
	}
}

void DebugDraw::Init() {
	glGenVertexArrays(1, &m_VAO);
	glGenBuffers(1, &m_VBO);
	glBindVertexArray(m_VAO);
	glBindBuffer(GL_ARRAY_BUFFER, m_VBO);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);

	glBindVertexArray(0);
}

void DebugDraw::RenderDebug(const GLuint& program, const glm::mat4& modelViewProj) {
	glUseProgram(program);
	glUniformMatrix4fv(glGetUniformLocation(program, "modelViewProj"), 1, GL_FALSE, &modelViewProj[0][0]);

	glBindVertexArray(m_VAO);
	glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
	glBufferData(GL_ARRAY_BUFFER, m_Vertices.size() * sizeof(glm::vec3),m_Vertices.data(), GL_STATIC_DRAW);
	glUniform1i(glGetUniformLocation(program, "uDebugDraw"), 1); //set DebugDraw to true
	glUniform3f(glGetUniformLocation(program, "uDebugColor"), 0.f, 1.f, 0.f);

	glDrawArrays(GL_LINES, 0, (GLsizei)m_Vertices.size());
	glUniform1i(glGetUniformLocation(program, "uDebugDraw"), 0);
	glBindVertexArray(0);
	m_Vertices.clear();
}