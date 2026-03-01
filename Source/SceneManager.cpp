///////////////////////////////////////////////////////////////////////////////
// scenemanager.cpp
// ============
// manage the preparing and rendering of 3D scenes - textures, materials, lighting
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>
#include <iostream>

// declaration of global variables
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
	m_loadedTextures = 0;
}

/***********************************************************
 *  ~SceneManager()
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;

	DestroyGLTextures();

	delete m_basicMeshes;
	m_basicMeshes = NULL;
}

/***********************************************************
 *  CreateGLTexture()
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// indicate to always flip images vertically when loaded
	stbi_set_flip_vertically_on_load(true);

	unsigned char* image = stbi_load(filename, &width, &height, &colorChannels, 0);

	if (image)
	{
		std::cout << "Loaded image: " << filename
			<< " (" << width << "x" << height
			<< "), channels: " << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// wrapping
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

		// filtering
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Unsupported image format: channels=" << colorChannels << std::endl;
			stbi_image_free(image);
			glBindTexture(GL_TEXTURE_2D, 0);
			return false;
		}

		glGenerateMipmap(GL_TEXTURE_2D);

		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0);

		// store texture
		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image: " << filename << std::endl;
	return false;
}

/***********************************************************
 *  BindGLTextures()
 ***********************************************************/
void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  DestroyGLTextures()
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glDeleteTextures(1, &m_textureIDs[i].ID);
		m_textureIDs[i].ID = 0;
	}
	m_loadedTextures = 0;
}

/***********************************************************
 *  FindTextureID()
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;

	while (index < m_loadedTextures)
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			break;
		}
		index++;
	}
	return textureID;
}

/***********************************************************
 *  FindTextureSlot()
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;

	while (index < m_loadedTextures)
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			break;
		}
		index++;
	}
	return textureSlot;
}

/***********************************************************
 *  FindMaterial()
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
		return false;

	for (int i = 0; i < (int)m_objectMaterials.size(); i++)
	{
		if (m_objectMaterials[i].tag.compare(tag) == 0)
		{
			material = m_objectMaterials[i];
			return true;
		}
	}
	return false;
}

/***********************************************************
 *  SetTransformations()
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ,
	glm::vec3 offset)
{
	glm::mat4 scale = glm::scale(scaleXYZ);
	glm::mat4 rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	glm::mat4 rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	glm::mat4 rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	glm::mat4 translation = glm::translate(positionXYZ + offset);

	glm::mat4 model = translation * rotationZ * rotationY * rotationX * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, model);
	}
}

/***********************************************************
 *  SetShaderColor()
 ***********************************************************/
void SceneManager::SetShaderColor(float r, float g, float b, float a)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, glm::vec4(r, g, b, a));
	}
}

/***********************************************************
 *  SetShaderTexture()
 ***********************************************************/
void SceneManager::SetShaderTexture(std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);
		int textureSlot = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureSlot);
	}
}

/***********************************************************
 *  SetTextureUVScale()
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 ***********************************************************/
void SceneManager::SetShaderMaterial(std::string materialTag)
{
	if (NULL == m_pShaderManager)
		return;

	OBJECT_MATERIAL material;
	if (FindMaterial(materialTag, material))
	{
		m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
		m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
		m_pShaderManager->setFloatValue("material.shininess", material.shininess);
	}
}

/***********************************************************
 *  SetupSceneLights()
 *
 *  Matches your fragment shader uniforms:
 *  directionalLight, pointLights[5], spotLight, and bActive flags.
 ***********************************************************/
