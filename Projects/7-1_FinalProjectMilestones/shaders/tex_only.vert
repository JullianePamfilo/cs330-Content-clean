#version 330 core
// Minimal pass-through for textured objects where I don't want lighting complexity.
// If your VAOs also provide normals at location=1, that's fine; I just ignore them here.
layout (location = 0) in vec3 aPos;
layout (location = 2) in vec2 aTex;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProj;

out vec2 Tex;

void main() {
    Tex = aTex;
    gl_Position = uProj * uView * uModel * vec4(aPos, 1.0);
}
