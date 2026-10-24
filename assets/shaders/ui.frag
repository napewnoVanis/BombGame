#version 330 core

in vec2 fragmentUv;

uniform sampler2D tex;
uniform vec4 color;
uniform bool useTexture;

out vec4 pixelColor;

void main()
{
    vec4 textureColor = useTexture ? texture(tex, fragmentUv) : vec4(1.0);
    pixelColor = textureColor * color;

    if (pixelColor.a <= 0.01)
    {
        discard;
    }
}
