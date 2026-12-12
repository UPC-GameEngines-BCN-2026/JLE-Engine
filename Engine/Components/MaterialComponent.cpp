#include "MaterialComponent.h"
#include "../../Editor/Log.h"
#include <filesystem>

#define SAFE_DELETE(p) if (p) { delete p; p = NULL; }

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
	SAFE_DELETE(m_Texture);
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
