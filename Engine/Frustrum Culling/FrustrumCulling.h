#pragma once

#include <vector>
#include <glm/glm.hpp>
#include <glad/glad.h>

class GameObject;
class CameraComponent;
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
		VertexSideOfPlane SideOfPlane(const glm::vec4& plane, const glm::vec3& vertex);
		std::vector<GameObject*> GetRenderableGameObjects();

		void RenderDebug();

		CameraComponent* GetCamera() const { return m_camera; }
		void SetCamera(CameraComponent* cameraComponent) { m_camera = cameraComponent; }

	private:
		void UpdateFrustrum();

	private:
		std::vector<glm::vec4> m_planes;
		std::vector<glm::vec3> m_vertices;
		CameraComponent* m_camera = nullptr;
	};
}