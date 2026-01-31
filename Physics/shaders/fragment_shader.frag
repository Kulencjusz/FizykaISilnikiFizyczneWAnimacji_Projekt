#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D uTexture;
uniform float uUseTexture;

void main()
{
    if (uUseTexture > 0.5)
        FragColor = texture(uTexture, TexCoord);
    else
        FragColor = vec4(1.0, 0.0, 0.0, 1.0);
}
