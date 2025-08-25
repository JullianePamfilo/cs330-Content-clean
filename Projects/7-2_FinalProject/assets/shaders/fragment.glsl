#version 330 core
in vec3 vPos;
in vec3 vNormal;
in vec2 vUV;

out vec4 FragColor;

struct Material {
    vec3  ambient;
    vec3  diffuse;
    vec3  specular;
    vec3  emissive;   // new: soft glow for the lamp shade
    float shininess;
    bool  useTexture;
};

struct DirLight {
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

uniform Material   uMat;
uniform DirLight   uDirLight;
uniform PointLight uPointLight;
uniform sampler2D  uDiffuseMap;
uniform bool       uUsePointLight;
uniform vec3       uViewPos;

vec3 calcDir(DirLight L, vec3 N, vec3 V, vec3 baseColor)
{
    vec3 Ldir = normalize(-L.direction);
    float diff = max(dot(N, Ldir), 0.0);
    vec3 R = reflect(-Ldir, N);
    float spec = pow(max(dot(V, R), 0.0), uMat.shininess);

    return L.ambient * baseColor +
           L.diffuse * diff * baseColor +
           L.specular * spec * uMat.specular;
}

vec3 calcPoint(PointLight L, vec3 N, vec3 V, vec3 P, vec3 baseColor)
{
    vec3 Ldir = normalize(L.position - P);
    float diff = max(dot(N, Ldir), 0.0);
    vec3 R = reflect(-Ldir, N);
    float spec = pow(max(dot(V, R), 0.0), uMat.shininess);

    float d  = length(L.position - P);
    float att = 1.0 / (L.constant + L.linear*d + L.quadratic*d*d);

    vec3 ambient  = L.ambient  * baseColor;
    vec3 diffuse  = L.diffuse  * diff * baseColor;
    vec3 specular = L.specular * spec * uMat.specular;

    return (ambient + diffuse + specular) * att;
}

void main()
{
    vec3 N = normalize(vNormal);
    vec3 V = normalize(uViewPos - vPos);
    vec3 baseColor = uMat.useTexture ? texture(uDiffuseMap, vUV).rgb : uMat.diffuse;

    vec3 col = calcDir(uDirLight, N, V, baseColor);
    if (uUsePointLight)
        col += calcPoint(uPointLight, N, V, vPos, baseColor);

    col += uMat.emissive; // glow if we asked for it
    FragColor = vec4(col, 1.0);
}
