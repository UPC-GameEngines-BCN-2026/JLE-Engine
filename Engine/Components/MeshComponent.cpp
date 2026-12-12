#include "MeshComponent.h"
#include <iostream>

 MeshComponent::MeshComponent(GameObject* owner) {
	 this->m_owner = owner;
	 m_type = ComponentType::MESH;
 }

void MeshComponent::Update() {

}

void MeshComponent::SetData(const MeshComponent& meshComponent) {
	m_mesh.m_VAO = meshComponent.m_mesh.m_VAO;
	m_mesh.m_VBO = meshComponent.m_mesh.m_VBO;
	m_mesh.m_EBO = meshComponent.m_mesh.m_EBO;
	m_index = meshComponent.m_index;
}

glm::vec3 MeshComponent::GetCenter()
{
	glm::vec3 minP(1e10);
	glm::vec3 maxP(-1e10);
	for (const auto& v : m_mesh.m_Positions) {
		minP = glm::min(minP, v);
		maxP = glm::max(maxP, v);
	}
	return (minP + maxP) * 0.5f;
}