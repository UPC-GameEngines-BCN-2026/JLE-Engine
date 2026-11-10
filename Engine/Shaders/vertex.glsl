#version 460 core
layout (location = 0) in vec3 inPos;
layout (location = 1) in vec3 inColor;
layout (location = 2) in vec2 inTexCoord;
out vec3 vertexColor;
out vec2 TexCoord;
uniform mat4 modelViewProj;
void main()
{
    gl_Position = modelViewProj * vec4(inPos, 1.0);
    vertexColor = inColor;
    TexCoord = inTexCoord;
}