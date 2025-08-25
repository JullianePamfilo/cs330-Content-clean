// -----------------------------------------------------------------------------
// CS 330 – Module 8 (8-2 Assignment)
// My simple 2D “brick + bouncing circles” animation using GLFW/OpenGL (immediate mode).
// I’ve kept everything in one file to make grading and zipping straightforward.
// -----------------------------------------------------------------------------

#include <GLFW/glfw3.h>   // I’m using GLFW for window + input
#include "linmath.h"      // the template ships with this; harmless to include
#include <stdlib.h>
#include <stdio.h>
#include <conio.h>
#include <iostream>
#include <vector>
#include <windows.h>
#include <time.h>

using namespace std;

// I like having a quick deg->rad helper for drawing my circles.
const float DEG2RAD = 3.14159f / 180.0f;

// Forward-declare my input handler so main() can call it every frame.
void processInput(GLFWwindow* window);

// A couple of tiny enums to make intent obvious when I create bricks.
enum BRICKTYPE { REFLECTIVE, DESTRUCTABLE };
enum ONOFF { ON, OFF };

// -----------------------------------------------------------------------------
// Brick
// I treat a brick as a colored square centered at (x, y) with a "width" value.
// In drawBrick() I split width in half for the four corners, so “width” really
// means the full side length. I keep a quick on/off flag to “remove” bricks.
// -----------------------------------------------------------------------------
class Brick {
public:
    float red, green, blue;  // I store color here so I can tweak it later
    float x, y, width;       // center + full side length
    BRICKTYPE brick_type;    // reflective vs destructible
    ONOFF onoff;             // simple enable/disable

    Brick(BRICKTYPE bt, float xx, float yy, float ww, float rr, float gg, float bb)
        : red(rr), green(gg), blue(bb), x(xx), y(yy), width(ww), brick_type(bt), onoff(ON) {
    }

    void drawBrick() const {
        if (onoff == OFF) return;   // if it’s “broken,” I don’t draw it

        double half = width * 0.5;  // I think in half-side when I place corners
        glColor3d(red, green, blue);
        glBegin(GL_POLYGON);
        glVertex2d(x + half, y + half);
        glVertex2d(x + half, y - half);
        glVertex2d(x - half, y - half);
        glVertex2d(x - half, y + half);
        glEnd();
    }
};

// -----------------------------------------------------------------------------
// Circle
// I keep a tiny circle object with position, color, radius, a constant speed,
// and an integer “direction” code. I map directions like this:
//
//  1=up, 2=right, 3=down, 4=left,
//  5=up-right, 6=up-left, 7=down-right, 8=down-left
//
// NOTE: the original starter moved “up” by decreasing y. I’m keeping that
// behavior so the visual matches what you had, but I call it out below.
// -----------------------------------------------------------------------------
class Circle {
public:
    float red, green, blue;
    float radius;
    float x, y;
    float speed = 0.03f;   // I nudge this for “faster” or “slower” action
    int direction;

    Circle(float xx, float yy, float rr, int dir, float r, float g, float b)
        : red(r), green(g), blue(b), radius(rr), x(xx), y(yy), direction(dir) {
    }

    // I test a simple AABB hit using the brick’s half-width to match drawing.
    void CheckCollision(Brick* brk) {
        if (brk->onoff == OFF) return;

        float half = brk->width * 0.5f;
        bool hit =
            (x >= brk->x - half && x <= brk->x + half) &&
            (y >= brk->y - half && y <= brk->y + half);

        if (!hit) return;

        if (brk->brick_type == REFLECTIVE) {
            // On reflective bricks I “bounce” by re-rolling my direction
            // and then I nudge the circle so it doesn’t stick to the face.
            direction = GetRandomDirection();
            x += 0.03f;   // tiny push-off
            y += 0.04f;
        }
        else { // DESTRUCTABLE
            // When I hit a destructible brick I just turn it off.
            brk->onoff = OFF;
        }
    }

    // I keep direction randomization centralized so I can tweak ranges later.
    int GetRandomDirection() { return (rand() % 8) + 1; }

