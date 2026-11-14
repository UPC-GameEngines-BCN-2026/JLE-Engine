#version 460 core

in vec3 vertexColor;
in vec2 TexCoord;

uniform float isOutline;
uniform sampler2D tex;

out vec4 FragColor;

void main()
{
   vec4 texColor = texture(tex, TexCoord);
   if (texColor.a < 0.5) {
        discard;
   }
    FragColor = vec4(vertexColor, 1.0) * texColor;
    FragColor.rgb += vec3(isOutline, isOutline, isOutline);
}