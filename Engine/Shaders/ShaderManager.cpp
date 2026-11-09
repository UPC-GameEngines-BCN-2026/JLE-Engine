#pragma once

#include "ShaderManager.h"
#include "../../Editor/Log.h"
#include <filesystem>
#include <fstream>

void ShaderManager::CreateShaderObject(ShaderType& type, const std::string& shaderFileName)
{
	//TODO: check if binary already exists, if true: assign the binary to it? if false: create the shader object and its binary
	std::string binaryPath = shadersPath + "/ShadersBinaries/" + shaderFileName;
	std::filesystem::path path = binaryPath.c_str();

	std::ifstream binaryCode(path);
	if (binaryCode.is_open()) {
		std::string binary;
		binaryCode >> binary;
		void* binaryCode = binary.data();

		GLuint program = glCreateProgram();
		
		glProgramBinary(program, GLenum(), binaryCode, binary.size());
		return;
	}

	const char* shaderSource = nullptr;

	std::string codePath = shadersPath + "/ShadersCode/ " + shaderFileName;
	std::filesystem::path shaderPath = codePath.c_str();

	std::ifstream shaderCode(shaderPath);
	if (shaderCode.is_open()) {
		std::string strShaderSource;
		shaderCode >> strShaderSource;
		shaderSource = strShaderSource.c_str();
	}
	else {
		LOG("Couldn't open the shader file with path: %s", shaderPath.c_str());
		return;
	}

	GLenum shaderType = -1;
	switch (type) {
	case ShaderType::VERTEX:
		shaderType = GL_VERTEX_SHADER;
		shaderSource = vertexShader;
		break;

	case ShaderType::FRAG:
		shaderType = GL_FRAGMENT_SHADER;
		shaderSource = fragShader;
		break;
	}

	if (shaderType == -1) {
		LOG("ShaderLoader: no ShaderType found for value %i", (int)shaderType);
		return;
	}

	GLuint shader = glCreateShader(shaderType);
	glShaderSource(shader, 1, &shaderSource, NULL);
	glCompileShader(shader);

	GLint success;
	GLchar infoLog[512];
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	if (success == 0)
	{
		glGetShaderInfoLog(shader, 512, NULL, infoLog);
		LOG("Shader compilation error: %s", infoLog);
		glDeleteShader(shader);
	}

	activeShaders.emplace_back(ShaderObject(type, shader, codePath));

	//create shader program
	if (activeShaders.empty()) {
		LOG("ShaderObject: no active shaders to create a shader program.");
		return;
	}

	//TODO :make it so it uses the binaries
	shaderProgram = glCreateProgram();
	for (const auto& shader : activeShaders) {
		glAttachShader(shaderProgram, shader.shader);
	}
	glLinkProgram(shaderProgram);

	char infoLog[512];
	GLint success;
	glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
	if (!success) {
		glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
		LOG("Shader link error: %s", infoLog);
	}

	//saving the binary
	GLsizei binarySize;
	glGetProgramiv(shaderProgram, GL_PROGRAM_BINARY_LENGTH, &binarySize);
	GLenum binaryFormat;
	GLsizei binaryLength;
	void* binaryShader;
	glGetProgramBinary(shaderProgram, binarySize, &binaryLength, &binaryFormat, binaryShader);
	//fstream to Data

	/*std::ofstream outFile("data.bin", std::ios::binary);
	outFile.write(reinterpret_cast<char*>(binaryShader, binaryShader * sizeof(int));
	outFile.close();*/
	//
}

void ShaderManager::CreateShaderProgram()
{
	if (activeShaders.empty()) {
		LOG("ShaderObject: no active shaders to create a shader program.");
		return;
	}

	//make it so it uses the binaries
	shaderProgram = glCreateProgram();
	for (const auto& shader : activeShaders) {
		glAttachShader(shaderProgram, shader.shader);
	}
	glLinkProgram(shaderProgram);

	char infoLog[512];
	GLint success;
	glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
	if (!success) {
		glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
		LOG("Shader link error: %s", infoLog);
	}
}