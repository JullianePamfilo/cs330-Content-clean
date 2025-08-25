#include "SceneManager.h"
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <sstream>
#include <iostream>
#include <cmath>

// stb_image for texture loading (I compile it once here)
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

// ---- tiny util to load a 2D texture ------------------------------------------------
static GLuint LoadTexture2D(const std::string& path, bool flipY = true) {
    stbi_set_flip_vertically_on_load(flipY ? 1 : 0);
    int w = 0, h = 0, n = 0;
    unsigned char* data = stbi_load(path.c_str(), &w, &h, &n, 0);
    if (!data) { std::cerr << "Failed to load texture: " << path << "\n"; return 0; }
    GLenum format = (n == 4) ? GL_RGBA : GL_RGB;

    GLuint tex = 0; glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    stbi_image_free(data);
    glBindTexture(GL_TEXTURE_2D, 0);
    return tex;
}

// ------------------------------------------------------------------------------------
// Scene lifecycle
// ------------------------------------------------------------------------------------
bool SceneManager::Init() {
    // 1) Load shaders and find uniforms once.
    if (!shader_.Load("assets/shaders/vertex.glsl", "assets/shaders/fragment.glsl")) {
        std::cerr << "Shader load failed.\n"; return false;
    }
    shader_.Use();
    cacheUniforms();

    // 2) GL state for a 3D scene.
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.15f, 0.2f, 0.22f, 1.0f);

    // 3) Basic lighting defaults.
    setDefaultLights();

    // 4) Build meshes.
    buildFloor();
    buildTable();
    buildCylinder(24);
    buildCone(24);
    buildFrame();
    buildSphere(32, 16);

    // 5) Bind texture unit once.
    glUniform1i(loc_uDiffuseMap, 0);

    // And load textures.
    floorTex_ = LoadTexture2D("assets/textures/pavers.jpg");
    tableTex_ = LoadTexture2D("assets/textures/knife_handle.jpg");   // “wood” vibe
    frameTex_ = LoadTexture2D("assets/textures/stainedglass.jpg");
    sphereTex_ = LoadTexture2D("assets/textures/stainless.jpg");      // shiny metal

    // A quick “I care about you” note in the console.
    std::cout <<
        "Controls:\n"
        "  Mouse: look | WASD: move | Q/E: down/up | Scroll: speed | P: ortho/persp\n"
        "  L: lamp on/off | N: day/night | R: reset camera | Esc: quit\n\n";

    return true;
}

void SceneManager::AttachToWindow(GLFWwindow* w) {
    window_ = w;
    glfwSetWindowUserPointer(w, this);
    glfwSetCursorPosCallback(w, MouseCallback);
    glfwSetScrollCallback(w, ScrollCallback);
    glfwSetInputMode(w, GLFW_CURSOR, GLFW_CURSOR_DISABLED); // FPS-style mouse
}

void SceneManager::Shutdown() {
    shader_.Destroy();
    auto delMesh = [](GLuint& vao, GLuint& vbo, GLuint& ebo) {
        if (ebo) glDeleteBuffers(1, &ebo);
        if (vbo) glDeleteBuffers(1, &vbo);
        if (vao) glDeleteVertexArrays(1, &vao);
        vao = vbo = ebo = 0;
        };
    if (floorTex_)  glDeleteTextures(1, &floorTex_);
    if (tableTex_)  glDeleteTextures(1, &tableTex_);
    if (frameTex_)  glDeleteTextures(1, &frameTex_);
    if (sphereTex_) glDeleteTextures(1, &sphereTex_);
    delMesh(floorVAO_, floorVBO_, floorEBO_);
    delMesh(tableVAO_, tableVBO_, tableEBO_);
    delMesh(cylVAO_, cylVBO_, cylEBO_);
    delMesh(coneVAO_, coneVBO_, coneEBO_);
    delMesh(frameVAO_, frameVBO_, frameEBO_);
    delMesh(sphVAO_, sphVBO_, sphEBO_);
}

