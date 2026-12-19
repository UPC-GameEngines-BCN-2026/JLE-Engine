#pragma once
#include "../Component.h"
#include <glad/glad.h>
#include "IL/il.h"
#include "../Resources/Texture.h"
#include <vector>
#include "../Modules/ShaderManager.h"

namespace Engine {
	class ResourceManager;
}

class MaterialComponent : public Component {
public:
	MaterialComponent();
	MaterialComponent(GameObject* owner);
	~MaterialComponent() override;

	void Enable() { m_active = true; }
	void Update() {}
	void Disable() { m_active = false; }

	void CleanUp() override;
	void SetTextureResource(Engine::ResourceManager* resourceManager, const std::string& uuid);

	const ShaderProgram& GetShaderProgram() { return m_shaderProgram; }
	void UpdateShaderProgram(const ShaderProgram& shaderProgram) { this->m_shaderProgram = shaderProgram; }

public:
	ILint m_width = 1;
	ILint m_height = 1;
	GLuint m_id = 0;

	bool m_changeToCheckers = false;
	bool m_checkersTexture = false;
	bool m_hasTexture = false;

	std::string m_textureUUID;
	Texture* m_Texture = nullptr;
	bool m_ownsTexture = false;

private:
	void CreateDefaultTexture();

	Engine::ResourceManager* m_resourceManager = nullptr;
	ShaderProgram m_shaderProgram;
};