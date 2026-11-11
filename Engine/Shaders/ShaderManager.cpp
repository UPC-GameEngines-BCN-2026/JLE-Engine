#pragma once

#include "ShaderManager.h"
#include "../../Editor/Log.h"
#include <filesystem>
#include <fstream>
#include <sstream>

void ShaderManager::Init()
{
	std::string name = "default"; //Important: this will be used for files (creating and getting)
	GLuint program;
	ShaderProgram default(name, program, { CreateShaderObject(GL_VERTEX_SHADER, "vertexShaderSource.vert"), CreateShaderObject(GL_FRAGMENT_SHADER, "fragShaderSource.frag")});
	shaderPrograms.emplace_back(&default);
	
	InitShaderPrograms();
	currentProgram = default;
}

void ShaderManager::InitShaderPrograms()
{
	for (ShaderProgram* shaderProgram : shaderPrograms) {
		CreateShaderProgram(*shaderProgram);
	}
}

ShaderObject ShaderManager::CreateShaderObject(GLenum shaderType, const std::string& shaderFileName)
{
	std::string codePath = shadersPath + "ShadersCode/" + shaderFileName;
	std::filesystem::path shaderPath = codePath.c_str();

	std::string shaderSourceStr = GetShaderSource(shaderFileName);
	const char* shaderSource = shaderSourceStr.c_str();

	GLuint shader = glCreateShader(shaderType);
	glShaderSource(shader, 1, &shaderSource, NULL);
	glCompileShader(shader);

	GLint success;
	GLchar infoLog[1024];
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	if (success == 0)
	{
		glGetShaderInfoLog(shader, 1024, NULL, infoLog);
		LOG(std::string("Shader compilation error: ") + infoLog);
		glDeleteShader(shader);
	}

	ShaderObject shaderObject = ShaderObject(shaderType, shader, codePath);
	return shaderObject;
}

void ShaderManager::CreateShaderProgram(ShaderProgram& shaderProgram)
{
	shaderProgram.program = glCreateProgram();

	if (AttachBinaryProgram(shaderProgram.program, shaderProgram.name.c_str())) return;
	
	if (shaderProgram.shaders.empty()) {
		LOG("ShaderObject: no active shaders to create a shader program.");
		return;
	}
	
	for (const auto& shader : shaderProgram.shaders) {
		glAttachShader(shaderProgram.program, shader.shader);
	}
	glLinkProgram(shaderProgram.program);

	char infoLog[512];
	GLint success;
	glGetProgramiv(shaderProgram.program, GL_LINK_STATUS, &success);
	if (!success) {
		glGetProgramInfoLog(shaderProgram.program, 512, NULL, infoLog);
		LOG("Shader link error: %s", infoLog);
		return;
	}

	SaveBinaryProgram(shaderProgram.program, shaderProgram.name);
}

bool ShaderManager::AttachBinaryProgram(GLuint& program, const std::string& binaryFile)
{
	//check if binary already exists, if true: assign the binary to it. if false: create the shader object and its binary
	std::string binaryPath = shadersPath + "ProgramBinaries/" + binaryFile;
	std::filesystem::path path = binaryPath.c_str();

	std::ifstream binaryCode(path);
	if (binaryCode.is_open()) {
		std::string binary;
		binaryCode >> binary;
		void* binaryCode = binary.data();
		///TODO: find the binaryFormat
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
	void* binaryShader = nullptr;
	//glGetProgramBinary(program, binarySize, &binaryLength, &binaryFormat, binaryShader);
	
	std::string binaryPath = shadersPath + "ShadersBinaries/" + fileName;
	std::ofstream binaryFile(binaryPath);
	if (!binaryFile.is_open()) {
		LOG("Binary file could not be saved with path: %s", binaryPath.c_str());
		return;
	}
	binaryFile.write((const char*)binaryShader, binarySize);
	binaryFile.close();
}

std::string ShaderManager::GetShaderSource(const std::string& fileName)
{
	std::string sourcePath = shadersPath + "ShadersCode/" + fileName;
	std::filesystem::path path = sourcePath.c_str();

	std::ifstream shaderCode(path);
	if (!shaderCode.is_open()) {
		LOG("Couldn't open the shader file with path: %s", sourcePath.c_str());
		return std::string("null");
	}

	std::stringstream shaderSource;
	shaderSource << shaderCode.rdbuf();
	return shaderSource.str();
}