// ------------------------------------------------------------------------------------
// Per-frame work (input + small animation)
// ------------------------------------------------------------------------------------
void SceneManager::Update(float dt) {
    timeSec_ += dt;

    float v = moveSpeed_ * speedScale_ * dt;

    // Right vector for strafing
    glm::vec3 right = glm::normalize(glm::cross(camFront_, camUp_));

    if (glfwGetKey(window_, GLFW_KEY_W) == GLFW_PRESS) camPos_ += camFront_ * v;
    if (glfwGetKey(window_, GLFW_KEY_S) == GLFW_PRESS) camPos_ -= camFront_ * v;
    if (glfwGetKey(window_, GLFW_KEY_A) == GLFW_PRESS) camPos_ -= right * v;
    if (glfwGetKey(window_, GLFW_KEY_D) == GLFW_PRESS) camPos_ += right * v;
    if (glfwGetKey(window_, GLFW_KEY_Q) == GLFW_PRESS) camPos_ -= camUp_ * v;
    if (glfwGetKey(window_, GLFW_KEY_E) == GLFW_PRESS) camPos_ += camUp_ * v;

    // Edge-detected toggles
    static bool pDownPrev = false, lDownPrev = false, nDownPrev = false, rDownPrev = false;

    bool pDown = glfwGetKey(window_, GLFW_KEY_P) == GLFW_PRESS;
    if (pDown && !pDownPrev) usePerspective_ = !usePerspective_;
    pDownPrev = pDown;

    bool lDown = glfwGetKey(window_, GLFW_KEY_L) == GLFW_PRESS;
    if (lDown && !lDownPrev) lampOn_ = !lampOn_;
    lDownPrev = lDown;

    bool nDown = glfwGetKey(window_, GLFW_KEY_N) == GLFW_PRESS;
    if (nDown && !nDownPrev) dayMode_ = !dayMode_;
    nDownPrev = nDown;

    bool rDown = glfwGetKey(window_, GLFW_KEY_R) == GLFW_PRESS;
    if (rDown && !rDownPrev) {
        camPos_ = glm::vec3(0.0f, 0.3f, 2.2f);
        yaw_ = -90.0f;
        pitch_ = 0.0f;
        camFront_ = glm::vec3(0, 0, -1);
        firstMouse_ = true; // avoids a jump on next mouse move
        std::cout << "Camera reset.\n";
    }
    rDownPrev = rDown;
}

