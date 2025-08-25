// === Controls (first-person, friendly) ===
//  Mouse: look around
//  W A S D: move | Q/E: down/up
//  Scroll: change speed
//  P: toggle perspective/ortho
//  L: lamp on/off (flickers a bit)
//  N: day/night lighting
//  R: reset camera
//  Esc: quit
//
// Heads-up: make sure the working directory has /assets next to the EXE.

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include "SceneManager.h"

static void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

static void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

int main() {
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1024, 720, "CS330 Final Project", nullptr, nullptr);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // vsync feels nicer on camera motion

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    SceneManager scene;
    if (!scene.Init()) return -1;
    scene.AttachToWindow(window);

    double last = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        processInput(window);

        // delta time
        double now = glfwGetTime();
        float dt = static_cast<float>(now - last);
        last = now;

        scene.Update(dt);

        int w, h; glfwGetFramebufferSize(window, &w, &h);
        scene.Render((float)w, (float)h);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    scene.Shutdown();
    glfwTerminate();
    return 0;
}
