#include "Render.h"
#include "../../Editor/App.h"
#include "../../Editor/Log.h"
#include "Windows.h"
#include "../FileReader.h"
#include "Scene.h"

#include <iostream>
#include <memory>
#include <fstream>
#include <sstream>
#include <string>

// OpenGL
#include <glad/glad.h>
#include <SDL3/SDL.h>

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

//GameObjectt and Components
#include "../GameObject.h"
#include "../Components/TransformComponent.h"
#include "../Components/MeshComponent.h"
#include "../Components/MaterialComponent.h"
#include "../Components/CameraComponent.h"

//Grid
#include "../Grid/Grid.h"

#include "../Frustrum Culling/FrustrumCulling.h"

Engine::Render::Render() : Module() {
	m_name = "render";
}

Engine::Render::~Render() {

}

bool Engine::Render::Awake() {
	SDL_Window* window = App::GetInstance().windows->m_window;
	// OpenGL is context based and thread local
		// Link OpenGL context to SDL, after this you can load OpenGL functions and start rendering
		// Multi-threading -> Define multiple context and make them current
	m_glContext = SDL_GL_CreateContext(window);
	if (!m_glContext)
	{
        LOG("render glcontext failed");
		SDL_DestroyWindow(window);
		SDL_Quit();
		return false;
	}
    LOG("OpenGL linked context to SDL");
	gladLoadGL();

    return true;
}

bool Engine::Render::Start() {
    m_renderSettings = FileReader::GetRenderSettings();
    glViewport(0, 0, m_renderSettings.windowsSizeX, m_renderSettings.windowsSizeY);

    //set current program
    m_shaderProgram = App::GetInstance().shaderManager->GetCurrentProgram().program;

    // Create ModelViewProjection matrix
    m_modelViewProjLocation = glGetUniformLocation(m_shaderProgram, "modelViewProj");
    m_isOutlineLocation = glGetUniformLocation(m_shaderProgram, "isOutline");

    // Rotate the cube over time
    SDL_GetCurrentTime(&App::GetInstance().prevTime);

    CreateFBO(App::GetInstance().windows->m_SCREEN_WIDTH, App::GetInstance().windows->m_SCREEN_HEIGHT, m_frameBufferObject);
    m_sceneWindowSize.x = App::GetInstance().windows->m_SCREEN_WIDTH;
    m_sceneWindowSize.y = App::GetInstance().windows->m_SCREEN_HEIGHT;

    m_projectionMatrix = glm::perspective(glm::radians(m_FOV), static_cast<float>(App::GetInstance().windows->m_SCREEN_WIDTH) / static_cast<float>(App::GetInstance().windows->m_SCREEN_HEIGHT), m_NEAR_PLANE, m_FAR_PLANE);

    m_grid = std::make_unique<Grid>();
    m_debugDraw = new DebugDraw();

    return true;
}