// ------------------------------------------------------------------------------------
// Rendering — lights, materials, meshes
// ------------------------------------------------------------------------------------
void SceneManager::Render(float width, float height) {
    shader_.Use();

    // Camera matrices
    glm::mat4 V = glm::lookAt(camPos_, camPos_ + camFront_, camUp_);
    float aspect = (height <= 0.0f) ? 1.0f : (width / height);
    glm::mat4 P = usePerspective_
        ? glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f)
        : glm::ortho(-2.0f * aspect, 2.0f * aspect, -2.0f, 2.0f, 0.1f, 100.0f);

    glUniformMatrix4fv(loc_uView, 1, GL_FALSE, &V[0][0]);
    glUniformMatrix4fv(loc_uProj, 1, GL_FALSE, &P[0][0]);
    glUniform3f(loc_uViewPos, camPos_.x, camPos_.y, camPos_.z);

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // ------------------- tweakable lighting every frame -------------------
    if (dayMode_) {
        glUniform3f(loc_dir_direction, -0.2f, -1.0f, -0.3f);
        glUniform3f(loc_dir_ambient, 0.14f, 0.14f, 0.15f);
        glUniform3f(loc_dir_diffuse, 0.95f, 0.95f, 1.00f);
        glUniform3f(loc_dir_specular, 1.00f, 1.00f, 1.00f);
    }
    else {
        glUniform3f(loc_dir_direction, 0.0f, -1.0f, 0.0f);
        glUniform3f(loc_dir_ambient, 0.06f, 0.06f, 0.06f);
        glUniform3f(loc_dir_diffuse, 0.35f, 0.35f, 0.40f);
        glUniform3f(loc_dir_specular, 0.50f, 0.50f, 0.55f);
    }

    // Lamp flicker (soft, subtle)
    float flicker = lampOn_ ? (0.85f + 0.15f * std::sin(20.0f * timeSec_)) : 0.0f;
    glUniform1i(loc_uUsePointLight, lampOn_ ? GL_TRUE : GL_FALSE);
    glUniform3f(loc_pt_position, 1.5f, 1.5f, 2.0f);
    glUniform3f(loc_pt_ambient, 0.03f * flicker, 0.03f * flicker, 0.03f * flicker);
    glUniform3f(loc_pt_diffuse, 1.00f * flicker, 0.96f * flicker, 0.90f * flicker);
    glUniform3f(loc_pt_specular, 1.00f * flicker, 0.98f * flicker, 0.95f * flicker);
    glUniform1f(loc_pt_constant, 1.0f);
    glUniform1f(loc_pt_linear, 0.09f);
    glUniform1f(loc_pt_quadratic, 0.032f);

    // ------------------- draw floor -------------------
    {
        glm::mat4 M = glm::mat4(1.0f);
        drawIndexed(floorVAO_, floorIndexCount_, M,
            true, floorTex_,
            glm::vec3(1.0f), glm::vec3(0.2f), 8.0f);
    }

    // ------------------- draw table: top (textured wood) -------------------
    // Tabletop ~1.4 x 0.1 x 0.8 at y = -0.05
    glm::mat4 Ttop = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -0.05f, 0.0f));
    glm::mat4 Stop = glm::scale(glm::mat4(1.0f), glm::vec3(1.4f, 0.1f, 0.8f));
    drawIndexed(tableVAO_, tableIndexCount_, Ttop * Stop,
        true, tableTex_,                         // wood texture
        glm::vec3(1.0f), glm::vec3(0.25f), 16.0f);

    // Legs (untextured, nice brown)
    const float legY = -0.55f + 0.3f;
    glm::vec3 legScale(0.08f, 0.6f, 0.08f);
    glm::vec3 legPos[4] = {
        { 0.65f, legY,  0.35f},
        {-0.65f, legY,  0.35f},
        { 0.65f, legY, -0.35f},
        {-0.65f, legY, -0.35f},
    };
    for (int i = 0; i < 4; ++i) {
        glm::mat4 M = glm::translate(glm::mat4(1.0f), legPos[i]) * glm::scale(glm::mat4(1.0f), legScale);
        drawIndexed(tableVAO_, tableIndexCount_, M,
            false, 0,
            glm::vec3(0.55f, 0.37f, 0.2f), glm::vec3(0.2f), 16.0f);
    }

    // ------------------- draw lamp (stem + shade with emissive) -------------------
    {
        glm::mat4 Mstem =
            glm::translate(glm::mat4(1.0f), glm::vec3(0.45f, -0.05f, -0.15f)) *
            glm::scale(glm::mat4(1.0f), glm::vec3(0.05f, 0.5f, 0.05f));
        drawIndexed(cylVAO_, cylIndexCount_, Mstem, false, 0,
            glm::vec3(0.8f), glm::vec3(0.6f), 32.0f);

        glm::mat4 Mshade =
            glm::translate(glm::mat4(1.0f), glm::vec3(0.45f, 0.25f, -0.15f)) *
            glm::scale(glm::mat4(1.0f), glm::vec3(0.2f, 0.15f, 0.2f));
        // pretty warm shade + gentle emissive when lamp is on
        glm::vec3 emissive = lampOn_ ? glm::vec3(1.0f, 0.95f, 0.8f) * (0.25f + 0.15f * flicker) : glm::vec3(0);
        drawIndexed(coneVAO_, coneIndexCount_, Mshade, false, 0,
            glm::vec3(0.95f, 0.9f, 0.7f), glm::vec3(0.4f), 16.0f, emissive);
    }

    // ------------------- draw picture frame -------------------
    {
        glm::mat4 M =
            glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.4f, -1.2f)) *
            glm::scale(glm::mat4(1.0f), glm::vec3(0.9f, 0.6f, 1.0f));
        drawIndexed(frameVAO_, frameIndexCount_, M, true, frameTex_,
            glm::vec3(1.0f), glm::vec3(0.15f), 8.0f);
    }

    // ------------------- little metal sphere (nice specular) -------------------
    {
        glm::mat4 M =
            glm::translate(glm::mat4(1.0f), glm::vec3(-0.15f, 0.02f, -0.05f)) *
            glm::scale(glm::mat4(1.0f), glm::vec3(0.12f));
        drawIndexed(sphVAO_, sphIndexCount_, M, true, sphereTex_,
            glm::vec3(1.0f), glm::vec3(0.9f), 64.0f);
    }
}

