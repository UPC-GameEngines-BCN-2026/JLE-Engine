#pragma once

#include <vector>
#include <glm/glm.hpp>
#include <glad/glad.h>

class GameObject;

class AABB;

namespace Engine {

	enum class BoxSideOfFrustrum {
		INSIDE = 0,
		INTERSECT = 1,
		OUTSIDE = 2
	};

	enum class VertexSideOfPlane {
		INSIDE = 0,
		OUTSIDE = 1,
	};

	class FrustrumCulling {
	public:
		FrustrumCulling() {}
		~FrustrumCulling() {}

		BoxSideOfFrustrum ContainsAABB(const AABB& aabb);
		VertexSideOfPlane SideOfPlane(const glm::vec3& plane, const glm::vec3& vertex);
		std::vector<GameObject*> GetRenderableGameObjects();

		void RenderDebug();

	private:
		std::vector<glm::vec3> m_planes;
		std::vector<glm::vec3> m_vertices;
		void UpdateFrustrum();
	};
}