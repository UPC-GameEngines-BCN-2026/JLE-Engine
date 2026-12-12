#pragma once

#include <glm/glm.hpp>
#include <glad/glad.h>

#include <vector>

class AABB {
public:
	glm::vec3 m_vec; // components > 0
	glm::vec3 m_p;

	AABB() {
		m_vec = glm::vec3(0, 0, 0);
		m_p = glm::vec3(0, 0, 0);
	}

	AABB(const glm::vec3& vec, const glm::vec3& p) {
		m_vec = vec;
		m_p = p;
	}

	void Set(const glm::vec3& min, const glm::vec3& max) {
		m_p = (min + max) * 0.5f;
		m_vec = (max - min) * 0.5f;
	}

	std::vector<glm::vec3> GetVertex() const {
		std::vector<glm::vec3> ret;

		float x = m_vec.x;
		float y = m_vec.y;
		float z = m_vec.z;

		ret.emplace_back(glm::vec3(m_p + m_vec));
		ret.emplace_back(glm::vec3(m_p.x - x, m_p.y + y, m_p.z + z));
		ret.emplace_back(glm::vec3(m_p.x + x, m_p.y - y, m_p.z + z));
		ret.emplace_back(glm::vec3(m_p.x + x, m_p.y + y, m_p.z - z));
		ret.emplace_back(glm::vec3(m_p.x - x, m_p.y - y, m_p.z + z));
		ret.emplace_back(glm::vec3(m_p.x + x, m_p.y - y, m_p.z - z));
		ret.emplace_back(glm::vec3(m_p.x - x, m_p.y + y, m_p.z - z));
		ret.emplace_back(glm::vec3(m_p.x - x, m_p.y - y, m_p.z - z));

		return ret;
	}

	void GetMinMax(glm::vec3& min, glm::vec3& max) const {
		glm::vec3 halfSize = glm::abs(m_vec);
		min = m_p - halfSize;
		max = m_p + halfSize;
	}

	std::vector<AABB> GetSubAABB() const{
		std::vector<AABB> ret;
		glm::vec3 newVec = glm::abs(m_vec) * 0.5f;
		
		for (int i = 0; i < 8; ++i) {
			glm::vec3 sign = {
				(i & 1) ? 1.f : -1.f,
				(i & 2) ? 1.f : -1.f,
				(i & 4) ? 1.f : -1.f
			};

			glm::vec3 newP = m_p + sign * newVec;
			ret.emplace_back(newVec, newP);
		}

		return ret;
	}
};