bool Engine::Render::Update() {
    // UPDATE
    Camera& camera = *App::GetInstance().camera;
    CameraComponent* activeCamera = camera.GetActiveCamera();

    m_direction = camera.m_direction;
    m_viewMatrix = activeCamera->m_viewMatrix;
	m_projectionMatrix = activeCamera->m_projectionMatrix;
    // Model Matrix
    m_modelMatrix = camera.m_modelMatrix;
    glm::mat4 modelViewProj = m_projectionMatrix * m_viewMatrix * m_modelMatrix;
    
    // Clear screen color
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);

    // Clear Color Buffer and Depth Buffer
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // RENDER TO TEXTURE
    if (m_shouldRefreshSceneWindow)
    {
        CreateFBO(m_sceneWindowSize.x, m_sceneWindowSize.y, m_frameBufferObject);
        m_shouldRefreshSceneWindow = false;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, m_frameBufferObject.FBO_ID);
    GLenum drawBuffers[] = { GL_COLOR_ATTACHMENT0 };
    glDrawBuffers(1, drawBuffers);

    glViewport(0, 0, m_sceneWindowSize.x, m_sceneWindowSize.y);

    // Enable depth test
    glEnable(GL_DEPTH_TEST);

    // Enable Stencil test
    glEnable(GL_STENCIL_TEST);

    // Clear screen color from render to texture
    glClearColor(0.5f, 0.5f, 0.5f, 1.0f);

    // Clear Color Buffer and Depth Buffer from render to texture
    glStencilMask(0xFF);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    glUseProgram(m_shaderProgram);

    if (m_seeEdges) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }

    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_REPLACE, GL_REPLACE);
    glStencilMask(0x00);
    glUniform1f(m_isOutlineLocation, 0.0f);
    
    //grids matrix
    glm::mat4 gridModel = glm::mat4(1.0f);
    glm::mat4 gridMVP = m_projectionMatrix * m_viewMatrix * gridModel;

    glUniformMatrix4fv(m_modelViewProjLocation, 1, GL_FALSE, glm::value_ptr(gridMVP));

    //draw grid
    glStencilMask(0x00);
    m_grid->Render();
    CameraComponent* toCull = m_cullingCamera ? m_cullingCamera : activeCamera;
    if (toCull->GetFrustrum() == nullptr) m_cullingCamera = activeCamera;
    for (auto gameObject : toCull->GetFrustrum()->GetRenderableGameObjects()) {
        auto* transformComponent = static_cast<TransformComponent*>(gameObject->GetComponent(ComponentType::TRANSFORM));
        auto* meshComponent = static_cast<MeshComponent*>(gameObject->GetComponent(ComponentType::MESH));
        auto* materialComponent = static_cast<MaterialComponent*>(gameObject->GetComponent(ComponentType::MATERIAL));
        if (!transformComponent || !meshComponent || !materialComponent) continue; // core Components that need to exist. We can change this.

        GLuint program = materialComponent->GetShaderProgram().program;
        glUseProgram(program);
        glUniform1f(glGetUniformLocation(program, "isOutline"), 0.0f);

        glm::mat4 world = gameObject->GetWorldMatrix();
        glm::mat4 mvp = m_projectionMatrix * m_viewMatrix * world;
        glUniformMatrix4fv(m_modelViewProjLocation, 1, GL_FALSE, glm::value_ptr(mvp));

        glActiveTexture(GL_TEXTURE0);
        if (materialComponent) {
            glBindTexture(GL_TEXTURE_2D, materialComponent->m_id);
        }
        else {
            glBindTexture(GL_TEXTURE_2D, 0);
        }

        //Render GameObject---
        glBindVertexArray(meshComponent->m_mesh->m_VAO);

        if (materialComponent && materialComponent->m_Texture) {
            materialComponent->m_Texture->Bind(GL_TEXTURE0);
        }

        bool isSelected = gameObject == App::GetInstance().scene->GetSelectedGameObject();

        glStencilMask(isSelected ? 0xFF : 0x00);
        glDrawElements(GL_TRIANGLES, meshComponent->m_mesh->m_Indices.size(), GL_UNSIGNED_INT, nullptr);
        glStencilMask(0x00);

        glBindVertexArray(0);
        if (meshComponent->m_showFaceNormals) {
            gameObject->RenderNormalsPerTriangle();
        }
        if (meshComponent->m_showVertexNormals) {
            gameObject->RenderVertexNormals();
        }

        glBindTexture(GL_TEXTURE_2D, 0);
    }

    auto selected = App::GetInstance().scene->GetSelectedGameObject();
    if (selected) {
        auto* transformComponent = static_cast<TransformComponent*>(selected->GetComponent(ComponentType::TRANSFORM));
        auto* materialComponent = static_cast<MaterialComponent*>(selected->GetComponent(ComponentType::MATERIAL));
        auto* meshComponent = static_cast<MeshComponent*>(selected->GetComponent(ComponentType::MESH));

        if (transformComponent && materialComponent && meshComponent && meshComponent->m_mesh) {
            glm::mat4 model = selected->GetWorldMatrix();
            model = glm::translate(model, meshComponent->GetCenter());
            model = glm::scale(model, glm::vec3(1.1f));
            model = glm::translate(model, -meshComponent->GetCenter());
            glm::mat4 outlineMVP = m_projectionMatrix * m_viewMatrix * model;

            GLuint program = materialComponent->GetShaderProgram().program;
            glUseProgram(program);
            glUniformMatrix4fv(m_modelViewProjLocation, 1, GL_FALSE, glm::value_ptr(outlineMVP));
            glUniform1f(glGetUniformLocation(program, "isOutline"), 1.0f);

            glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
            glDisable(GL_DEPTH_TEST);

            glBindVertexArray(meshComponent->m_mesh->m_VAO);
            glDrawElements(GL_TRIANGLES, meshComponent->m_mesh->m_Indices.size(), GL_UNSIGNED_INT, nullptr);
            glBindVertexArray(0);

            glUniform1f(glGetUniformLocation(program, "isOutline"), 0.0f);
            glStencilFunc(GL_ALWAYS, 1, 0xFF);
            glEnable(GL_DEPTH_TEST);
        }
    }

    if (m_debugDrawActive) {
        m_debugDraw->RenderDebug(App::GetInstance().shaderManager->GetCurrentProgram().program, m_projectionMatrix * m_viewMatrix); //render Octree's node's aabbs, G.Os aabbs and camera frustrum
    }

    // Unbind frame buffer, back to default
    glStencilMask(0x00);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    return true;
}

