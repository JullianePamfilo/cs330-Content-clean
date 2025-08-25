///////////////////////////////////////////////////////////////////////////////
// viewmanager.cpp
// ============
// manage the viewing of 3D objects within the viewport
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//  Modified by Julliane Pamfilo - Added camera controls for Milestone 3
///////////////////////////////////////////////////////////////////////////////

#include "ViewManager.h"

// GLM Math Header inclusions
#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>
#include <glm/gtc/type_ptr.hpp>    

// declaration of the global variables and defines
namespace
{
	const int WINDOW_WIDTH = 1000;
	const int WINDOW_HEIGHT = 800;
	const char* g_ViewName = "view";
	const char* g_ProjectionName = "projection";

	Camera* g_pCamera = nullptr;

	// Track last known mouse position and first movement
	float gLastX = WINDOW_WIDTH / 2.0f;
	float gLastY = WINDOW_HEIGHT / 2.0f;
	bool gFirstMouse = true;

	// Track time between frames to smooth camera motion
	float gDeltaTime = 0.0f;
	float gLastFrame = 0.0f;

	// Used to toggle between projection modes
	bool bOrthographicProjection = false;
}

ViewManager::ViewManager(ShaderManager* pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_pWindow = NULL;

	// I create the camera and set its default view position, direction, and zoom
	g_pCamera = new Camera();
	g_pCamera->Position = glm::vec3(0.0f, 3.0f, 5.0f);
	g_pCamera->Front = glm::vec3(0.0f, -0.3f, -1.0f);
	g_pCamera->Up = glm::vec3(0.0f, 1.0f, 0.0f);
	g_pCamera->Zoom = 65.0f;
}

ViewManager::~ViewManager()
{
	m_pShaderManager = NULL;
	m_pWindow = NULL;

	// I clean up the camera memory here
	if (NULL != g_pCamera)
	{
		delete g_pCamera;
		g_pCamera = NULL;
	}
}

GLFWwindow* ViewManager::CreateDisplayWindow(const char* windowTitle)
{
	GLFWwindow* window = nullptr;

	// I try to create a GLFW window here with dimensions and title
	window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, windowTitle, NULL, NULL);
	if (window == NULL)
	{
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return NULL;
	}
	glfwMakeContextCurrent(window);

	// I lock the mouse to the window and hide the cursor
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

	// This allows the app to respond to mouse movement
	glfwSetCursorPosCallback(window, &ViewManager::Mouse_Position_Callback);

	// This allows zooming in/out using the scroll wheel
	glfwSetScrollCallback(window, [](GLFWwindow* window, double xoffset, double yoffset) {
		g_pCamera->ProcessMouseScroll((float)yoffset);
		});

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	m_pWindow = window;
	return(window);
}

// This is where I process camera movement when the mouse is moved
void ViewManager::Mouse_Position_Callback(GLFWwindow* window, double xMousePos, double yMousePos)
{
	// When the user first moves the mouse, set the reference point
	if (gFirstMouse)
	{
		gLastX = xMousePos;
		gLastY = yMousePos;
		gFirstMouse = false;
	}

	// Calculate offset since last frame
	float xoffset = xMousePos - gLastX;
	float yoffset = gLastY - yMousePos; // inverted Y since OpenGL coords are bottom-left

	// Save current mouse position for next frame
	gLastX = xMousePos;
	gLastY = yMousePos;

	// I pass these offsets to the camera so it can rotate
	g_pCamera->ProcessMouseMovement(xoffset, yoffset);
}

void ViewManager::ProcessKeyboardEvents()
{
	// Exit the app if the ESC key is pressed
	if (glfwGetKey(m_pWindow, GLFW_KEY_ESCAPE) == GLFW_PRESS)
	{
		glfwSetWindowShouldClose(m_pWindow, true);
	}

	// Handle all WASD and QE camera movement
	if (glfwGetKey(m_pWindow, GLFW_KEY_W) == GLFW_PRESS)
		g_pCamera->ProcessKeyboard(FORWARD, gDeltaTime);
	if (glfwGetKey(m_pWindow, GLFW_KEY_S) == GLFW_PRESS)
		g_pCamera->ProcessKeyboard(BACKWARD, gDeltaTime);
	if (glfwGetKey(m_pWindow, GLFW_KEY_A) == GLFW_PRESS)
		g_pCamera->ProcessKeyboard(LEFT, gDeltaTime);
	if (glfwGetKey(m_pWindow, GLFW_KEY_D) == GLFW_PRESS)
		g_pCamera->ProcessKeyboard(RIGHT, gDeltaTime);
	if (glfwGetKey(m_pWindow, GLFW_KEY_Q) == GLFW_PRESS)
		g_pCamera->ProcessKeyboard(UP, gDeltaTime);
	if (glfwGetKey(m_pWindow, GLFW_KEY_E) == GLFW_PRESS)
		g_pCamera->ProcessKeyboard(DOWN, gDeltaTime);

	// Switch to perspective mode
	if (glfwGetKey(m_pWindow, GLFW_KEY_P) == GLFW_PRESS)
		bOrthographicProjection = false;

	// Switch to orthographic mode
	if (glfwGetKey(m_pWindow, GLFW_KEY_O) == GLFW_PRESS)
		bOrthographicProjection = true;
}

void ViewManager::PrepareSceneView()
{
	glm::mat4 view;
	glm::mat4 projection;

	// I calculate time between frames so camera moves smoothly
	float currentFrame = glfwGetTime();
	gDeltaTime = currentFrame - gLastFrame;
	gLastFrame = currentFrame;

	ProcessKeyboardEvents();
	view = g_pCamera->GetViewMatrix();

	// If user pressed 'O', we use orthographic view. Otherwise, perspective
	if (bOrthographicProjection)
	{
		// I configure orthographic projection (like top-down 2D)
		float scale = 4.0f;
		projection = glm::ortho(
			-scale, scale,
			-scale * ((float)WINDOW_HEIGHT / (float)WINDOW_WIDTH),
			scale * ((float)WINDOW_HEIGHT / (float)WINDOW_WIDTH),
			0.1f, 100.0f);
	}
	else
	{
		// I configure regular perspective 3D projection
		projection = glm::perspective(glm::radians(g_pCamera->Zoom),
			(float)WINDOW_WIDTH / (float)WINDOW_HEIGHT, 0.1f, 100.0f);
	}

	if (NULL != m_pShaderManager)
	{
		// Pass updated view and projection to the shaders
		m_pShaderManager->setMat4Value(g_ViewName, view);
		m_pShaderManager->setMat4Value(g_ProjectionName, projection);
		m_pShaderManager->setVec3Value("viewPosition", g_pCamera->Position);
	}
}
