#pragma once

#include <iostream>
#include <vector>
#include <glad/glad.h>
#include <filesystem>

enum class ShaderType {
	VERTEX = 0,
	FRAG
};

struct ShaderObject {
	GLenum type;
	GLuint shader;
	std::string shaderPath;

	ShaderObject(GLenum& type, GLuint& shader, std::string& shaderPath) {
		this->type = type;
		this->shader = shader;
		this->shaderPath = shaderPath;
	}
};

struct ShaderProgram {
	std::string name;
	GLuint program;
	std::vector<ShaderObject> shaders;

	ShaderProgram() {}

	ShaderProgram(const std::string& name, const GLuint& program, const std::vector<ShaderObject>& shaders) {
		this->name = name;
		this->program = program;
		this->shaders = shaders;
	}
};

class ShaderManager {
public:
	ShaderManager() {}
	~ShaderManager() {}

	void Init();

	const ShaderProgram GetCurrentProgram() { return currentProgram; }

private:
	void InitShaderPrograms();

	ShaderObject CreateShaderObject(GLenum shaderType, const std::string& shaderPath);
	void CreateShaderProgram(ShaderProgram& shaderProgram);

	bool AttachBinaryProgram(GLuint& program, const std::string& binaryFilePath);

	void SaveBinaryProgram(GLuint& program, const std::string& fileName);

	std::string GetShaderSource(const std::string& fileName);

private:
	std::vector<ShaderProgram*> shaderPrograms;

	ShaderProgram currentProgram;

	std::string shadersPath = "Data/ShadersData/";
};