bool Engine::Render::CleanUp() {

    // Delete VAO, VBO and shader program
    glDeleteVertexArrays(1, &m_VAO);
    glDeleteBuffers(1, &m_VBO);
    glDeleteBuffers(1, &m_EBO);
    glDeleteProgram(m_shaderProgram);

    SDL_GL_DestroyContext(m_glContext);
    SDL_Quit();

    m_grid.release();
    delete m_debugDraw;
    
    return true;
}

void Engine::Render::CreateFBO(int width, int height, FrameBufferObject& frameBufferObject)
{
    /// Generate Frame buffer textures if not done earlier
    if (frameBufferObject.FBO_ID == 0)
    {
        glGenFramebuffers(1, &frameBufferObject.FBO_ID);
        glGenTextures(1, &frameBufferObject.RENDER_TO_TEXTURE_ID);
        glGenRenderbuffers(1, &frameBufferObject.RBO_DEPTH_STENCIL_ID);
    }
    // Bind the frame buffer
    glBindFramebuffer(GL_FRAMEBUFFER, frameBufferObject.FBO_ID);
    // Color texture
    glBindTexture(GL_TEXTURE_2D, frameBufferObject.RENDER_TO_TEXTURE_ID);
    // Setup texture filtering params
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    // Depth/stencil
    glBindRenderbuffer(GL_RENDERBUFFER, frameBufferObject.RBO_DEPTH_STENCIL_ID);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
    // Attach
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, frameBufferObject.RENDER_TO_TEXTURE_ID, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, frameBufferObject.RBO_DEPTH_STENCIL_ID);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        LOG("RenderModule -> CreateFBO(): Frame buffer incomplete");
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
}

void Engine::Render::CreateMesh(MeshComponent& meshComponent, float* vertices, Uint32 vertexBytes, int* indices, GLsizei indexCount)
{
    if (!meshComponent.m_mesh) {
        meshComponent.m_mesh = new Mesh();
    }
    meshComponent.m_index = indexCount;
    
    glGenVertexArrays(1, &meshComponent.m_mesh->m_VAO);

    glGenBuffers(1, &meshComponent.m_mesh->m_VBO);

    glGenBuffers(1, &meshComponent.m_mesh->m_EBO);

    // Bind VAO and VBO
    glBindVertexArray(meshComponent.m_mesh->m_VAO);

    // Link GL_ARRAY_BUFFER to vertices data
    glBindBuffer(GL_ARRAY_BUFFER, meshComponent.m_mesh->m_VBO);
    //glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);
        
    glBufferData(GL_ARRAY_BUFFER, vertexBytes, vertices, GL_STATIC_DRAW);


    // Link GL_ELEMENT_ARRAY_BUFFER to indices data
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, meshComponent.m_mesh->m_EBO);
    //glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(cubeIndices), cubeIndices, GL_STATIC_DRAW);

    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indexCount * sizeof(int), indices, GL_STATIC_DRAW);

    // Define Vertex layout and set attribute index and set UVs
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));

    // Unlink VAO
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}