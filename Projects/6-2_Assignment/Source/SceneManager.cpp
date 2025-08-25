///////////////////////////////////////////////////////////////////////////////
// shadermanager.cpp
// ============
// manage the loading and rendering of 3D scenes
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//  Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"
#include <glm/gtx/transform.hpp>

// declare the global variables
namespace
{
    const char* g_ModelName = "model";
    const char* g_ColorValueName = "objectColor";
    const char* g_TextureValueName = "objectTexture";
    const char* g_UseTextureName = "bUseTexture";
    const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 ***********************************************************/
SceneManager::SceneManager(ShaderManager* pShaderManager)
{
    m_pShaderManager = pShaderManager;
    m_basicMeshes = new ShapeMeshes();
}

/***********************************************************
 *  ~SceneManager()
 ***********************************************************/
SceneManager::~SceneManager()
{
    // free up the allocated memory
    m_pShaderManager = NULL;
    if (NULL != m_basicMeshes)
    {
        delete m_basicMeshes;
        m_basicMeshes = NULL;
    }
    // clear the collection of defined materials
    m_objectMaterials.clear();
}

/***********************************************************
 *  FindMaterial()
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
    if (m_objectMaterials.size() == 0)
        return(false);

    int  index = 0;
    bool bFound = false;
    while ((index < (int)m_objectMaterials.size()) && (bFound == false))
    {
        if (m_objectMaterials[index].tag.compare(tag) == 0)
        {
            bFound = true;
            material.ambientColor = m_objectMaterials[index].ambientColor;
            material.ambientStrength = m_objectMaterials[index].ambientStrength;
            material.diffuseColor = m_objectMaterials[index].diffuseColor;
            material.specularColor = m_objectMaterials[index].specularColor;
            material.shininess = m_objectMaterials[index].shininess;
        }
        else
        {
            index++;
        }
    }
    return(true);
}

/***********************************************************
 *  SetTransformation()
 ***********************************************************/
void SceneManager::SetTransformations(
    glm::vec3 scaleXYZ,
    float XrotationDegrees,
    float YrotationDegrees,
    float ZrotationDegrees,
    glm::vec3 positionXYZ)
{
    // build model matrix: T * Rx * Ry * Rz * S
    glm::mat4 scale = glm::scale(scaleXYZ);
    glm::mat4 rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
    glm::mat4 rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
    glm::mat4 translation = glm::translate(positionXYZ);

    glm::mat4 modelView = translation * rotationX * rotationY * rotationZ * scale;
    if (NULL != m_pShaderManager)
    {
        // pass the model matrix into the shader
        m_pShaderManager->setMat4Value(g_ModelName, modelView);
    }
}

/***********************************************************
 *  SetShaderColor()
 ***********************************************************/
void SceneManager::SetShaderColor(
    float redColorValue,
    float greenColorValue,
    float blueColorValue,
    float alphaValue)
{
    glm::vec4 currentColor(redColorValue, greenColorValue, blueColorValue, alphaValue);
    if (NULL != m_pShaderManager)
    {
        // pass the color values into the shader
        m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
    }
}

/***********************************************************
 *  SetShaderMaterial()
 ***********************************************************/
void SceneManager::SetShaderMaterial(std::string materialTag)
{
    if (m_objectMaterials.empty())
        return;

    OBJECT_MATERIAL material;
    bool bReturn = FindMaterial(materialTag, material);
    if (bReturn == true)
    {
        // pass the material properties into the shader
        m_pShaderManager->setVec3Value("material.ambientColor", material.ambientColor);
        m_pShaderManager->setFloatValue("material.ambientStrength", material.ambientStrength);
        m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
        m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
        m_pShaderManager->setFloatValue("material.shininess", material.shininess);
    }
}

/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/

/***********************************************************
 *  DefineObjectMaterials()
 *  (I define a shiny object material and a matte floor material.)
 ***********************************************************/
void SceneManager::DefineObjectMaterials()
{
    m_objectMaterials.clear();

    OBJECT_MATERIAL shiny;
    shiny.tag = "shiny";
    shiny.ambientColor = glm::vec3(1.0f);
    shiny.ambientStrength = 0.35f;            // keep faces visible
    shiny.diffuseColor = glm::vec3(1.0f);
    shiny.specularColor = glm::vec3(0.75f);
    shiny.shininess = 18.0f;            // broad, soft
    m_objectMaterials.push_back(shiny);

    OBJECT_MATERIAL matte;
    matte.tag = "matte";
    matte.ambientColor = glm::vec3(1.0f, 0.75f, 0.85f);
    matte.ambientStrength = 0.30f;
    matte.diffuseColor = glm::vec3(1.0f, 0.70f, 0.80f);
    matte.specularColor = glm::vec3(0.18f);
    matte.shininess = 8.0f;
    m_objectMaterials.push_back(matte);
}

/***********************************************************
 *  SetupSceneLights()
 *  (Two lights: white key + soft pink fill. Lights 2/3 off.)
 ***********************************************************/
void SceneManager::SetupSceneLights()
{
    m_pShaderManager->setBoolValue("bUseLighting", true);

    // KEY (white): upper-left/front -> lights top-left of sphere & cone
    m_pShaderManager->setVec3Value("lightSources[0].position", glm::vec3(-6.0f, 7.5f, 6.0f));
    m_pShaderManager->setVec3Value("lightSources[0].ambientColor", glm::vec3(0.08f));
    m_pShaderManager->setVec3Value("lightSources[0].diffuseColor", glm::vec3(0.60f));
    m_pShaderManager->setVec3Value("lightSources[0].specularColor", glm::vec3(1.00f));
    m_pShaderManager->setFloatValue("lightSources[0].focalStrength", 22.0f);
    m_pShaderManager->setFloatValue("lightSources[0].specularIntensity", 0.40f);

    // FILL (pink): low & near center -> bright spot on floor under beam
    m_pShaderManager->setVec3Value("lightSources[1].position", glm::vec3(0.0f, 0.9f, 1.2f));
    m_pShaderManager->setVec3Value("lightSources[1].ambientColor", glm::vec3(0.07f, 0.03f, 0.05f));
    m_pShaderManager->setVec3Value("lightSources[1].diffuseColor", glm::vec3(0.75f, 0.30f, 0.45f));
    m_pShaderManager->setVec3Value("lightSources[1].specularColor", glm::vec3(0.70f, 0.45f, 0.60f));
    m_pShaderManager->setFloatValue("lightSources[1].focalStrength", 14.0f);
    m_pShaderManager->setFloatValue("lightSources[1].specularIntensity", 0.22f);

    // disable the rest
    m_pShaderManager->setVec3Value("lightSources[2].ambientColor", glm::vec3(0.0f));
    m_pShaderManager->setVec3Value("lightSources[2].diffuseColor", glm::vec3(0.0f));
    m_pShaderManager->setVec3Value("lightSources[2].specularColor", glm::vec3(0.0f));
    m_pShaderManager->setFloatValue("lightSources[2].specularIntensity", 0.0f);
    m_pShaderManager->setVec3Value("lightSources[3].ambientColor", glm::vec3(0.0f));
    m_pShaderManager->setVec3Value("lightSources[3].diffuseColor", glm::vec3(0.0f));
    m_pShaderManager->setVec3Value("lightSources[3].specularColor", glm::vec3(0.0f));
    m_pShaderManager->setFloatValue("lightSources[3].specularIntensity", 0.0f);
}

/***********************************************************
 *  PrepareScene()
 ***********************************************************/
void SceneManager::PrepareScene()
{
    // define materials first so I can bind them before drawing
    DefineObjectMaterials();

    // add the two light sources (white key + pink fill)
    SetupSceneLights();

    // load the basic 3D meshes once into GPU buffers
    m_basicMeshes->LoadBoxMesh();
    m_basicMeshes->LoadPlaneMesh();
    m_basicMeshes->LoadCylinderMesh();
    m_basicMeshes->LoadConeMesh();
    m_basicMeshes->LoadSphereMesh();
}

/***********************************************************
 *  RenderScene()
 *  (I apply transforms → pick material → set color → draw.)
 ***********************************************************/
void SceneManager::RenderScene()
{
    // declare the variables for the transformations
    glm::vec3 scaleXYZ;
    float     XrotationDegrees = 0.0f;
    float     YrotationDegrees = 0.0f;
    float     ZrotationDegrees = 0.0f;
    glm::vec3 positionXYZ;

    /*********************** FLOOR (matte, pink) *******************************/
    scaleXYZ = glm::vec3(20.0f, 1.0f, 10.0f);
    XrotationDegrees = 0.0f;  YrotationDegrees = 0.0f;  ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
    SetShaderMaterial("matte");               // soft, tinted floor material
    SetShaderColor(1, 1, 1, 1);
    m_basicMeshes->DrawPlaneMesh();

    /************************** PIVOT CYLINDER *********************************/
    scaleXYZ = glm::vec3(0.9f, 2.8f, 0.9f);
    XrotationDegrees = 90.0f;  YrotationDegrees = 0.0f;  ZrotationDegrees = -15.0f;
    positionXYZ = glm::vec3(0.0f, 0.9f, 0.4f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
    SetShaderMaterial("shiny");               // objects use shiny material
    SetShaderColor(1, 1, 1, 1);
    m_basicMeshes->DrawCylinderMesh();

    /************************** BEAM (box) *************************************/
    scaleXYZ = glm::vec3(1.0f, 9.0f, 1.3f);
    XrotationDegrees = 0.0f;  YrotationDegrees = 0.0f;  ZrotationDegrees = 95.0f;
    positionXYZ = glm::vec3(0.2f, 2.27f, 2.0f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
    SetShaderColor(1, 1, 1, 1);
    m_basicMeshes->DrawBoxMesh();

    /************************** RIGHT BOX **************************************/
    scaleXYZ = glm::vec3(1.7f, 1.5f, 1.5f);
    XrotationDegrees = 0.0f;  YrotationDegrees = 40.0f;  ZrotationDegrees = 8.0f;
    positionXYZ = glm::vec3(3.3f, 3.85f, 2.19f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
    SetShaderColor(1, 1, 1, 1);
    m_basicMeshes->DrawBoxMesh();

    /************************** SPHERE *****************************************/
    scaleXYZ = glm::vec3(1.0f, 1.0f, 1.0f);
    XrotationDegrees = 0.0f;  YrotationDegrees = 0.0f;  ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(3.2f, 5.6f, 2.5f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
    SetShaderColor(1, 1, 1, 1);
    m_basicMeshes->DrawSphereMesh();

    /************************** LEFT CONE **************************************/
    scaleXYZ = glm::vec3(1.2f, 4.0f, 1.2f);
    XrotationDegrees = 0.0f;  YrotationDegrees = 0.0f;  ZrotationDegrees = 5.0f;
    positionXYZ = glm::vec3(-3.3f, 2.50f, 2.0f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
    SetShaderColor(1, 1, 1, 1);
    m_basicMeshes->DrawConeMesh();
}
