#pragma once

#include <iostream>
#include <vector>
#include <glad/glad.h>
#include <filesystem>

enum class ShaderType {
	VERTEX = 0,
	FRAG
};

struct ShaderPrograms {
	static GLuint default;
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

class ShaderManager {
public:
	ShaderManager() {}
	~ShaderManager() {}

	void CreateShaderObject(GLenum& shaderType, const std::string& shaderPath);
	void CreateShaderProgram(GLuint& program);

private:
	/*void GetVertexShader(const char* vertexShader);
	void GetFragShader(const char* fragShader);*/

	bool AttachBinaryProgram(GLuint& program, const std::filesystem::path& path);

	void SaveBinaryProgram(GLuint& program, const std::string& fileName);

private:
	GLuint shaderProgram; //TODO: make the process affect every ShaderProgram

	std::vector<ShaderObject> activeShaders;

	const char* vertexShader;
	const char* fragShader;

	std::string shadersPath = "../../Data/ShadersData/";
};