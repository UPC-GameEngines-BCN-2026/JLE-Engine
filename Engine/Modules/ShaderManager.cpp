#pragma once

#include "../Modules/ShaderManager.h"
#include "../../Editor/Log.h"
#include <filesystem>
#include <fstream>
#include <sstream>

bool Engine::ShaderManager::Awake()
{
	return true;
}

bool Engine::ShaderManager::Start() {
	std::string name = "default"; //Important: this will be used for files (creating and getting)
	GLuint program;
	m_defaultShaderProgram = ShaderProgram(name, program, { CreateShaderObject(GL_VERTEX_SHADER, "vertexShaderSource.vert"), CreateShaderObject(GL_FRAGMENT_SHADER, "fragShaderSource.frag") });
	m_shaderPrograms.emplace_back(&m_defaultShaderProgram);

	InitShaderPrograms();
	m_currentProgram = m_defaultShaderProgram;
	return true;
}

void Engine::ShaderManager::InitShaderPrograms()
{
	for (ShaderProgram* shaderProgram : m_shaderPrograms) {
		CreateShaderProgram(*shaderProgram);
	}
}

ShaderObject Engine::ShaderManager::CreateShaderObject(GLenum shaderType, const std::string& shaderFileName)
{
	std::string codePath = m_shadersPath + "ShadersCode/" + shaderFileName;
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

void Engine::ShaderManager::CreateShaderProgram(ShaderProgram& shaderProgram)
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

	LOG("Shaders compiled and shader program created.");
	SaveBinaryProgram(shaderProgram.program, shaderProgram.name);
}

bool Engine::ShaderManager::AttachBinaryProgram(GLuint& program, const std::string& binaryFilePath)
{
	std::string binaryPath = m_shadersPath + "ProgramBinaries/" + binaryFilePath;
	std::filesystem::path path = binaryPath.c_str();

	std::ifstream binaryFile(path, std::ios::binary);
	if (binaryFile.is_open()) {
		std::streamsize fileSize = std::filesystem::file_size(path);

		GLenum binaryFormat;
		binaryFile.read(reinterpret_cast<char*>(&binaryFormat), sizeof(binaryFormat));

		std::vector<char> binary;
		binary.resize(fileSize - sizeof(binaryFormat));
		binaryFile.read(binary.data(), binary.size());

		glProgramBinary(program, binaryFormat, binary.data(), binary.size());

		GLint success = 0;
		glGetProgramiv(program, GL_LINK_STATUS, &success);
		if (!success) {
			return false;
		}

		LOG("Loaded saved binary program");
		return true;
	}
	
	return false;
}

void Engine::ShaderManager::SaveBinaryProgram(GLuint& program, const std::string& fileName)
{
	GLsizei binarySize;
	glGetProgramiv(program, GL_PROGRAM_BINARY_LENGTH, &binarySize);
	if (binarySize == 0) {
		LOG("Could not save binary program: '%s'", fileName);
	}

	GLenum binaryFormat;
	GLsizei binaryLength;

	std::vector<char> binaryShader(binarySize);
	glGetProgramBinary(program, binarySize, &binaryLength, &binaryFormat, binaryShader.data());
	
	std::string binaryPath = m_shadersPath + "ProgramBinaries/" + fileName;
	std::ofstream binaryFile(binaryPath, std::ios::binary);
	if (!binaryFile.is_open()) {
		LOG("Binary file could not be saved with path: %s", binaryPath.c_str());
		return;
	}
	binaryFile.write(reinterpret_cast<const char*>(&binaryFormat), sizeof(binaryFormat));
	binaryFile.write(binaryShader.data(), binarySize);
	binaryFile.close();
}

std::string Engine::ShaderManager::GetShaderSource(const std::string& fileName)
{
	std::string sourcePath = m_shadersPath + "ShadersCode/" + fileName;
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