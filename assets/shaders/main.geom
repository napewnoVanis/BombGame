#version 330 core

layout(triangles) in;
layout(triangle_strip, max_vertices = 3) out;

in VS_OUT {
    vec3 worldPosition;
    vec3 normal;
    vec3 tangent;
    vec2 texCoord;
} gs_in[];

out GS_OUT {
    vec3 worldPosition;
    vec3 normal;
    vec3 tangent;
    vec2 texCoord;
} gs_out;

void main()
{
    for (int i = 0; i < 3; i++) {
        gs_out.worldPosition = gs_in[i].worldPosition;
        gs_out.normal = gs_in[i].normal;
        gs_out.tangent = gs_in[i].tangent;
        gs_out.texCoord = gs_in[i].texCoord;

        gl_Position = gl_in[i].gl_Position;
        EmitVertex();
    }

    EndPrimitive();
}