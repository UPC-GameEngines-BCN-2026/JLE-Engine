#pragma once

#include "../Module.h"
#include "../../Editor/App.h"
#include "Camera.h"
#include "Windows.h"
#include <iostream>
#include <memory>
#include "../settings.h"
#include <string>
// OpenGL
#include <glad/glad.h>
#include <SDL3/SDL.h>

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// ImGui
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_opengl3.h"

#include "ImGuizmo.h"

// Shaders
#include "../Modules/ShaderManager.h"

//DebugDraw
#include "../DebugDraw/DebugDraw.h"

class MeshComponent;
class Grid;
class DebugDraw;

struct FrameBufferObject
{
    GLuint FBO_ID = 0;
    GLuint RENDER_TO_TEXTURE_ID = 0;
    GLuint RBO_DEPTH_STENCIL_ID = 0;

};

namespace Engine {
    class Render : public Module {
    public:
        Render();

        ~Render();

        // Called before render is available
        bool Awake();

        bool Start();

        // Called each loop iteration
        bool Update();

        // Called before quitting
        bool CleanUp();

        //Create a Frame Buffer Object
        void CreateFBO(int width, int height, FrameBufferObject& frameBufferObject);

        //Create a mesh
        void CreateMesh(MeshComponent& meshComponent, float* vertices, Uint32 vertexBytes, int* indices, GLsizei indexCount);

        //PrimitiveManager* GetPrimitiveManager() {
        //    return primitiveManager.get();
        //}

        SDL_GLContext GetGLContext() const {
            return m_glContext;
        }

        void RenderGrid();

        DebugDraw* GetDebugDraw() const { return m_debugDraw; }

        void ToggleEdges() { m_seeEdges = !m_seeEdges; }

        void SetCullingCamera(CameraComponent* cameraComponent) { m_cullingCamera = cameraComponent; }
        CameraComponent* GetCullingCamera() const { return m_cullingCamera; }
        void SetDebugDraw(bool state) { m_debugDrawActive = state; }
        bool GetDebugDrawState() { return m_debugDrawActive; }

    public:
        glm::vec3 m_position = glm::vec3(0.0f, 0.0f, 5.0f);

        glm::vec3 m_x_axis = glm::vec3(1.0f, 0.0f, 0.0f);
        glm::vec3 m_y_axis = glm::vec3(0.0f, 1.0f, 0.0f);
        glm::vec3 m_z_axis = glm::vec3(0.0f, 0.0f, 1.0f);

        glm::vec3 m_direction = glm::vec3(0.0f, 0.0f, 1.0f);

        const float m_sensitivity = 0.5f;
        float m_yaw = -90.0f;
        float m_pitch = 0.0f;

        glm::mat4 m_viewMatrix = glm::lookAt(m_position, m_position + m_z_axis, m_y_axis);
        glm::mat4 m_projectionMatrix;
        glm::mat4 m_modelMatrix = 1.0f;

        FrameBufferObject m_frameBufferObject;
        ImVec2 m_sceneWindowSize; //This is from ImGui it may not belong here
        ImVec2 m_sceneMousePos; //position of the fbo
        //ImVec2 viewportSize;
        bool m_shouldRefreshSceneWindow = false;

    private:
        SDL_GLContext m_glContext;

        Engine::ShaderManager m_shaderManager;
        // Create & compile vertex and fragment shaders
        GLuint m_vertexShader;

        GLuint m_fragmentShader;

        GLuint m_shaderProgram;

        // Projection Matrix
        const float m_FOV = 45.0f;
        const float m_NEAR_PLANE = 0.1f;
        const float m_FAR_PLANE = 100.0f;

        // Create ModelViewProjection matrix
        GLuint m_modelViewProjLocation;
        GLint m_isOutlineLocation;

        // Create VAO & VBO & EBO
        GLuint m_VAO;
        GLuint m_VBO;
        GLuint m_EBO;

        bool m_isRunning = true;

        RenderSettings m_renderSettings;

        bool m_seeEdges = false;

        std::unique_ptr<Grid> m_grid = nullptr;
        DebugDraw* m_debugDraw = nullptr;
        CameraComponent* m_cullingCamera = nullptr;

        bool m_debugDrawActive = false;
    };
}