// ------------------------------------------------------------------------------------
// internals
// ------------------------------------------------------------------------------------
void SceneManager::drawIndexed(GLuint vao, int idxCount, const glm::mat4& M,
    bool textured, GLuint tex,
    glm::vec3 matDiffuse, glm::vec3 matSpecular, float shininess, glm::vec3 emissive) {

    glm::mat3 N = glm::transpose(glm::inverse(glm::mat3(M)));
    glUniformMatrix4fv(loc_uModel, 1, GL_FALSE, &M[0][0]);
    glUniformMatrix3fv(loc_uNormalMatrix, 1, GL_FALSE, &N[0][0]);

    glUniform1i(loc_uMat_useTex, textured ? GL_TRUE : GL_FALSE);
    glUniform3f(loc_uMat_diffuse, matDiffuse.r, matDiffuse.g, matDiffuse.b);
    glUniform3f(loc_uMat_specular, matSpecular.r, matSpecular.g, matSpecular.b);
    glUniform3f(loc_uMat_ambient, 0.0f, 0.0f, 0.0f); // I keep ambient coming from lights
    glUniform3f(loc_uMat_emissive, emissive.r, emissive.g, emissive.b);
    glUniform1f(loc_uMat_shininess, shininess);

    if (textured) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
    }

    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, idxCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);

    if (textured) glBindTexture(GL_TEXTURE_2D, 0);
}

