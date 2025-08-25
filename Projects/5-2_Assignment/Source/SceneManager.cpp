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
#include <fstream> // used for checking if texture files exist

// declare the global variables (shader variable names)
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

SceneManager::SceneManager(ShaderManager* pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();

	// Clear the texture slots at the start
	for (int i = 0; i < 16; i++)
	{
		m_textureIDs[i].tag = "/0";
		m_textureIDs[i].ID = -1;
	}
	m_loadedTextures = 0;
}

SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;
	DestroyGLTextures();
}

bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0, height = 0, colorChannels = 0;
	GLuint textureID = 0;

	std::ifstream f(filename);
	if (!f.good()) {
		std::cout << "❌ File not found: " << filename << std::endl;
		return false;
	}

	stbi_set_flip_vertically_on_load(true); // Always flip textures
	unsigned char* image = stbi_load(filename, &width, &height, &colorChannels, 0);

	if (image)
	{
		std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;
		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else {
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
			return false;
		}
		glGenerateMipmap(GL_TEXTURE_2D);
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0);

		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image:" << filename << std::endl;
	return false;
}

void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glGenTextures(1, &m_textureIDs[i].ID);
	}
}

int SceneManager::FindTextureID(std::string tag)
{
	for (int i = 0; i < m_loadedTextures; ++i)
	{
		if (m_textureIDs[i].tag == tag)
			return m_textureIDs[i].ID;
	}
	return -1;
}

int SceneManager::FindTextureSlot(std::string tag)
{
	for (int i = 0; i < m_loadedTextures; ++i)
	{
		if (m_textureIDs[i].tag == tag)
			return i;
	}
	return -1;
}

void SceneManager::SetTransformations(glm::vec3 scaleXYZ, float Xrot, float Yrot, float Zrot, glm::vec3 positionXYZ)
{
	glm::mat4 modelView = glm::translate(positionXYZ) *
		glm::rotate(glm::radians(Xrot), glm::vec3(1, 0, 0)) *
		glm::rotate(glm::radians(Yrot), glm::vec3(0, 1, 0)) *
		glm::rotate(glm::radians(Zrot), glm::vec3(0, 0, 1)) *
		glm::scale(scaleXYZ);

	if (m_pShaderManager)
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
}

void SceneManager::SetShaderColor(float r, float g, float b, float a)
{
	if (m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, glm::vec4(r, g, b, a));
	}
}

void SceneManager::SetShaderTexture(std::string textureTag)
{
	if (m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);
		int textureID = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
	}
}

void SceneManager::SetTextureUVScale(float u, float v)
{
	if (m_pShaderManager)
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
}

void SceneManager::LoadSceneTextures()
{
	// Load all textures for our scene
	CreateGLTexture("brick.jpg", "brick");
	CreateGLTexture("metal.jpg", "metal");
	CreateGLTexture("tile.jpg", "tile");
	BindGLTextures();
}

void SceneManager::PrepareScene()
{
	LoadSceneTextures();

	// Load all shapes that might be used
	m_basicMeshes->LoadBoxMesh();
	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadConeMesh();
	m_basicMeshes->LoadPrismMesh();
	m_basicMeshes->LoadPyramid4Mesh();
	m_basicMeshes->LoadSphereMesh();
	m_basicMeshes->LoadTaperedCylinderMesh();
	m_basicMeshes->LoadTorusMesh();
}

void SceneManager::RenderScene()
{
	// Render base floor with tile texture
	SetTransformations(glm::vec3(20.0f, 1.0f, 10.0f), 0, 0, 0, glm::vec3(0, 0, 0));
	SetShaderTexture("tile");
	m_basicMeshes->DrawPlaneMesh();

	// Vertical pillar
	SetTransformations(glm::vec3(0.9f, 2.8f, 0.9f), 90, 0, -15, glm::vec3(0, 0.9f, 0.4f));
	SetShaderTexture("tile");
	m_basicMeshes->DrawCylinderMesh();

	// Horizontal beam on top of pillar
	SetTransformations(glm::vec3(1.0f, 9.0f, 1.3f), 90, 0, 95, glm::vec3(0.2f, 2.27f, 2.0f));
	SetShaderTexture("metal");
	m_basicMeshes->DrawBoxMesh();

	// Diamond shaped block near top
	SetTransformations(glm::vec3(1.7f, 1.5f, 1.5f), 90, 40, 8, glm::vec3(3.3f, 3.85f, 2.19f));
	SetShaderTexture("tile");
	m_basicMeshes->DrawBoxMesh();

	// Sphere near top of diamond
	SetTransformations(glm::vec3(1, 1, 1), 0, 0, 0, glm::vec3(3.2f, 5.6f, 2.5f));
	SetShaderTexture("tile");
	m_basicMeshes->DrawSphereMesh();

	// Cone with brick texture
	SetTransformations(glm::vec3(1.2f, 4.0f, 1.2f), 90, 0, 5, glm::vec3(-3.3f, 2.5f, 2.0f));
	SetShaderTexture("brick");
	m_basicMeshes->DrawConeMesh();

	// Torus added to balance the scene
	SetTransformations(glm::vec3(1.6f, 1.6f, 1.6f), 90, 0, 0, glm::vec3(-4.9f, 1.4f, 2.0f));
	SetShaderTexture("tile");
	m_basicMeshes->DrawTorusMesh();
}
