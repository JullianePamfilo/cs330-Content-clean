#ifndef CAMERA_H
#define CAMERA_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// Easy-to-use options for what the camera should do based on key presses
enum Camera_Movement {
    FORWARD,
    BACKWARD,
    LEFT,
    RIGHT,
    UP,
    DOWN
};

// The Camera class that controls how I view the 3D world
class Camera {
public:
    // Position and orientation
    glm::vec3 Position;
    glm::vec3 Front;
    glm::vec3 Up;
    glm::vec3 Right;
    glm::vec3 WorldUp;

    // Rotation angles
    float Yaw;
    float Pitch;

    // Speed and responsiveness
    float MovementSpeed;
    float MouseSensitivity;
    float Zoom;

    // Constructor
    Camera(glm::vec3 position);

    // Gets the view matrix to send to OpenGL
    glm::mat4 GetViewMatrix();

    // Moves the camera with keyboard input
    void ProcessKeyboard(Camera_Movement direction, float deltaTime);

    // Rotates the camera when the mouse moves
    void ProcessMouseMovement(float xoffset, float yoffset);

    // Adjusts movement speed when scrolling
    void ProcessMouseScroll(float yoffset);

private:
    // Internal update when angles change
    void updateCameraVectors();
};

#endif

