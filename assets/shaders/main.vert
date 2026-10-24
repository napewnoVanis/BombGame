#version 330 core

layout(location = 0) in vec4 vertex;
layout(location = 1) in vec4 normal;
layout(location = 2) in vec2 texCoord;
layout(location = 3) in vec4 tangent;
layout(location = 4) in vec4 instanceM0;
layout(location = 5) in vec4 instanceM1;
layout(location = 6) in vec4 instanceM2;
layout(location = 7) in vec4 instanceM3;

uniform mat4 P;
uniform mat4 V;
uniform mat4 M;

uniform int useInstancing;

out VS_OUT {
    vec3 worldPosition;
    vec3 normal;
    vec3 tangent;
    vec2 texCoord;
} vs_out;

void main()
{
    mat4 finalM = M;

    if (useInstancing == 1)
    {
        finalM = mat4(instanceM0, instanceM1, instanceM2, instanceM3);
    }

    vec4 worldPosition = finalM * vertex;
    mat3 normalMatrix = mat3(transpose(inverse(finalM)));

    vs_out.worldPosition = worldPosition.xyz;
    vs_out.normal = normalize(normalMatrix * normal.xyz);
    vs_out.tangent = normalize(normalMatrix * tangent.xyz);
    vs_out.texCoord = texCoord;

    gl_Position = P * V * worldPosition;
}
