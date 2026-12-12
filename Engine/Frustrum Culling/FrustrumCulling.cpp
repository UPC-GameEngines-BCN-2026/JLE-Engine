#include "FrustrumCulling.h"

#include "../../Editor/App.h"
#include "../Modules/Camera.h"
#include "../Modules/Render.h"
#include "../Modules/Scene.h"
#include "../Octree.h"
#include "../Components/CameraComponent.h"
#include "../GameObject.h"

std::vector<GameObject*> Engine::FrustrumCulling::GetRenderableGameObjects()
{
	UpdateFrustrum();
	std::vector<GameObject*> gameObjects;
	App::GetInstance().scene->GetOctree()->GetGameObjectsInFrustrum(gameObjects, this);

	return gameObjects;
}

void Engine::FrustrumCulling::UpdateFrustrum()
{
	CameraComponent* activeCamera = App::GetInstance().camera->GetActiveCamera();
	float n = activeCamera->m_nearPlane;
	float f = activeCamera->m_farPlane;
	float z_pos[2] = { n, f };
	glm::vec3 position = activeCamera->GetTransform()->m_position;

	float radYaw = glm::radians(activeCamera->m_yaw);
	float radPitch = glm::radians(activeCamera->m_pitch);
	glm::vec3 direction(cos(radYaw) * cos(radPitch), sin(radPitch), sin(radYaw) * cos(radPitch));

	glm::vec3 rightVec = glm::normalize(glm::cross(direction, { 0, 1, 0 }));
	glm::vec3 upVec = glm::cross(rightVec, direction);

	float ratio = App::GetInstance().render->m_sceneWindowSize.y / App::GetInstance().render->m_sceneWindowSize.x;
	float halfHeight = f * glm::radians(activeCamera->m_fov) / 2;
	float halfWidth = halfHeight * ratio;

	m_vertices.clear();
	for (size_t i = 0; i < 2; ++i) {
		m_vertices.emplace_back(position + direction * z_pos[i] + upVec + rightVec);
		m_vertices.emplace_back(position + direction * z_pos[i] + upVec - rightVec);
		m_vertices.emplace_back(position + direction * z_pos[i] - upVec + rightVec);
		m_vertices.emplace_back(position + direction * z_pos[i] - upVec - rightVec);
	}

	m_planes.clear();

	glm::vec3 plane;
	glm::vec3 vec1;
	glm::vec3 vec2;

	vec1 = m_vertices[0] - m_vertices[1];
	vec2 = m_vertices[0] - m_vertices[2];
	plane = glm::cross(vec1, vec2);
	m_planes.emplace_back(plane);

	vec1 = m_vertices[0] - m_vertices[2];
	vec2 = m_vertices[0] - m_vertices[4];
	plane = glm::cross(vec1, vec2);
	m_planes.emplace_back(plane);

	vec1 = m_vertices[0] - m_vertices[1];
	vec2 = m_vertices[0] - m_vertices[4];
	plane = glm::cross(vec1, vec2);
	m_planes.emplace_back(plane);

	vec1 = m_vertices[7] - m_vertices[5];
	vec2 = m_vertices[7] - m_vertices[6];
	plane = glm::cross(vec1, vec2);
	m_planes.emplace_back(plane);

	vec1 = m_vertices[7] - m_vertices[3];
	vec2 = m_vertices[7] - m_vertices[5];
	plane = glm::cross(vec1, vec2);
	m_planes.emplace_back(plane);

	vec1 = m_vertices[7] - m_vertices[3];
	vec2 = m_vertices[7] - m_vertices[6];
	plane = glm::cross(vec1, vec2);
	m_planes.emplace_back(plane);
}

Engine::BoxSideOfFrustrum Engine::FrustrumCulling::ContainsAABB(const AABB& aabb)
{
	std::vector<glm::vec3> vCorner = aabb.GetVertex();
	int iTotalIn = 0;

	for (int p = 0; p < 6; ++p) {
		int iInCount = 8;
		int iPtIn = 1;
		for (int i = 0; i < 8; ++i) {
			if (SideOfPlane(m_planes[p], vCorner[i]) == VertexSideOfPlane::OUTSIDE) {
				iPtIn = 0;
				--iInCount;
			}
		}

		if (iInCount == 0) return(BoxSideOfFrustrum::OUTSIDE);

		iTotalIn += iPtIn;
	}

	if (iTotalIn == 6) return(BoxSideOfFrustrum::INSIDE);
	return(BoxSideOfFrustrum::INTERSECT);
}

Engine::VertexSideOfPlane Engine::FrustrumCulling::SideOfPlane(const glm::vec3& plane, const glm::vec3& vertex)
{
	float d = -glm::dot(plane, vertex);

	if (d < 0) return VertexSideOfPlane::OUTSIDE;
	return VertexSideOfPlane::INSIDE;
}

void Engine::FrustrumCulling::RenderDebug() {
	App::GetInstance().render->GetDebugDraw()->AddFrustrum(m_vertices);
}