void SceneManager::SetupSceneLights()
{
	if (NULL == m_pShaderManager)
		return;

	// enable lighting in the shader
	m_pShaderManager->setIntValue(g_UseLightingName, true);

	// disable directional + spot (not needed for rubric, keeping it simple)
	m_pShaderManager->setIntValue("directionalLight.bActive", false);
	m_pShaderManager->setIntValue("spotLight.bActive", false);

	// disable all point lights first (shader supports 5)
	for (int i = 0; i < 5; i++)
	{
		std::string base = "pointLights[" + std::to_string(i) + "].";
		m_pShaderManager->setIntValue(base + "bActive", false);
	}

	// ---- Point Light 0 (key light) ----
	m_pShaderManager->setIntValue("pointLights[0].bActive", true);
	m_pShaderManager->setVec3Value("pointLights[0].position", glm::vec3(2.0f, 6.0f, 2.0f));
	m_pShaderManager->setVec3Value("pointLights[0].ambient", glm::vec3(0.30f, 0.30f, 0.30f));
	m_pShaderManager->setVec3Value("pointLights[0].diffuse", glm::vec3(0.85f, 0.85f, 0.85f));
	m_pShaderManager->setVec3Value("pointLights[0].specular", glm::vec3(1.00f, 1.00f, 1.00f));

	// ---- Point Light 1 (fill light) ----
	m_pShaderManager->setIntValue("pointLights[1].bActive", true);
	m_pShaderManager->setVec3Value("pointLights[1].position", glm::vec3(-6.0f, 4.0f, 6.0f));
	m_pShaderManager->setVec3Value("pointLights[1].ambient", glm::vec3(0.20f, 0.20f, 0.20f));
	m_pShaderManager->setVec3Value("pointLights[1].diffuse", glm::vec3(0.55f, 0.55f, 0.55f));
	m_pShaderManager->setVec3Value("pointLights[1].specular", glm::vec3(0.65f, 0.65f, 0.65f));
}

/***********************************************************
 *  PrepareScene()
 ***********************************************************/
void SceneManager::PrepareScene()
{
	// Load meshes
	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadBoxMesh();
	m_basicMeshes->LoadSphereMesh();

	// Load textures (your uploaded textures)
	CreateGLTexture("textures/Wood bottom texture.jpg", "woodTex");
	CreateGLTexture("textures/chalk board texture.jpg", "chalkTex");
	CreateGLTexture("textures/blue book texture.jpg", "bookBlueTex");
	CreateGLTexture("textures/brown book texture.jpg", "bookBrownTex");
	CreateGLTexture("textures/green book texture.jpg", "bookGreenTex");
	CreateGLTexture("textures/red book texture.jpg", "bookRedTex");

	// Keep existing ones only if those files still exist in your project
	CreateGLTexture("textures/penciltexture1.jpg", "pencilTex");
	CreateGLTexture("textures/cuptexture.jpg", "cupTex");
	CreateGLTexture("textures/appletexture.jpg", "appleTex");

	BindGLTextures();

	// Materials: plane is shinier for specular highlight ("reflection")
	m_objectMaterials.clear();

	OBJECT_MATERIAL planeMat;
	planeMat.tag = "planeMat";
	planeMat.diffuseColor = glm::vec3(1.0f);
	planeMat.specularColor = glm::vec3(0.7f);
	planeMat.shininess = 64.0f;
	m_objectMaterials.push_back(planeMat);

	OBJECT_MATERIAL defaultMat;
	defaultMat.tag = "defaultMat";
	defaultMat.diffuseColor = glm::vec3(1.0f);
	defaultMat.specularColor = glm::vec3(0.2f);
	defaultMat.shininess = 16.0f;
	m_objectMaterials.push_back(defaultMat);
}

/***********************************************************
 *  RenderScene()
 ***********************************************************/
