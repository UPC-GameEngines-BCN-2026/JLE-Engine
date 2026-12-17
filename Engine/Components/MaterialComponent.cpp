#include "MaterialComponent.h"
#include "../../Editor/Log.h"
#include <filesystem>
#include "../Modules/ResourceManager.h"

MaterialComponent::MaterialComponent()
{
	m_type = ComponentType::MATERIAL;
	m_shaderProgram = App::GetInstance().shaderManager->GetDefaultShaderProgram();
}

MaterialComponent::MaterialComponent(GameObject* owner)
{
	this->m_owner = owner;
	m_type = ComponentType::MATERIAL;
	m_shaderProgram = App::GetInstance().shaderManager->GetDefaultShaderProgram();
}

void MaterialComponent::CleanUp() {
	if (m_resourceManager && !m_textureUUID.empty()) {
		m_resourceManager->ReleaseResource(m_textureUUID);
	}

	m_textureUUID.clear();
	m_resourceManager = nullptr;
	m_hasTexture = false;
	m_Texture = nullptr;

	if (m_id != 0) {
		glDeleteTextures(1, &m_id);
		m_id = 0;
	}
}

void MaterialComponent::SetTextureResource(Engine::ResourceManager* resourceManager, const std::string& uuid) {
	if (m_resourceManager == resourceManager && m_textureUUID == uuid && m_Texture != nullptr) {
		return;
	}
	CleanUp();

	// Release the previous resource, if there is one.
	if (m_resourceManager && !m_textureUUID.empty()) {
		m_resourceManager->ReleaseResource(m_textureUUID);
	}

	m_resourceManager = resourceManager;
	m_textureUUID = uuid;
	m_Texture = nullptr;

	if (m_resourceManager && !m_textureUUID.empty()) {
		m_Texture = static_cast<Texture*>(m_resourceManager->RequestResource(m_textureUUID));
	}

	m_hasTexture = (m_Texture != nullptr);
}

void MaterialComponent::CreateDefaultTexture() {
	GLubyte white[4] = { 255, 255, 255, 255 };

	m_width = 1;
	m_height = 1;

	glGenTextures(1, &m_id);
	glBindTexture(GL_TEXTURE_2D, m_id);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glBindTexture(GL_TEXTURE_2D, 0);
}
