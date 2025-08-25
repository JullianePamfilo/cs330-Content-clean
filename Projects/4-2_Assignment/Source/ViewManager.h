///////////////////////////////////////////////////////////////////////////////
// viewmanager.h
// ============
// manage the viewing of 3D objects within the viewport
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "ShaderManager.h"
#include "camera.h"

// GLFW library for window and input
#include "GLFW/glfw3.h" 

class ViewManager
{
public:
	// constructor - sets up the shader manager
	ViewManager(ShaderManager* pShaderManager);

	// destructor - handles cleanup
	~ViewManager();

	// This callback tracks mouse movement (look left/right/up/down)
	static void Mouse_Position_Callback(GLFWwindow* window, double xMousePos, double yMousePos);

	// I added this to handle scroll wheel input for speed control
	static void Mouse_Scroll_Callback(GLFWwindow* window, double xoffset, double yoffset);

	// This creates the OpenGL display window
	GLFWwindow* CreateDisplayWindow(const char* windowTitle);

	// This prepares view and projection matrices for rendering
	void PrepareSceneView();

private:
	// This handles shader updates (color, transform, etc.)
	ShaderManager* m_pShaderManager;

	// This is the main OpenGL window I'm drawing into
	GLFWwindow* m_pWindow;

	// This reads keyboard inputs like WASD, QE
	void ProcessKeyboardEvents();
};
