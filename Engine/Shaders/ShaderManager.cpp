#pragma once

#include "ShaderManager.h"
#include "../../Editor/Log.h"
#include <filesystem>
#include <fstream>

void ShaderManager::CreateShaderObject(GLenum& shaderType, const std::string& shaderFileName)
{
	//TODO: check if binary already exists, if true: assign the binary to it. if false: create the shader object and its binary
	std::string binaryPath = shadersPath + "/ShadersBinaries/" + shaderFileName;
	std::filesystem::path path = binaryPath.c_str();

	GLuint program = glCreateProgram();
	if(AttachBinaryProgram(program, binaryPath)) return;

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

	activeShaders.emplace_back(ShaderObject(shaderType, shader, codePath));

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

	
}

void ShaderManager::CreateShaderProgram(GLuint& program) //TODO: add the paths to the shaderSources to attach them.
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

bool ShaderManager::AttachBinaryProgram(GLuint& program,const std::filesystem::path& path)
{
	std::ifstream binaryCode(path);
	if (binaryCode.is_open()) {
		std::string binary;
		binaryCode >> binary;
		void* binaryCode = binary.data();

		glProgramBinary(program, GLenum(), binaryCode, binary.size());
		return true;
	}
	else {
		return false;
	}
}

void ShaderManager::SaveBinaryProgram(GLuint& program, const std::string& fileName)
{
	GLsizei binarySize;
	glGetProgramiv(program, GL_PROGRAM_BINARY_LENGTH, &binarySize);
	GLenum binaryFormat;
	GLsizei binaryLength;
	void* binaryShader;
	glGetProgramBinary(program, binarySize, &binaryLength, &binaryFormat, binaryShader);
	
	//fstream to Data
	std::string binaryPath = shadersPath + "ShadersBinaries/" + fileName;
	std::ofstream binaryFile(binaryPath);
	if (!binaryFile.is_open()) {
		LOG("Binary file could not be saved as path: %s", binaryPath.c_str());
		return;
	}
	binaryFile.write((const char*)binaryShader, binarySize);
	binaryFile.close();
}