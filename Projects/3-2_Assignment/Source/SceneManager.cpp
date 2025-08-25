///////////////////////////////////////////////////////////////////////////////
// shadermanager.cpp
// ============
// manage the loading and rendering of 3D scenes
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//  Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>

// These are the shader variable names I'll be referencing throughout
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

// Constructor – I initialize the scene with access to the shader and the basic mesh shapes
SceneManager::SceneManager(ShaderManager* pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
}

// Destructor – I clean up any memory I allocated
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;
}

// This is where I handle all transformations before drawing something: scale, rotation, translation
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ)
{
	glm::mat4 modelView;
	glm::mat4 scale = glm::scale(scaleXYZ);
	glm::mat4 rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	glm::mat4 rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	glm::mat4 rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	glm::mat4 translation = glm::translate(positionXYZ);

	modelView = translation * rotationX * rotationY * rotationZ * scale;

	if (m_pShaderManager != NULL)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

// This method lets me pick a color before rendering a shape
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	glm::vec4 currentColor;
	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (m_pShaderManager != NULL)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

// Here’s where I load the meshes I plan to use later when drawing objects
void SceneManager::PrepareScene()
{
	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadBoxMesh(); // I added this to make sure the box mesh is available too
}

// This is the main render method where I draw all my 3D objects into the scene
void SceneManager::RenderScene()
{
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;
	float roomZ = -10.0f; // I’m pushing the entire room back into view for a better camera angle

	// Right wall – placed to the right side of the room
	scaleXYZ = glm::vec3(1.5f, 3.0f, 1.5f);
	positionXYZ = glm::vec3(5.0f, 1.5f, roomZ);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.75f, 0.7f, 0.65f, 1.0f); // soft tan
	m_basicMeshes->DrawBoxMesh();

	// Left wall – same size as right wall but mirrored
	scaleXYZ = glm::vec3(1.5f, 3.0f, 1.5f);
	positionXYZ = glm::vec3(-5.0f, 1.5f, roomZ);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.75f, 0.7f, 0.65f, 1.0f); // soft tan
	m_basicMeshes->DrawBoxMesh();

	// Back wall – connects both side walls, placed further back
	scaleXYZ = glm::vec3(10.0f, 10.0f, 1.0f);
	positionXYZ = glm::vec3(0.0f, 0.0f, roomZ - 5.0f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.1f, 0.1f, 0.4f, 1.0f); // soft navy blue
	m_basicMeshes->DrawBoxMesh();

	// Floor – sits at the bottom
	scaleXYZ = glm::vec3(10.0f, 1.0f, 5.0f);
	positionXYZ = glm::vec3(0.0f, -5.0f, roomZ);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.4f, 0.4f, 0.4f, 1.0f); // warm gray
	m_basicMeshes->DrawBoxMesh();

	// Ceiling – same as the floor but at the top
	scaleXYZ = glm::vec3(10.0f, 1.0f, 5.0f);
	positionXYZ = glm::vec3(0.0f, 5.0f, roomZ);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.95f, 0.93f, 0.88f, 1.0f); // soft cream
	m_basicMeshes->DrawBoxMesh();

	// Tabletop – a flat box in the middle of the room
	scaleXYZ = glm::vec3(3.0f, 0.3f, 2.0f);
	positionXYZ = glm::vec3(0.0f, -1.0f, roomZ);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.55f, 0.27f, 0.07f, 1.0f); // same brown
	m_basicMeshes->DrawBoxMesh();

	// Table legs – I place them in each corner using a loop
	scaleXYZ = glm::vec3(0.2f, 1.0f, 0.2f);
	SetShaderColor(0.35f, 0.17f, 0.05f, 1.0f); // deeper wood tone
	glm::vec3 legPositions[] = {
		glm::vec3(-1.2f, -2.0f, roomZ + 0.8f),
		glm::vec3(1.2f, -2.0f, roomZ + 0.8f),
		glm::vec3(-1.2f, -2.0f, roomZ - 0.8f),
		glm::vec3(1.2f, -2.0f, roomZ - 0.8f)
	};
	for (glm::vec3 pos : legPositions) {
		SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, pos);
		m_basicMeshes->DrawBoxMesh();
	}

	// Decorative plane 1 – might be a poster or panel on the wall
	scaleXYZ = glm::vec3(1.0f, 10.0f, 1.0f);
	positionXYZ = glm::vec3(5.0f, 0.0f, roomZ);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.35f, 0.17f, 0.05f, 1.0f); // deeper wood tone
	m_basicMeshes->DrawPlaneMesh();

	// This used to be a huge white rectangle — I'm scaling it down to look more like a framed panel or decorative wall art
	scaleXYZ = glm::vec3(6.0f, 1.0f, 4.0f);  // much smaller now
	XrotationDegrees = 90.0f;
	positionXYZ = glm::vec3(0.0f, 7.5f, roomZ - 4.9f); // tucked it closer to the back wall and lowered slightly
	SetTransformations(scaleXYZ, XrotationDegrees, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.4f, 0.2f, 0.1f, 1.0f); // dark brown
	m_basicMeshes->DrawPlaneMesh();

	/* Floating Shelf on Wall */
	// I’m adding a floating shelf to the back wall near the top.
	scaleXYZ = glm::vec3(2.0f, 0.2f, 0.5f); // long, thin shelf
	positionXYZ = glm::vec3(0.0f, 2.5f, roomZ - 4.8f); // near top of the back wall
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.4f, 0.2f, 0.1f, 1.0f); // dark wood
	m_basicMeshes->DrawBoxMesh();

	
	/* Simple Chair Near Table */
	// I'm building a simple chair using a box for the seat and four thin legs.
	// Chair Seat
	scaleXYZ = glm::vec3(1.2f, 0.2f, 1.2f); // wide, flat seat
	positionXYZ = glm::vec3(-2.5f, -2.0f, roomZ); // to the left of the table
	SetTransformations(scaleXYZ, 0.0f, 20.0f, 0.0f, positionXYZ); // slight Y-axis tilt for realism
	SetShaderColor(0.6f, 0.3f, 0.1f, 1.0f); // medium brown seat
	m_basicMeshes->DrawBoxMesh();

	// Chair Legs
	scaleXYZ = glm::vec3(0.15f, 0.8f, 0.15f);
	SetShaderColor(0.3f, 0.15f, 0.05f, 1.0f); // darker wood for legs
	glm::vec3 chairLegs[] = {
		glm::vec3(-3.0f, -2.8f, roomZ + 0.6f),  // front left
		glm::vec3(-2.0f, -2.8f, roomZ + 0.6f),  // front right
		glm::vec3(-3.0f, -2.8f, roomZ - 0.6f),  // back left
		glm::vec3(-2.0f, -2.8f, roomZ - 0.6f)   // back right
	};
	for (glm::vec3 pos : chairLegs) {
		SetTransformations(scaleXYZ, 0.0f, 20.0f, 0.0f, pos);
		m_basicMeshes->DrawBoxMesh();
	}

	// Floor Rug – adding this gives a more softness picture under the table
	scaleXYZ = glm::vec3(3.5f, 0.01f, 2.0f); // flat and wide rug
	positionXYZ = glm::vec3(0.0f, -2.9f, roomZ); // just above the floor
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.6f, 0.3f, 0.3f, 1.0f); // soft reddish-brown tone
	m_basicMeshes->DrawPlaneMesh();

	// Wall Art that actually shows up clearly
	scaleXYZ = glm::vec3(2.5f, 1.5f, 0.1f); // noticeable depth
	positionXYZ = glm::vec3(0.0f, 3.0f, roomZ - 4.6f); // pulled way forward
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(1.0f, 0.85f, 0.3f, 1.0f); // golden yellow frame or picture
	m_basicMeshes->DrawBoxMesh(); // draw with real thickness

	// Picture Frame (as a box) - supposed to be subtles inside the yellow picture frame but my original code won't show up well
	scaleXYZ = glm::vec3(2.4f, 1.4f, 0.3f);  // wide + tall but thin depth
	positionXYZ = glm::vec3(0.0f, 3.0f, roomZ - 4.45f); // just in front of wall
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(1.0f, 0.85f, 0.25f, 1.0f);  // soft gold frame color
	m_basicMeshes->DrawBoxMesh();  // draw as box for guaranteed thickness

}
