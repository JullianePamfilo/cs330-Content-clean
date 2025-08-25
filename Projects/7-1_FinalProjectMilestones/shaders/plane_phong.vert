#version 330 core
// I wrote this to light your plane with classic Phong (per-fragment) lighting.
// Inputs from your plane's VBO layout: position, normal, texcoord.
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTex;

uniform mat4 uModel;         // model matrix for the plane
uniform mat4 uView;          // camera view
uniform mat4 uProj;          // camera projection
uniform mat3 uNormalMatrix;  // inverse-transpose of mat3(uModel) – keeps normals correct after non-uniform scale

out VS_OUT {
    vec3 FragPos;   // world-space position (so I can compute light vectors in world space)
    vec3 Normal;    // world-space normal
    vec2 Tex;       // pass-through UVs
} vs_out;

void main() {
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    vs_out.FragPos = worldPos.xyz;
    // I normalize here to be safe. The normal matrix handles non-uniform scaling.
    vs_out.Normal = normalize(uNormalMatrix * aNormal);
    vs_out.Tex = aTex;
    gl_Position = uProj * uView * worldPos;
}