void SceneManager::RenderScene()
{
	// Apply Milestone Five lighting every frame
	SetupSceneLights();

	glm::vec3 scaleXYZ;
	glm::vec3 positionXYZ;

	// -------------------------
	// TABLE TOP (plane) - WOOD TEXTURE
	// -------------------------
	scaleXYZ = glm::vec3(10.0f, 1.0f, 10.0f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, glm::vec3(0.0f));
	SetShaderMaterial("planeMat");
	SetShaderTexture("woodTex");
	SetTextureUVScale(2.0f, 2.0f);
	m_basicMeshes->DrawPlaneMesh();

	// -------------------------
	// BACK WALL (plane) - CHALKBOARD TEXTURE
	// -------------------------
	scaleXYZ = glm::vec3(10.0f, 1.0f, 7.0f);
	SetTransformations(scaleXYZ, 90.0f, 0.0f, 0.0f, glm::vec3(0.0f, 3.5f, -5.0f));
	SetShaderMaterial("defaultMat");
	SetShaderTexture("chalkTex");
	SetTextureUVScale(1.5f, 1.0f);
	m_basicMeshes->DrawPlaneMesh();

	// -------------------------
	// BOOKS (boxes) - TEXTURED
	// -------------------------
	float bookHeight = 0.3f;
	std::string bookTexTags[4] =
	{
		"bookBlueTex",   // bottom
		"bookBrownTex",
		"bookGreenTex",
		"bookRedTex"     // top
	};

	for (int i = 0; i < 4; i++)
	{
		scaleXYZ = glm::vec3(2.5f, bookHeight, 1.8f);
		positionXYZ = glm::vec3(-7.0f, i * bookHeight, -2.0f);

		SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
		SetShaderMaterial("defaultMat");
		SetShaderTexture(bookTexTags[i]);
		SetTextureUVScale(1.0f, 1.0f);

		m_basicMeshes->DrawBoxMesh();
	}

	// -------------------------
	// APPLE (textured sphere)
	// -------------------------
	scaleXYZ = glm::vec3(0.5f);
	positionXYZ = glm::vec3(-7.0f, 1.45f, -2.0f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderMaterial("defaultMat");
	SetShaderTexture("appleTex");
	SetTextureUVScale(1.0f, 1.0f);
	m_basicMeshes->DrawSphereMesh();

	// APPLE STEM (colored cylinder)
	scaleXYZ = glm::vec3(0.05f, 0.2f, 0.05f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ + glm::vec3(0.0f, 0.35f, 0.0f));
	SetShaderMaterial("defaultMat");
	SetShaderColor(0.3f, 0.2f, 0.1f, 1.0f);
	m_basicMeshes->DrawCylinderMesh();

	// -------------------------
	// PENCIL CUP (textured cylinder)
	// -------------------------
	scaleXYZ = glm::vec3(0.8f, 1.5f, 0.8f);
	positionXYZ = glm::vec3(-3.0f, 0.0f, -2.0f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderMaterial("defaultMat");
	SetShaderTexture("cupTex");
	SetTextureUVScale(1.0f, 1.0f);
	m_basicMeshes->DrawCylinderMesh();

	// -------------------------
	// PENCILS (textured cylinders)
	// -------------------------
	for (int i = 0; i < 5; i++)
	{
		scaleXYZ = glm::vec3(0.08f, 2.5f, 0.08f);
		SetTransformations(
			scaleXYZ,
			10.0f + i * 5.0f,
			i * 72.0f,
			0.0f,
			positionXYZ + glm::vec3(0.0f, 0.5f, 0.0f));

		SetShaderMaterial("defaultMat");
		SetShaderTexture("pencilTex");
		SetTextureUVScale(1.0f, 3.0f);
		m_basicMeshes->DrawCylinderMesh();
	}

	// -------------------------
	// ERASERS (boxes)
	// -------------------------
	scaleXYZ = glm::vec3(0.9f, 0.12f, 0.35f);
	SetTransformations(scaleXYZ, 0.0f, -10.0f, 0.0f, glm::vec3(-2.0f, 0.06f, -0.1f));
	SetShaderMaterial("defaultMat");
	SetShaderColor(0.95f, 0.95f, 0.95f, 1.0f);
	m_basicMeshes->DrawBoxMesh();

	scaleXYZ = glm::vec3(0.8f, 0.12f, 0.35f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, glm::vec3(-2.1f, 0.06f, -0.3f));
	SetShaderMaterial("defaultMat");
	SetShaderColor(0.95f, 0.95f, 0.95f, 1.0f);
	m_basicMeshes->DrawBoxMesh();
}