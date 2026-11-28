#version 460 core

in vec2 TexCoord;

uniform float isOutline;
uniform sampler2D tex;

uniform bool uDebugDraw;
uniform vec3 uDebugColor;

out vec4 FragColor;

void main()
{
	if(uDebugDraw) {
		FragColor = vec4(uDebugColor, 1.0);
		return;
	}
   FragColor = texture(tex, TexCoord) + vec4(isOutline, isOutline, isOutline, isOutline);
}