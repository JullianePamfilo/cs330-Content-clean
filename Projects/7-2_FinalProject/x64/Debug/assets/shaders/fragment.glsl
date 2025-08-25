#version 330 core

in VS_OUT {
    vec3 FragPos;
    vec3 Normal;
    vec2 TexCoord;
} fs_in;

out vec4 FragColor;

struct DirectionalLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};
struct PointLight {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
};
struct Material {
    vec3  ambient;
    vec3  diffuse;
    vec3  specular;
    float shininess;
    bool  useTexture;
};

uniform DirectionalLight uDirLight;
uniform PointLight       uPointLight;
uniform Material         uMat;
uniform sampler2D        uDiffuseMap;
uniform vec3             uViewPos;

vec3 CalcDirLight(DirectionalLight L, vec3 N, vec3 V, vec3 baseColor) {
    vec3 Ld  = normalize(-L.direction);
    float nd = max(dot(N, Ld), 0.0);
    vec3 R   = reflect(-Ld, N);
    float sp = pow(max(dot(V, R), 0.0), uMat.shininess);
    vec3 amb = L.ambient  * baseColor;
    vec3 dif = L.diffuse  * nd * baseColor;
    vec3 spe = L.specular * sp * uMat.specular;
    return amb + dif + spe;
}
vec3 CalcPointLight(PointLight L, vec3 N, vec3 P, vec3 V, vec3 baseColor) {
    vec3 Ld  = normalize(L.position - P);
    float nd = max(dot(N, Ld), 0.0);
    vec3 R   = reflect(-Ld, N);
    float sp = pow(max(dot(V, R), 0.0), uMat.shininess);
    float d  = length(L.position - P);
    float att = 1.0 / (L.constant + L.linear*d + L.quadratic*d*d);
    vec3 amb = L.ambient  * baseColor;
    vec3 dif = L.diffuse  * nd * baseColor;
    vec3 spe = L.specular * sp * uMat.specular;
    return (amb + dif + spe) * att;
}

void main() {
    vec3 N = normalize(fs_in.Normal);
    vec3 V = normalize(uViewPos - fs_in.FragPos);
    vec3 base = uMat.useTexture ? texture(uDiffuseMap, fs_in.TexCoord).rgb
                                : uMat.diffuse;
    vec3 color = vec3(0.0);
    color += CalcDirLight(uDirLight, N, V, base);
    color += CalcPointLight(uPointLight, N, fs_in.FragPos, V, base);
    FragColor = vec4(color, 1.0);
}
