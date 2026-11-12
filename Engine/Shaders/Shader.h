#pragma once

#include "../Modules/ShaderManager.h"

class Shader {
public:
	Shader(std::vector<ShaderType> shaders);
	~Shader() {};

	void CreateShaderObject(ShaderType type);

	void GetShaderObject(ShaderType type, const char* shader);
	void SetShaderObject(ShaderType type, const char* shader);

private:
	
};