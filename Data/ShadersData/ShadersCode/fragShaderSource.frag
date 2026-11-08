#version 460 core

in vec3 vertexColor;
in vec2 TexCoord;

uniform float isOutline;
uniform sampler2D tex;

out vec4 FragColor;

void main()
{
   FragColor = vec4(vertexColor, 1.0f) * texture(tex, TexCoord) + vec4(isOutline, isOutline, isOutline, isOutline);
}
\0