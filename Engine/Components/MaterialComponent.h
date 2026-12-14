#pragma once
#include "../Component.h"
#include <glad/glad.h>
#include "IL/il.h"
#include "../Resources/Texture.h"
#include <vector>
#include "../Modules/ShaderManager.h"

class MaterialComponent : public Component {
public:
	MaterialComponent();
	MaterialComponent(GameObject* owner);
	~MaterialComponent() {}

	void Enable() { m_active = true; }
	void Update() {}
	void Disable() { m_active = false; }

	void CleanUp() override;

	const ShaderProgram& GetShaderProgram() { return m_shaderProgram; }
	void UpdateShaderProgram(const ShaderProgram& shaderProgram) { this->m_shaderProgram = shaderProgram; }

public:
	ILint m_width = 1;
	ILint m_height = 1;
	GLuint m_id = 0;

	bool m_changeToCheckers = false;
	bool m_checkersTexture = false;
	bool m_hasTexture = false;
	Texture* m_Texture = nullptr;

private:
	void CreateDefaultTexture();

	ShaderProgram m_shaderProgram;
};