// ----- geometry builders -----------------------------------------------------
void SceneManager::buildFloor() {
    float y = -0.5f;
    float verts[] = {
        //   x     y    z     nx  ny  nz    u    v
        -1.0f,  y, -1.0f,     0,  1,  0,    0.0f, 0.0f,
         1.0f,  y, -1.0f,     0,  1,  0,    1.0f, 0.0f,
         1.0f,  y,  1.0f,     0,  1,  0,    1.0f, 1.0f,
        -1.0f,  y,  1.0f,     0,  1,  0,    0.0f, 1.0f
    };
    unsigned int idx[] = { 0,1,2, 0,2,3 };

    glGenVertexArrays(1, &floorVAO_);
    glGenBuffers(1, &floorVBO_);
    glGenBuffers(1, &floorEBO_);
    glBindVertexArray(floorVAO_);
    glBindBuffer(GL_ARRAY_BUFFER, floorVBO_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, floorEBO_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
    floorIndexCount_ = 6;
}

void SceneManager::buildTable() {
    // 24 verts (4 per face) so each face has a clean normal + UVs
    float v[] = {
        // positions        // normals        // uvs
        // +X
        0.5f,-0.5f,-0.5f,   1,0,0,   0,0,
        0.5f, 0.5f,-0.5f,   1,0,0,   0,1,
        0.5f, 0.5f, 0.5f,   1,0,0,   1,1,
        0.5f,-0.5f, 0.5f,   1,0,0,   1,0,
        // -X
       -0.5f,-0.5f, 0.5f,  -1,0,0,   0,0,
       -0.5f, 0.5f, 0.5f,  -1,0,0,   0,1,
       -0.5f, 0.5f,-0.5f,  -1,0,0,   1,1,
       -0.5f,-0.5f,-0.5f,  -1,0,0,   1,0,
       // +Y
      -0.5f, 0.5f,-0.5f,   0,1,0,   0,0,
       0.5f, 0.5f,-0.5f,   0,1,0,   1,0,
       0.5f, 0.5f, 0.5f,   0,1,0,   1,1,
      -0.5f, 0.5f, 0.5f,   0,1,0,   0,1,
      // -Y
     -0.5f,-0.5f, 0.5f,   0,-1,0,  0,0,
      0.5f,-0.5f, 0.5f,   0,-1,0,  1,0,
      0.5f,-0.5f,-0.5f,   0,-1,0,  1,1,
     -0.5f,-0.5f,-0.5f,   0,-1,0,  0,1,
     // +Z
    -0.5f,-0.5f, 0.5f,   0,0,1,   0,0,
     0.5f,-0.5f, 0.5f,   0,0,1,   1,0,
     0.5f, 0.5f, 0.5f,   0,0,1,   1,1,
    -0.5f, 0.5f, 0.5f,   0,0,1,   0,1,
    // -Z
    0.5f,-0.5f,-0.5f,   0,0,-1,  0,0,
   -0.5f,-0.5f,-0.5f,   0,0,-1,  1,0,
   -0.5f, 0.5f,-0.5f,   0,0,-1,  1,1,
    0.5f, 0.5f,-0.5f,   0,0,-1,  0,1,
    };
    unsigned int idx[] = {
        0,1,2, 0,2,3,     4,5,6, 4,6,7,
        8,9,10, 8,10,11, 12,13,14, 12,14,15,
        16,17,18, 16,18,19, 20,21,22, 20,22,23
    };

    glGenVertexArrays(1, &tableVAO_);
    glGenBuffers(1, &tableVBO_);
    glGenBuffers(1, &tableEBO_);
    glBindVertexArray(tableVAO_);
    glBindBuffer(GL_ARRAY_BUFFER, tableVBO_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, tableEBO_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
    tableIndexCount_ = 36;
}

void SceneManager::buildCylinder(int slices) {
    std::vector<float> v;
    std::vector<unsigned int> idx;
    v.reserve((size_t)(slices + 1) * 2 * 8);

    for (int i = 0; i <= slices; ++i) {
        float t = (float)i / (float)slices;
        float a = t * 2.0f * 3.1415926535f;
        float x = cosf(a);
        float z = sinf(a);
        v.insert(v.end(), { x * 0.5f, -0.5f, z * 0.5f,   x,0,z,   t,0.0f });
        v.insert(v.end(), { x * 0.5f,  0.5f, z * 0.5f,   x,0,z,   t,1.0f });
    }
    for (int i = 0; i < slices; ++i) {
        unsigned int b0 = i * 2;
        unsigned int b1 = i * 2 + 2;
        unsigned int t0 = b0 + 1;
        unsigned int t1 = b1 + 1;
        idx.insert(idx.end(), { b0, t0, b1,  b1, t0, t1 });
    }

    glGenVertexArrays(1, &cylVAO_);
    glGenBuffers(1, &cylVBO_);
    glGenBuffers(1, &cylEBO_);
    glBindVertexArray(cylVAO_);
    glBindBuffer(GL_ARRAY_BUFFER, cylVBO_);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, cylEBO_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(unsigned int), idx.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
    cylIndexCount_ = (int)idx.size();
}

void SceneManager::buildCone(int slices) {
    std::vector<float> v;
    std::vector<unsigned int> idx;
    v.reserve((size_t)(slices + 1) * 2 * 8);

    for (int i = 0; i <= slices; ++i) {
        float t = (float)i / (float)slices;
        float a = t * 2.0f * 3.1415926535f;
        float x = cosf(a);
        float z = sinf(a);
        // base vertex
        v.insert(v.end(), { x * 0.5f, -0.5f, z * 0.5f,  x, 0.5f, z,  t, 0.0f });
        // tip vertex for this slice
        v.insert(v.end(), { 0.0f, 0.5f, 0.0f,          x, 0.5f, z,  t, 1.0f });
    }
    for (int i = 0; i < slices; ++i) {
        unsigned int b0 = i * 2;
        unsigned int t0 = b0 + 1;
        unsigned int b1 = b0 + 2;
        idx.insert(idx.end(), { b0, t0, b1 });
    }

    glGenVertexArrays(1, &coneVAO_);
    glGenBuffers(1, &coneVBO_);
    glGenBuffers(1, &coneEBO_);
    glBindVertexArray(coneVAO_);
    glBindBuffer(GL_ARRAY_BUFFER, coneVBO_);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, coneEBO_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(unsigned int), idx.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
    coneIndexCount_ = (int)idx.size();
}

void SceneManager::buildFrame() {
    float v[] = {
        //  x     y     z     nx ny nz   u   v
        -0.5f, -0.35f, 0.0f,   0, 0, 1,  0, 0,
         0.5f, -0.35f, 0.0f,   0, 0, 1,  1, 0,
         0.5f,  0.35f, 0.0f,   0, 0, 1,  1, 1,
        -0.5f,  0.35f, 0.0f,   0, 0, 1,  0, 1,
    };
    unsigned int idx[] = { 0,1,2, 0,2,3 };

    glGenVertexArrays(1, &frameVAO_);
    glGenBuffers(1, &frameVBO_);
    glGenBuffers(1, &frameEBO_);
    glBindVertexArray(frameVAO_);
    glBindBuffer(GL_ARRAY_BUFFER, frameVBO_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, frameEBO_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
    frameIndexCount_ = 6;
}

void SceneManager::buildSphere(int segX, int segY) {
    std::vector<float> v;
    std::vector<unsigned int> idx;

    for (int y = 0; y <= segY; ++y) {
        float vty = (float)y / (float)segY;            // 0..1
        float theta = vty * 3.1415926535f;             // 0..pi
        float sinT = sinf(theta), cosT = cosf(theta);
        for (int x = 0; x <= segX; ++x) {
            float vtx = (float)x / (float)segX;        // 0..1
            float phi = vtx * 2.0f * 3.1415926535f;    // 0..2pi
            float sinP = sinf(phi), cosP = cosf(phi);
            glm::vec3 n = glm::vec3(cosP * sinT, cosT, sinP * sinT);
            glm::vec3 p = 0.5f * n;                    // radius 0.5
            v.insert(v.end(), { p.x, p.y, p.z,  n.x, n.y, n.z,  vtx, vty });
        }
    }
    for (int y = 0; y < segY; ++y) {
        for (int x = 0; x < segX; ++x) {
            int i0 = y * (segX + 1) + x;
            int i1 = i0 + 1;
            int i2 = i0 + (segX + 1);
            int i3 = i2 + 1;
            idx.insert(idx.end(), { (unsigned)i0, (unsigned)i2, (unsigned)i1,
                                    (unsigned)i1, (unsigned)i2, (unsigned)i3 });
        }
    }

    glGenVertexArrays(1, &sphVAO_);
    glGenBuffers(1, &sphVBO_);
    glGenBuffers(1, &sphEBO_);
    glBindVertexArray(sphVAO_);
    glBindBuffer(GL_ARRAY_BUFFER, sphVBO_);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sphEBO_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(unsigned int), idx.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
    sphIndexCount_ = (int)idx.size();
}

// ----- uniforms + lights ----------------------------------------------------
void SceneManager::cacheUniforms() {
    GLuint p = shader_.Program();
    loc_uModel = glGetUniformLocation(p, "uModel");
    loc_uView = glGetUniformLocation(p, "uView");
    loc_uProj = glGetUniformLocation(p, "uProj");
    loc_uNormalMatrix = glGetUniformLocation(p, "uNormalMatrix");
    loc_uViewPos = glGetUniformLocation(p, "uViewPos");

    loc_uMat_ambient = glGetUniformLocation(p, "uMat.ambient");
    loc_uMat_diffuse = glGetUniformLocation(p, "uMat.diffuse");
    loc_uMat_specular = glGetUniformLocation(p, "uMat.specular");
    loc_uMat_emissive = glGetUniformLocation(p, "uMat.emissive");
    loc_uMat_shininess = glGetUniformLocation(p, "uMat.shininess");
    loc_uMat_useTex = glGetUniformLocation(p, "uMat.useTexture");

    loc_uDiffuseMap = glGetUniformLocation(p, "uDiffuseMap");

    loc_dir_direction = glGetUniformLocation(p, "uDirLight.direction");
    loc_dir_ambient = glGetUniformLocation(p, "uDirLight.ambient");
    loc_dir_diffuse = glGetUniformLocation(p, "uDirLight.diffuse");
    loc_dir_specular = glGetUniformLocation(p, "uDirLight.specular");

    loc_pt_position = glGetUniformLocation(p, "uPointLight.position");
    loc_pt_ambient = glGetUniformLocation(p, "uPointLight.ambient");
    loc_pt_diffuse = glGetUniformLocation(p, "uPointLight.diffuse");
    loc_pt_specular = glGetUniformLocation(p, "uPointLight.specular");
    loc_pt_constant = glGetUniformLocation(p, "uPointLight.constant");
    loc_pt_linear = glGetUniformLocation(p, "uPointLight.linear");
    loc_pt_quadratic = glGetUniformLocation(p, "uPointLight.quadratic");

    loc_uUsePointLight = glGetUniformLocation(p, "uUsePointLight");
}

void SceneManager::setDefaultLights() {
    glUniform3f(loc_dir_direction, -0.2f, -1.0f, -0.3f);
    glUniform3f(loc_dir_ambient, 0.12f, 0.10f, 0.08f);
    glUniform3f(loc_dir_diffuse, 0.9f, 0.85f, 0.75f);
    glUniform3f(loc_dir_specular, 0.9f, 0.9f, 0.9f);

    glUniform3f(loc_pt_position, 1.5f, 1.5f, 2.0f);
    glUniform3f(loc_pt_ambient, 0.05f, 0.05f, 0.05f);
    glUniform3f(loc_pt_diffuse, 1.0f, 1.0f, 1.0f);
    glUniform3f(loc_pt_specular, 1.0f, 1.0f, 1.0f);
    glUniform1f(loc_pt_constant, 1.0f);
    glUniform1f(loc_pt_linear, 0.09f);
    glUniform1f(loc_pt_quadratic, 0.032f);

    glUniform1i(loc_uUsePointLight, GL_TRUE);
}

// ----- callbacks ------------------------------------------------------------
void SceneManager::MouseCallback(GLFWwindow* w, double xpos, double ypos) {
    auto* self = static_cast<SceneManager*>(glfwGetWindowUserPointer(w));
    if (!self) return;

    if (self->firstMouse_) {
        self->lastX_ = xpos;
        self->lastY_ = ypos;
        self->firstMouse_ = false;
    }
    double xoff = xpos - self->lastX_;
    double yoff = self->lastY_ - ypos; // y is inverted in window coords
    self->lastX_ = xpos;
    self->lastY_ = ypos;

    float sens = 0.1f;
    xoff *= sens; yoff *= sens;

    self->yaw_ += (float)xoff;
    self->pitch_ += (float)yoff;

    // clamp pitch by hand (no <algorithm> clamping)
    if (self->pitch_ > 89.0f) self->pitch_ = 89.0f;
    if (self->pitch_ < -89.0f) self->pitch_ = -89.0f;

    glm::vec3 dir;
    dir.x = cos(glm::radians(self->yaw_)) * cos(glm::radians(self->pitch_));
    dir.y = sin(glm::radians(self->pitch_));
    dir.z = sin(glm::radians(self->yaw_)) * cos(glm::radians(self->pitch_));
    self->camFront_ = glm::normalize(dir);
}

void SceneManager::ScrollCallback(GLFWwindow* w, double /*xoff*/, double yoff) {
    auto* self = static_cast<SceneManager*>(glfwGetWindowUserPointer(w));
    if (!self) return;
    if (yoff > 0) self->speedScale_ *= 1.1f;
    if (yoff < 0) self->speedScale_ *= 0.9f;
    if (self->speedScale_ < 0.25f) self->speedScale_ = 0.25f;
    if (self->speedScale_ > 4.0f)   self->speedScale_ = 4.0f;
}
