#pragma once

#include <string>
#include <glad/glad.h>

#include "../Resource.h"

class Texture : public Resource {
public:
    Texture(const std::string& fileName);
    ~Texture();

    void Bind(GLenum textureUnit) const;

    std::string m_fileName;
    GLuint m_textureObj = 0;
    size_t m_byteSize;
};