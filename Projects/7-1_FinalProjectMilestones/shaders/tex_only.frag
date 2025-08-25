#version 330 core
uniform sampler2D uTex;
uniform float uExposure; // I keep this to let you brighten/dim if needed (1.0 = neutral)

in vec2 Tex;
out vec4 FragColor;

void main() {
    vec3 albedo = texture(uTex, Tex).rgb;
    FragColor = vec4(albedo * uExposure, 1.0);
}
