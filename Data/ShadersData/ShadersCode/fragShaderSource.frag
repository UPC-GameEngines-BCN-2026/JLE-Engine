#version 460 core

in vec2 TexCoord;

uniform float isOutline;
uniform sampler2D tex;

out vec4 FragColor;

void main()
{
   FragColor = texture(tex, TexCoord) + vec4(isOutline, isOutline, isOutline, isOutline);
}