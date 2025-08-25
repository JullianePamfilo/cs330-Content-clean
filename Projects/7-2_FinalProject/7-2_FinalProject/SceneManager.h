#pragma once
#include <string>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <GLFW/glfw3.h>

// Tiny shader helper. I just want Load(), Use(), and Program().
class ShaderManager {
public:
    bool Load(const std::string& vertPath, const std::string& fragPath);
    void Use() const { glUseProgram(program_); }
    GLuint Program() const { return program_; }
    void Destroy();
private:
    GLuint program_ = 0;
    static std::string LoadTextFile(const std::string& path);
    static GLuint Compile(GLenum type, const std::string& src);
};

// ---------------------------------------------------------------------------------
// SceneManager — my little “engine” for this one-room scene.
// ---------------------------------------------------------------------------------
class SceneManager {
public:
    bool Init();
    void AttachToWindow(GLFWwindow* w);
    void Shutdown();

    // I render with the current camera + projection
    void Render(float width, float height);

    // I update controls & simple animation (flicker) here
    void Update(float dt);

    // GLFW callbacks (mouse look + speed on scroll)
    static void MouseCallback(GLFWwindow* w, double xpos, double ypos);
    static void ScrollCallback(GLFWwindow* w, double xoff, double yoff);

private:
    // ----- geometry builders -----
    void buildFloor();
    void buildTable();
    void buildCylinder(int slices);
    void buildCone(int slices);
    void buildFrame();
    void buildSphere(int segX, int segY);

    // ----- draw helper -----
    void drawIndexed(GLuint vao, int idxCount, const glm::mat4& M,
        bool textured, GLuint tex,
        glm::vec3 matDiffuse, glm::vec3 matSpecular,
        float shininess, glm::vec3 emissive = glm::vec3(0));

    // ----- uniforms + light setup -----
    void cacheUniforms();
    void setDefaultLights();

private:
    GLFWwindow* window_ = nullptr;
    ShaderManager shader_;

    // camera (simple FPS vibe)
    glm::vec3 camPos_ = glm::vec3(0.0f, 0.3f, 2.2f);
    glm::vec3 camFront_ = glm::vec3(0.0f, 0.0f, -1.0f);
    glm::vec3 camUp_ = glm::vec3(0.0f, 1.0f, 0.0f);

    float yaw_ = -90.0f;   // facing -Z
    float pitch_ = 0.0f;

    bool firstMouse_ = true;
    double lastX_ = 0.0, lastY_ = 0.0;

    float moveSpeed_ = 1.5f;     // base m/s
    float speedScale_ = 1.0f;     // mouse wheel adjusts this

    // toggles / animation
    bool  usePerspective_ = true;
    bool  lampOn_ = true;
    bool  dayMode_ = true;
    float timeSec_ = 0.0f;  // for flicker sine

    // textures
    GLuint floorTex_ = 0;
    GLuint tableTex_ = 0;
    GLuint frameTex_ = 0;
    GLuint sphereTex_ = 0;

    // meshes (VAO/VBO/EBO) + index counts
    GLuint floorVAO_ = 0, floorVBO_ = 0, floorEBO_ = 0;   int floorIndexCount_ = 0;
    GLuint tableVAO_ = 0, tableVBO_ = 0, tableEBO_ = 0;   int tableIndexCount_ = 0;
    GLuint cylVAO_ = 0, cylVBO_ = 0, cylEBO_ = 0;     int cylIndexCount_ = 0;
    GLuint coneVAO_ = 0, coneVBO_ = 0, coneEBO_ = 0;    int coneIndexCount_ = 0;
    GLuint frameVAO_ = 0, frameVBO_ = 0, frameEBO_ = 0;   int frameIndexCount_ = 0;
    GLuint sphVAO_ = 0, sphVBO_ = 0, sphEBO_ = 0;     int sphIndexCount_ = 0;

    // uniforms (cached once)
    GLint loc_uModel = -1, loc_uView = -1, loc_uProj = -1, loc_uNormalMatrix = -1;
    GLint loc_uViewPos = -1;
    GLint loc_uMat_ambient = -1, loc_uMat_diffuse = -1, loc_uMat_specular = -1, loc_uMat_shininess = -1, loc_uMat_useTex = -1, loc_uMat_emissive = -1;
    GLint loc_uDiffuseMap = -1;
    GLint loc_dir_direction = -1, loc_dir_ambient = -1, loc_dir_diffuse = -1, loc_dir_specular = -1;
    GLint loc_pt_position = -1, loc_pt_ambient = -1, loc_pt_diffuse = -1, loc_pt_specular = -1, loc_pt_constant = -1, loc_pt_linear = -1, loc_pt_quadratic = -1;
    GLint loc_uUsePointLight = -1;
};
