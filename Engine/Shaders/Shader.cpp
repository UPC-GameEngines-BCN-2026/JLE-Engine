#include "Shader.h"

#include "../../Editor/LOG.h"
#include <fstream>

Shader::Shader(std::vector<ShaderType> shaders)
{
	for (const auto& shaderType : shaders) {
		CreateShaderObject(shaderType);
	}
}

void Shader::CreateShaderObject(ShaderType type) {
	/*auto it = std::find(activeShaders.begin(), activeShaders.end(), type);
	if (it != activeShaders.end()) {
		LOG("ShaderObject already exists.");
		return;
	}

	GLuint shader;
	ShaderManager::CreateShaderObject(type, shader);

	activeShaders.emplace_back(ShaderData(type, shader));*/
}

void Shader::GetShaderObject(ShaderType type, const char* shader)
{
	/*switch (type) {
	case ShaderType::VERTEX:
		shader = vertexShader;
		break;
	
	case ShaderType::FRAG:
		shader = fragShader;
		break;
	}

	shader = nullptr;
	LOG("ShaderObject: ShaderType not found in GetShader()");*/
}

void Shader::SetShaderObject(ShaderType type, const char* shader)
{
	/*switch (type) {
	case ShaderType::VERTEX:
		vertexShader = shader;
		break;

	case ShaderType::FRAG:
		fragShader = shader;
		break;
	}

	shader = nullptr;
	LOG("ShaderObject: ShaderType not found in SetShader()");*/
}