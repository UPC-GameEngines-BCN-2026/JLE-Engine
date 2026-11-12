#pragma once
#include "../Component.h"
#include <glad/glad.h>
#include "IL/il.h"
#include "../Texture.h"
#include <vector>
#include "../Modules/ShaderManager.h"

class MaterialComponent : public Component {
public:
	MaterialComponent();
	MaterialComponent(GameObject* owner);
	~MaterialComponent() {}

	void Enable() { active = true; }
	void Update() {}
	void Disable() { active = false; }

	void CleanUp() override;

	const ShaderProgram& GetShaderProgram() { return shaderProgram; }
	void UpdateShaderProgram(const ShaderProgram& shaderProgram) { this->shaderProgram = shaderProgram; }

public:
	ILint width = 1;
	ILint height = 1;
	GLuint id = 0;

	bool changeToCheckers = false;
	bool checkersTexture = false;
	bool hasTexture = false;
	std::vector<Texture*>  m_Textures;

private:
	void CreateDefaultTexture();

	ShaderProgram shaderProgram;
};