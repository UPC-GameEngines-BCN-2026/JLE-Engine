#pragma once

#include <iostream>
#include <vector>
#include <glad/glad.h>

enum class ShaderType {
	VERTEX = 0,
	FRAG
};

struct ShaderObject {
	ShaderType type;
	GLuint shader;
	std::string shaderPath;

	ShaderObject(ShaderType& type, GLuint& shader, std::string& shaderPath) {
		this->type = type;
		this->shader = shader;
		this->shaderPath = shaderPath;
	}
};

class ShaderManager {
public:
	ShaderManager() {}
	~ShaderManager() {}

	void CreateShaderObject(ShaderType& type, const std::string& shaderPath);
	void CreateShaderProgram();

private:
	/*void GetVertexShader(const char* vertexShader);
	void GetFragShader(const char* fragShader);*/

private:
	GLuint shaderProgram;

	std::vector<ShaderObject> activeShaders;

	const char* vertexShader;
	const char* fragShader;

	std::string shadersPath = "../../Data/ShadersData/";
};