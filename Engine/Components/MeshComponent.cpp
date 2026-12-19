#include "MeshComponent.h"
#include <iostream>
#include "../Modules/ResourceManager.h"

 MeshComponent::MeshComponent(GameObject* owner) {
	 this->m_owner = owner;
	 m_type = ComponentType::MESH;
 }

void MeshComponent::Update() {

}

void MeshComponent::CleanUp() {
	if (m_resourceManager && !m_meshUUID.empty()) {
		m_resourceManager->ReleaseResource(m_meshUUID);
	}
	m_mesh = nullptr;
	m_meshUUID.clear();
	m_resourceManager = nullptr;
	m_index = 0;
}

void MeshComponent::SetData(const MeshComponent& meshComponent) {
	if (meshComponent.m_resourceManager && !meshComponent.m_meshUUID.empty()) {
		SetMeshResource(meshComponent.m_resourceManager, meshComponent.m_meshUUID);
	}

	m_index = meshComponent.m_index;
}

glm::vec3 MeshComponent::GetCenter()
{
	if (!m_mesh) return {0,0,0};

	glm::vec3 minP(1e10);
	glm::vec3 maxP(-1e10);
	for (const auto& v : m_mesh->m_Positions) {
		minP = glm::min(minP, v);
		maxP = glm::max(maxP, v);
	}
	return (minP + maxP) * 0.5f;
}

void MeshComponent::SetMeshResource(Engine::ResourceManager* resourceManager, const std::string& uuid) {
	if (m_resourceManager == resourceManager &&	m_meshUUID == uuid && m_mesh != nullptr) {
		return;
	}
	CleanUp();
    // Release the previous resource, if there is one.
    if (m_resourceManager && !m_meshUUID.empty()) {
        m_resourceManager->ReleaseResource(m_meshUUID);
    }

    m_resourceManager = resourceManager;
    m_meshUUID = uuid;
    m_mesh = nullptr;

    if (m_resourceManager && !m_meshUUID.empty()) {
		m_mesh = static_cast<Mesh*>(m_resourceManager->RequestResource(m_meshUUID));
		if (m_mesh != nullptr) {
			m_index = m_mesh->m_Indices.size();
		}
		else {
			m_index = 0;
		}
    }
}