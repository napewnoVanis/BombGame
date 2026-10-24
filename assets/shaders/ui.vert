#version 330 core

layout(location = 0) in vec2 vertexPosition;
layout(location = 1) in vec2 vertexUv;

uniform mat4 projection;

out vec2 fragmentUv;

void main()
{
    fragmentUv = vertexUv;
    gl_Position = projection * vec4(vertexPosition, 0.0, 1.0);
}
