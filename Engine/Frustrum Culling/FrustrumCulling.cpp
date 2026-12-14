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
	float z_pos[2] = { m_camera->m_nearPlane, m_camera->m_farPlane };
	glm::vec3 position = m_camera->GetTransform()->m_position;

	float radYaw = glm::radians(m_camera->m_yaw);
	float radPitch = glm::radians(m_camera->m_pitch);
	glm::vec3 direction(cos(radYaw) * cos(radPitch), sin(radPitch), sin(radYaw) * cos(radPitch));

	glm::vec3 rightVec = glm::normalize(glm::cross(direction, { 0, 1, 0 }));
	glm::vec3 upVec = glm::cross(rightVec, direction);

	float aspect = App::GetInstance().render->m_sceneWindowSize.x / App::GetInstance().render->m_sceneWindowSize.y;
	float tanHalfFov = tan(glm::radians(m_camera->m_fov) * 0.5f);

	m_vertices.clear();
	for (size_t i = 0; i < 2; ++i) {
		float halfHeight = z_pos[i] * tanHalfFov;   // grows with distance
		float halfWidth = halfHeight * aspect;
		glm::vec3 center = position + direction * z_pos[i];
		glm::vec3 up = upVec * halfHeight;
		glm::vec3 right = rightVec * halfWidth;

		m_vertices.emplace_back(center + up + right);
		m_vertices.emplace_back(center + up - right);
		m_vertices.emplace_back(center - up + right);
		m_vertices.emplace_back(center - up - right);
	}

	const int faces[6][3] = {
		{0,1,2}, {4,5,6},
		{0,2,4}, {1,3,5},
		{0,1,4}, {2,3,6}
	};
	glm::vec3 inside = position + direction * (z_pos[0] + z_pos[1]) * 0.5f;

	m_planes.clear();
	for (const auto& face : faces) {
		glm::vec3 vertex = m_vertices[face[0]];
		glm::vec3 normal = glm::normalize(glm::cross(m_vertices[face[1]] - vertex, m_vertices[face[2]] - vertex));
		glm::vec4 plane(normal, -glm::dot(normal, vertex));

		if (glm::dot(plane, glm::vec4(inside, 1.f)) < 0.f) plane = -plane;
		m_planes.emplace_back(plane);
	}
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

Engine::VertexSideOfPlane Engine::FrustrumCulling::SideOfPlane(const glm::vec4& plane, const glm::vec3& vertex)
{
	float d = glm::dot(glm::vec3(plane), vertex) + plane.w;

	if (d < 0) return VertexSideOfPlane::OUTSIDE;
	return VertexSideOfPlane::INSIDE;
}

void Engine::FrustrumCulling::RenderDebug() {
	UpdateFrustrum();
	if(App::GetInstance().render->GetCullingCamera() == m_camera) App::GetInstance().render->GetDebugDraw()->AddFrustrum(m_vertices);
}