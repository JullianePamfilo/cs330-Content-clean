#version 330 core
// I keep this clean and readable: a directional light as a "sun" plus an optional point light as a fill.
// Textured Phong shading so your plane shows specular highlights and doesn't fall into black shadows.

struct DirLight {
    vec3 direction; // direction *toward* the scene (i.e., from light to scene is -direction)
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

uniform DirLight dirLight;
uniform PointLight pointLight;
uniform bool uUsePointLight; // I flip this on if you want a second light
uniform vec3 uViewPos;       // camera position for specular highlights
uniform sampler2D uTex;      // plane's texture
uniform float uShininess;    // e.g., 32.0 for a moderately shiny floor
uniform float uSpecStrength; // general specular intensity multiplier

in VS_OUT {
    vec3 FragPos;
    vec3 Normal;
    vec2 Tex;
} fs_in;

out vec4 FragColor;

vec3 CalcDir(DirLight L, vec3 N, vec3 V, vec3 albedo) {
    vec3 Ldir = normalize(-L.direction);          // light arrives along -direction
    float diff = max(dot(N, Ldir), 0.0);
    vec3 R = reflect(-Ldir, N);
    float spec = pow(max(dot(V, R), 0.0), uShininess) * uSpecStrength;
    vec3 ambient  = L.ambient  * albedo;
    vec3 diffuse  = L.diffuse  * diff * albedo;
    vec3 specular = L.specular * spec;
    return ambient + diffuse + specular;
}

vec3 CalcPoint(PointLight L, vec3 N, vec3 P, vec3 V, vec3 albedo) {
    vec3 Ldir = normalize(L.position - P);
    float diff = max(dot(N, Ldir), 0.0);
    vec3 R = reflect(-Ldir, N);
    float spec = pow(max(dot(V, R), 0.0), uShininess) * uSpecStrength;

    // Standard attenuation so the light doesn't nuke the whole scene
    float dist = length(L.position - P);
    float atten = 1.0 / (L.constant + L.linear * dist + L.quadratic * dist * dist);

    vec3 ambient  = L.ambient  * albedo;
    vec3 diffuse  = L.diffuse  * diff * albedo;
    vec3 specular = L.specular * spec;

    return (ambient + diffuse + specular) * atten;
}

void main() {
    vec3 albedo = texture(uTex, fs_in.Tex).rgb;
    vec3 N = normalize(fs_in.Normal);
    vec3 V = normalize(uViewPos - fs_in.FragPos);

    // Start with a gentle sun light
    vec3 color = CalcDir(dirLight, N, V, albedo);

    // Add a point fill so nothing is in pure black
    if (uUsePointLight) {
        color += CalcPoint(pointLight, N, fs_in.FragPos, V, albedo);
    }

    FragColor = vec4(color, 1.0);
}
