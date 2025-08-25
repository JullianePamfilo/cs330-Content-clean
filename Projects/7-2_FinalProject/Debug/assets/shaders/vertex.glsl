#version 330 core

layout (location = 0) in vec3 aPos;       // matches VAO: position
layout (location = 1) in vec3 aNormal;    // matches VAO: normal
layout (location = 2) in vec2 aTexCoord;  // matches VAO: uv

out VS_OUT {
    vec3 FragPos;
    vec3 Normal;
    vec2 TexCoord;
} vs_out;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProj;
uniform mat3 uNormalMatrix;

void main() {
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    vs_out.FragPos  = worldPos.xyz;
    vs_out.Normal   = normalize(uNormalMatrix * aNormal);
    vs_out.TexCoord = aTexCoord;

    // ↓↓↓ This is the line the linker is complaining about if missing.
    gl_Position = uProj * uView * worldPos;
}