    // I move one small step based on my direction.
    // NOTE: “up” here subtracts from y (as in the original); I’m preserving that.
    void MoveOneStep() {
        // up
        if (direction == 1 || direction == 5 || direction == 6) {
            if (y > -1.0f + radius) y -= speed;
            else                     direction = GetRandomDirection();
        }
        // right
        if (direction == 2 || direction == 5 || direction == 7) {
            if (x < 1.0f - radius) x += speed;
            else                     direction = GetRandomDirection();
        }
        // down
        if (direction == 3 || direction == 7 || direction == 8) {
            if (y < 1.0f - radius) y += speed;
            else                     direction = GetRandomDirection();
        }
        // left
        if (direction == 4 || direction == 6 || direction == 8) {
            if (x > -1.0f + radius) x -= speed;
            else                     direction = GetRandomDirection();
        }
    }

    // I render the circle as a triangle fan with 360 segments (plenty smooth).
    void DrawCircle() const {
        glColor3f(red, green, blue);
        glBegin(GL_POLYGON);
        for (int i = 0; i < 360; ++i) {
            float a = i * DEG2RAD;
            glVertex2f(x + cosf(a) * radius, y + sinf(a) * radius);
        }
        glEnd();
    }
};

// I keep all active circles in this “world” vector.
vector<Circle> world;

// -----------------------------------------------------------------------------
// main()
// I set up GLFW, make a tiny 480x480 window, build a few bricks, and then run
// the classic loop: process input -> update -> draw.
// -----------------------------------------------------------------------------
int main(void) {
    srand((unsigned int)time(NULL));   // I seed RNG for directions/colors

    if (!glfwInit()) {
        exit(EXIT_FAILURE);
    }

    // I target an old-school 2.x context to match the course starter.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    GLFWwindow* window = glfwCreateWindow(480, 480, "8-2 Assignment", NULL, NULL);
    if (!window) {
        glfwTerminate();
        exit(EXIT_FAILURE);
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // v-sync so it’s not tearing on faster machines

    // I lay out four bricks with different types/colors to make the scene readable.
    Brick brick(REFLECTIVE, 0.50f, -0.33f, 0.20f, 1.0f, 1.0f, 0.0f);
    Brick brick2(DESTRUCTABLE, -0.50f, 0.33f, 0.20f, 0.0f, 1.0f, 0.0f);
    Brick brick3(DESTRUCTABLE, -0.50f, -0.33f, 0.20f, 0.0f, 1.0f, 1.0f);
    Brick brick4(REFLECTIVE, 0.00f, 0.00f, 0.20f, 1.0f, 0.5f, 0.5f);

    while (!glfwWindowShouldClose(window)) {
        // --- View setup -------------------------------------------------------
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);
        glClear(GL_COLOR_BUFFER_BIT);

        // --- Input ------------------------------------------------------------
        processInput(window);

        // --- Update + Draw circles -------------------------------------------
        for (size_t i = 0; i < world.size(); ++i) {
            // I check collisions against each brick before I move.
            world[i].CheckCollision(&brick);
            world[i].CheckCollision(&brick2);
            world[i].CheckCollision(&brick3);
            world[i].CheckCollision(&brick4);

            world[i].MoveOneStep();
            world[i].DrawCircle();
        }

        // --- Draw bricks (I put them after circles if I want balls “under” or “over”) ---
        brick.drawBrick();
        brick2.drawBrick();
        brick3.drawBrick();
        brick4.drawBrick();

        // --- Present frame ----------------------------------------------------
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();  // (tiny fix) call the function, not the pointer
    exit(EXIT_SUCCESS);
}

// -----------------------------------------------------------------------------
// processInput()
// I listen for ESC to close the app, and SPACE to spawn a new circle.
// I randomize color and direction so the scene becomes lively quickly.
// -----------------------------------------------------------------------------
void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
        // I roll a random color in [0,1]. The original used rand()/10000 which
        // could overflow 1.0f; this keeps it in range so OpenGL colors are valid.
        float r = (float)rand() / (float)RAND_MAX;
        float g = (float)rand() / (float)RAND_MAX;
        float b = (float)rand() / (float)RAND_MAX;

        // I start new circles in the center with a modest radius and a random dir.
        int dir = (rand() % 8) + 1;
        Circle C(0.0f, 0.0f, 0.05f, dir, r, g, b);
        world.push_back(C);
    }
}
