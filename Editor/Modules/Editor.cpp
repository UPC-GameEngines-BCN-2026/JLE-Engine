#include "Editor.h"
#include "../App.h"
#include "../Log.h"
#include "../../Engine/Modules/Camera.h"
#include "../../Engine/Modules/Render.h"
#include "../../Engine/Modules/Windows.h"
#include "../../Engine/Modules/Input.h"
#include "../../Engine/Modules/TimeManager.h"
#include "../../Engine/FileReader.h"
#include "../Engine/GameObject.h"
#include "ModelLoader.h"
#include "TextureLoader.h"

#include <iostream>

#include <memory>

// OpenGL
#include <glad/glad.h>
#include <SDL3/SDL.h>

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/euler_angles.hpp>

// ImGui
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_opengl3.h"

#include "ImGuizmo.h"

//GameObject
#include "../Engine/Components/MaterialComponent.h"
#include "../Engine/Components/MeshComponent.h"
#include "../Engine/Components/TransformComponent.h"
#include "../Engine/Components/CameraComponent.h"

//Primitives
#include "../Engine/Primitives/Cube.h"
#include "../Engine/Primitives/Icosahedron.h"
#include "../Engine/Primitives/Pyramid.h"
#include "../Engine/Primitives/Cylinder.h"
#include "../Engine/Primitives/Tetrahedron.h"
#include "../Engine/Primitives/Sphere.h"

//Scene
#include "../Engine/Modules/Scene.h"

//Resource
#include "../../Engine/Modules/ResourceManager.h"
#include "Importer.h"
#include "../../Engine/uuid.h"

//Additional C++ Headers
#include <vector>
#include <dxgi1_4.h> //<----- needed to see VRAM values
#include <cpuinfo_x86.h> //<----- needed to check the caps of the cpu
#include <filesystem>

Editor::EditorModule::EditorModule() : Module() {
    m_name = "Editor";
}

Editor::EditorModule::~EditorModule() {

}

bool Editor::EditorModule::Awake() {
    SDL_Window* window = App::GetInstance().windows->m_window;
    SDL_GLContext glContext = App::GetInstance().render->GetGLContext();

    // IMGUI
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
    LOG("ImGui created context");
    // Setup Platform/Renderer backends
    ImGui_ImplSDL3_InitForOpenGL(window, glContext);
    ImGui_ImplOpenGL3_Init();

    m_flags = ImGuiWindowFlags_NoCollapse;// | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    m_editorSettings = FileReader::GetEditorSettings(); //get editor settings before updating
	SetStyle();

    if (SDL_EventEnabled(SDL_EVENT_DROP_FILE))
        LOG("SDL_EVENT_DROP_FILE is enabled");
    else LOG("SDL_EVENT_DROP_FILE is not enabled");

    return true;
}

bool Editor::EditorModule::PreUpdate() {
    //Load drag and dropped model
    if (!m_fileToLoad3D.empty()) {
        ProcessDropFile(m_fileToLoad3D);
        m_fileToLoad3D.clear();
    }
    //Load from change Texture button
    if (!m_fileTextureToChange.empty() && m_textureToChange != nullptr) {
        ChangeSavedTexture();
    }
    //Scene
    if (!m_sceneToLoad.empty()) {
        App::GetInstance().scene->LoadScene(std::filesystem::path(m_sceneToLoad), m_conserveCamera);
        m_sceneToLoad.clear();
        m_conserveCamera = false;
        App::GetInstance().scene->m_setOctree = true;
    }

    const bool* keyboard = SDL_GetKeyboardState(nullptr);
    if (keyboard[SDL_SCANCODE_X]) {
        return false;
    }
    const std::vector<SDL_Event> events = App::GetInstance().input->GetEvents();
    std::string dropFileDir;
    for (const auto& event : events) {
        switch (event.type) {
        case SDL_EVENT_WINDOW_RESIZED:
            int w, h;
            SDL_GetWindowSize(App::GetInstance().windows->m_window, &w, &h);
            ResizeWindows(ImVec2(w, h));
            break;
        case SDL_EVENT_DROP_FILE: {
            dropFileDir = event.drop.data;
            LOG("Recieved path: " + dropFileDir);
            std::filesystem::path source = dropFileDir;
            std::filesystem::path destination = "Assets" / source.filename();
            if (!std::filesystem::exists(destination)) {
                std::filesystem::copy_file(source, destination);
                LOG("File copied to Assets: " + destination.string());
            }
            else {
                LOG("File already exists in Assets: " + destination.string());
            }
            ProcessDropFile(dropFileDir);
            dropFileDir.clear();
            break;
        }
        default:
            break;
        }
    }
    return true;
}

bool Editor::EditorModule::PostUpdate() {

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    ImGuizmo::BeginFrame();

    ImGui::DockSpaceOverViewport();

    SDL_Window* window = App::GetInstance().windows->m_window;
    const bool gizmoActive = ImGuizmo::IsOver() || ImGuizmo::IsUsing();
    if (gizmoActive)
    {
        m_flags |= ImGuiWindowFlags_NoMove;
    }
    if (m_editorSettings.showScene) {

        ImGui::Begin("Scene", nullptr, m_flags);
        AddWindow("Scene");
        ImVec2 cursorScreenPos = ImGui::GetCursorScreenPos();
        App::GetInstance().render->m_sceneMousePos = {cursorScreenPos.x, cursorScreenPos.y};
        ImVec2 newSceneWindowSize = ImGui::GetContentRegionAvail();
        App::GetInstance().render->m_shouldRefreshSceneWindow = (newSceneWindowSize.x != App::GetInstance().render->m_sceneWindowSize.x || newSceneWindowSize.y != App::GetInstance().render->m_sceneWindowSize.y);
        App::GetInstance().render->m_sceneWindowSize = newSceneWindowSize;
        ImGui::Image(App::GetInstance().render->m_frameBufferObject.RENDER_TO_TEXTURE_ID, newSceneWindowSize, ImVec2(0, 1), ImVec2(1, 0));
        App::GetInstance().input->m_isHoveringScene = ImGui::IsWindowHovered(0);
        glDisable(GL_DEPTH_TEST);
        ImGuizmo::SetRect(cursorScreenPos.x, cursorScreenPos.y, newSceneWindowSize.x, newSceneWindowSize.y);
        ImGuizmo::SetDrawlist();

        //Guizmo transforms
        GameObject* selectedObject = App::GetInstance().scene->GetSelectedGameObject();
        if (selectedObject != nullptr) {
            auto* transform = static_cast<TransformComponent*>(selectedObject->GetComponent(ComponentType::TRANSFORM));
            if (transform != nullptr) {
                glm::mat4 parentWorld = selectedObject->m_parent ? selectedObject->m_parent->GetWorldMatrix() : glm::mat4(1.0f);
                glm::mat4 world = parentWorld * transform->m_modelMat;

                if (ImGuizmo::Manipulate(glm::value_ptr(App::GetInstance().render->m_viewMatrix), glm::value_ptr(App::GetInstance().render->m_projectionMatrix), m_currentOperation, ImGuizmo::WORLD, glm::value_ptr(world))) {
                    glm::mat4 newLocal = glm::inverse(parentWorld) * world;
                    selectedObject->ApplyTransformation(newLocal);
                    App::GetInstance().scene->ResetOctree();
                }
            }
        }
        glEnable(GL_DEPTH_TEST);
        ImGui::End();
    }

    if (m_editorSettings.showConsole) {
        App::GetInstance().log.DrawConsole();
    }

    // Header Menu Bar
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Exit")) {
                return false;
            }
            if (ImGui::MenuItem("Import 3D")) {
                FileExplorerFor3D();
            }
            if (ImGui::MenuItem("Save Scene")) {
                App::GetInstance().importer->ImportSceneToJsonFile(*App::GetInstance().scene, "CurrentJLEScene");
            }
            if (ImGui::MenuItem("Load Scene")) {
                FileExplorerForScene();
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("View")) {
            if (ImGui::MenuItem("Configuraton Window")) {
                m_editorSettings.showConfig = !m_editorSettings.showConfig;
                FileReader::SetEditorSettings(m_editorSettings);
            }
            if (ImGui::MenuItem("Scene")) {
                m_editorSettings.showScene = !m_editorSettings.showScene;
                FileReader::SetEditorSettings(m_editorSettings);
            }
            if (ImGui::MenuItem("Inspector")) {
                m_editorSettings.showInspector = !m_editorSettings.showInspector;
                FileReader::SetEditorSettings(m_editorSettings);
            }
            if (ImGui::MenuItem("Console")) {
                m_editorSettings.showConsole = !m_editorSettings.showConsole;
                FileReader::SetEditorSettings(m_editorSettings);
            }
            if (ImGui::MenuItem("Hierarchy")) {
                m_editorSettings.showHierarchy = !m_editorSettings.showHierarchy;
                FileReader::SetEditorSettings(m_editorSettings);
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Help")) {
            if (ImGui::MenuItem("Github Documentation")) {
                SDL_OpenURL("https://github.com/UPC-GameEngines-BCN-2026/JLE-Engine#jle-engine");
            }
            if (ImGui::MenuItem("Report a Bug")) {
                SDL_OpenURL("https://github.com/UPC-GameEngines-BCN-2026/JLE-Engine/issues");
            }
            if (ImGui::MenuItem("Download Latest:")) {
                SDL_OpenURL("https://github.com/UPC-GameEngines-BCN-2026/JLE-Engine/releases");
            }
            if (ImGui::MenuItem("About")) {
                m_editorSettings.showAbout = true;
                FileReader::SetEditorSettings(m_editorSettings);
            }
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }

    ImGui::Begin("Time control");
    ImGui::BeginGroup();
    ImGui::SameLine();
    if (ImGui::Button("Play", { 40,40 })) {
        App::GetInstance().timeManager->Continue();
        App::GetInstance().importer->ImportSceneToJsonFile(*App::GetInstance().scene.get(), "SceneSave");
    }
    ImGui::SameLine();
    if (ImGui::Button("Pause", { 40,40 })) {
        App::GetInstance().timeManager->Pause();
    }
    ImGui::SameLine();
    if (ImGui::Button("Stop ", { 40,40 })) {
        App::GetInstance().timeManager->Reset();
        SetSceneToLoad("Assets/Scenes/SceneSave.jleScene");
        m_conserveCamera = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Play one frame", { 120,40 })) {
        App::GetInstance().timeManager->PlayOneFrame();
    }
    ImGui::EndGroup();
    ImGui::End();

    //about us window with license and credits
    if (m_editorSettings.showAbout)
    {
        ImGui::Begin("About", &m_editorSettings.showAbout);
        FileReader::SetEditorSettings(m_editorSettings);
        AddWindow("About");

        ImGui::Text("JLE Engine v0.1");
        ImGui::Text("Welcome to the glorious JLE Engine, JLE stands for Jia, Luying and Erik.");
        ImGui::Text("By Group 1: Jia Hao Zhao Deng, Luying Bao Cheng and Erik Argemí Chinchilla");
        ImGui::TextUnformatted(R"(3rd Party Libraries Used:
            - glm 3.5.1
            - sdl3 3.5.1
            - opengl 3.5.1
            - imgui 1.93.0
            - imguizmo 2.2.9
            - assimp 6.0.5
            - DevIL 1.8.0
            )");
        ImGui::TextUnformatted(R"(MIT License

            Copyright (c) 2026 Jia Hao Zhao Deng & Luying Bao Cheng & Erik Argemí Chinchilla

            Permission is hereby granted, free of charge, to any person obtaining a copy
            of this software and associated documentation files (the "Software"), to deal
            in the Software without restriction, including without limitation the rights
            to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
            copies of the Software, and to permit persons to whom the Software is
            furnished to do so, subject to the following conditions:

            The above copyright notice and this permission notice shall be included in all
            copies or substantial portions of the Software.

            THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
            IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
            FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
            AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
            LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
            OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
            SOFTWARE.)");
        ImGui::End();
    }

    //Configuration window
    if (m_editorSettings.showConfig) {
        ImGui::Begin("Configuration window", nullptr, m_flags);
        AddWindow("Configuration window");
        if (ImGui::CollapsingHeader("Application")) {
            ImGui::Text("JLE-Engine");
            ImGui::Text("UPC CITM");

            int max_fps_int = App::GetInstance().max_fps;
            ImGui::SliderInt("Max FPS", &max_fps_int, 0, 120, ImGuiSliderFlags(ImGuiSliderFlags_None));
            App::GetInstance().max_fps = max_fps_int;

            char title[30];
            sprintf_s(title, 30, "Framerate %.f", App::GetInstance().fps_log[App::GetInstance().fps_log.size() - 1]);
            ImGui::PlotHistogram("##framerate", &App::GetInstance().fps_log[0], App::GetInstance().fps_log.size(), 0, title, 0.0f, 120.0f, ImVec2(310, 100));
            sprintf_s(title, 30, "Milliseconds %.f", App::GetInstance().ms_log[App::GetInstance().ms_log.size() - 1]);
            ImGui::PlotHistogram("##milliseconds", &App::GetInstance().ms_log[0], App::GetInstance().ms_log.size(), 0, title, 0.0f, 40.0f, ImVec2(310, 100));
        }
        if (ImGui::CollapsingHeader("Window")) {
            RenderSettings renderSettings = FileReader::GetRenderSettings();

            ImGui::SliderFloat("Brightness", &m_brightness, 0.1, 1.0, ImGuiSliderFlags(ImGuiSliderFlags_None));

            static int currentSize = 1;
            if (ImGui::Combo("Window sizes", &currentSize, m_windowSizes, GLM_COUNTOF(m_windowSizes))) {
                SDL_SetWindowSize(window, m_windowSizesValues[currentSize].x, m_windowSizesValues[currentSize].y);
                glViewport(0, 0, m_windowSizesValues[currentSize].x, m_windowSizesValues[currentSize].y);
                renderSettings.windowsSizeX = m_windowSizesValues[currentSize].x;
                renderSettings.windowsSizeY = m_windowSizesValues[currentSize].y;
                FileReader::SetRenderSettings(renderSettings);
            }

            ImGui::Text("Refresh rate: %i", (int)App::GetInstance().fps);

            if (ImGui::Checkbox("Fullscreen", &m_windowSettings.fullScreen)) {
                SDL_SetWindowFullscreen(window, m_windowSettings.fullScreen);
                FileReader::SetWindowSettings(m_windowSettings);
            }

            if (ImGui::Checkbox("Resizable", &m_windowSettings.resizable)) {
                SDL_SetWindowResizable(window, m_windowSettings.resizable);
                FileReader::SetWindowSettings(m_windowSettings);
            }

            if (ImGui::Checkbox("Borderless", &m_windowSettings.borderless)) {
                SDL_SetWindowBordered(window, !m_windowSettings.borderless);
                FileReader::SetWindowSettings(m_windowSettings);
            }
        }
        if (ImGui::CollapsingHeader("Hardware")) {
            //get info from the cpu
            const cpu_features::X86Features features = cpu_features::GetX86Info().features;
            std::string capsCPU = GetCapsFromCpu(features);
            m_pFactory.reset();
            m_adapter.reset();

            HRESULT hr = CreateDXGIFactory1(__uuidof(IDXGIFactory4), (void**)&m_pFactory);
            m_pFactory->EnumAdapters(0, reinterpret_cast<IDXGIAdapter**>(&m_adapter));
            m_pFactory->Release();
            DXGI_QUERY_VIDEO_MEMORY_INFO videoMemoryInfo;
            m_adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &videoMemoryInfo);
            m_adapter->Release();
            size_t usedVRAM = videoMemoryInfo.CurrentUsage / 1024 / 1024;
            //end of stack overflow copy-paste
            size_t availableVRAM = videoMemoryInfo.AvailableForReservation / 1024 / 1024;
            size_t budgetVRAM = videoMemoryInfo.Budget / 1024 / 1024;
            size_t reservedVRAM = videoMemoryInfo.CurrentReservation / 1024 / 1024;

            ImGui::Separator();
            ImGui::Text("CPUs: %i (Cache: %ikb)", SDL_GetNumLogicalCPUCores(), SDL_GetCPUCacheLineSize());
            int systemRAM = SDL_GetSystemRAM();
            ImGui::Text("System RAM: %.2f %s", (systemRAM > 1024) ? (float)systemRAM / 1024 : (float)systemRAM, (systemRAM > 1024) ? "Gb" : "Mb");
            ImGui::Text("Caps: %s", capsCPU.c_str());
            ImGui::Separator();
            ImGui::Text("Vendor: %s", glGetString(GL_VENDOR));
            ImGui::Text("Brand: %s", glGetString(GL_RENDERER));
            ImGui::Text("VRAM budget: %.2f %s", (budgetVRAM > 1024) ? (float)budgetVRAM / 1024 : (float)budgetVRAM, (budgetVRAM > 1024) ? "Gb" : "Mb");
            ImGui::Text("VRAM usage: %.2f %s", (usedVRAM > 1024) ? (float)usedVRAM / 1024 : (float)usedVRAM, (usedVRAM > 1024) ? "Gb" : "Mb");
            ImGui::Text("VRAM available: %.2f %s", (availableVRAM > 1024) ? (float)availableVRAM / 1024 : (float)availableVRAM, (availableVRAM > 1024) ? "Gb" : "Mb");
            ImGui::Text("VRAM reserved: %.2f %s", (reservedVRAM > 1024) ? (float)reservedVRAM / 1024 : (float)reservedVRAM, (reservedVRAM > 1024) ? "Gb" : "Mb");

        }
        if (ImGui::CollapsingHeader("Camera")) {
            if (ImGui::Button("Create Camera")) {
                App::GetInstance().scene->AddGameObject(App::GetInstance().scene->CreateCamera({ 0,0,0 }, "Camera"));
                LOG("Camera created.\n");
            }
            if (ImGui::CollapsingHeader("Camera Movement Settings")) {
                Engine::Camera& camera = *App::GetInstance().camera;
                ImGui::SliderFloat("Movement Speed", &camera.m_movementSpeed, 0.1, 15.0, ImGuiSliderFlags(ImGuiSliderFlags_None));
                ImGui::SliderFloat("Mouse Sensitivity", &camera.m_sensitivity, 0.1, 2.0, ImGuiSliderFlags(ImGuiSliderFlags_None));
                ImGui::SliderFloat("Panning Sensitivity", &camera.m_panningSensitivity, 0.01, 1.0, ImGuiSliderFlags(ImGuiSliderFlags_None));

                if (ImGui::Button("Reset To Default Values")) {
                    camera.m_movementSpeed = 5.0f;
                    camera.m_sensitivity = 0.5f;
                    camera.m_panningSensitivity = 0.1f;
                }
            }
        }
        if (ImGui::CollapsingHeader("Primitives")) {
            if (ImGui::Button("Icosahedron")) {
                App::GetInstance().scene->AddGameObject(App::GetInstance().scene->CreatePrimitive(Icosahedron(), { 0,0,0 }, "Icosahedron"));
                LOG("Icosahdron created.\n");
            }
            if (ImGui::Button("Cube")) {
                App::GetInstance().scene->AddGameObject(App::GetInstance().scene->CreatePrimitive(Cube(), { 0,0,0 }, "Cube"));
                LOG("Cube created.\n");
            }
            if (ImGui::Button("Pyramid")) {
                App::GetInstance().scene->AddGameObject(App::GetInstance().scene->CreatePrimitive(Pyramid(), { 0,0,0 }, "Pyramid"));
                LOG("Pyramid created.\n");
            }
            if (ImGui::Button("Sphere")) {
                App::GetInstance().scene->AddGameObject(App::GetInstance().scene->CreatePrimitive(Sphere(), { 0,0,0 }, "Sphere"));
                LOG("Sphere created.\n");
            }
            if (ImGui::Button("Cylinder")) {
                App::GetInstance().scene->AddGameObject(App::GetInstance().scene->CreatePrimitive(Cylinder(), { 0,0,0 }, "Cylinder"));
                LOG("Cylinder created.\n");
            }
            if (ImGui::Button("Tetrahedron")) {
                App::GetInstance().scene->AddGameObject(App::GetInstance().scene->CreatePrimitive(Tetrahedron(), { 0,0,0 }, "Tetrahedron"));
                LOG("Tetrahedron created.\n");
            }
        }
        if (ImGui::CollapsingHeader("Debug")) {
            if (ImGui::Button("Debug draw")) {
                bool state = !App::GetInstance().render->GetDebugDrawState();
                App::GetInstance().render->SetDebugDraw(state);
                LOG("Icosahdron created.\n");
            }
            if (ImGui::Button("Scan Assets")) {
                ScansAssets();
            }
            if (ImGui::Button("Delete GameObject")) {
                App::GetInstance().scene->DeleteGameObject(App::GetInstance().scene->GetSelectedGameObject());
            }
        }
        if (ImGui::CollapsingHeader("Game time")) {
            float gameTimeScale = App::GetInstance().timeManager->GetGameTimeScale();
            ImGui::SliderFloat("Game Time Speed", &gameTimeScale, 0.1, 15.0, ImGuiSliderFlags(ImGuiSliderFlags_None));
            App::GetInstance().timeManager->SetGameTimeScale(gameTimeScale);

            ImGui::Text("Game run time: %f", App::GetInstance().timeManager->GetGameTime());
            ImGui::Text("Game dt: %f", App::GetInstance().timeManager->GetGameDeltaTime());
        }
        if (ImGui::CollapsingHeader("Libraries Used")) {
            ImGui::TextUnformatted(R"(3rd Party Libraries Used:
- glm 3.5.1
- sdl3 3.5.1
- opengl 3.5.1
- imgui 1.93.0
- imguizmo 2.2.9
- assimp 6.0.5
- DevIL 1.8.0
            )");
        }
        ImGui::End();
    }
    //Hierarchy
    if (m_editorSettings.showHierarchy) {
        if (ImGui::Begin("Hierarchy")) {
            if (ImGui::BeginPopupContextItem()) {
                if (ImGui::Button("Add empty")) {
                    m_pendingToAdd = std::make_unique<GameObject>("Empty");
                    m_pendingToAdd->CreateComponents({ ComponentType::TRANSFORM });
                    App::GetInstance().scene->AddGameObject(m_pendingToAdd);
                }

                ImGui::EndPopup();
            }

            ShowGameObjectHierarchy(App::GetInstance().scene->GetRootGameObject());
        }
        ImGui::End();
        if (m_pendingReparentChild && m_pendingReparentParent) {
            ReparentGameObject(m_pendingReparentChild, m_pendingReparentParent);
            m_pendingReparentChild = nullptr;
            m_pendingReparentParent = nullptr;
        }
        if (m_pendingToDelete) {
            if (m_pendingToDelete == App::GetInstance().scene->GetSelectedGameObject()) {
                App::GetInstance().scene->SetSelectedGameObject(nullptr);
            }
            DeleteGameObject(m_pendingToDelete);
            m_pendingToDelete = nullptr;
        }
        if (m_pendingToAdd) {
            App::GetInstance().scene->AddGameObject(std::move(m_pendingToAdd));
            m_pendingToAdd = nullptr;
        }
        if (m_pendingToAddChild) {
            m_pendingToAddChildTo->AddChild(std::move(m_pendingToAddChild));
            m_pendingToAddChild = nullptr;
            m_pendingToAddChildTo = nullptr;
        }
    }

    //Inspector window
    if (m_editorSettings.showInspector) {
        if (ImGui::Begin("Inspector")) {
            //need the scene to get the currently selected gameobject
            GameObject* selectedObject = App::GetInstance().scene->GetSelectedGameObject();

            if (selectedObject != nullptr) {
                ImGui::Text("Name: %s", selectedObject->m_name.c_str());
                auto* transform = static_cast<TransformComponent*>(selectedObject->GetComponent(ComponentType::TRANSFORM));

                if (transform != nullptr) {
                    bool transformChanged = false;

                    ImGui::Text("TRANSFORM");
                    ImGui::SliderFloat("Transform Increments", &m_transformIncrements, 0.1f, 5.0f);
                    ImGui::Separator();

                    ImGui::Text("Position");
                    if (ImGui::DragFloat3("P", &transform->m_position.x, m_transformIncrements)) {
                        transformChanged = true;
                    }

                    ImGui::Text("Rotation");
                    if (ImGui::DragFloat3("R", &transform->m_rotation.x, m_transformIncrements)) {
                        transform->SetRotationEuler(transform->m_rotation);
                        transformChanged = true;
                    }

                    ImGui::Text("Scale");
                    if (ImGui::DragFloat3("S", &transform->m_scale.x, m_transformIncrements, 0.01f, 9999.0f)) {
                        transformChanged = true;
                    }

                    ImGui::Separator();

                    if (ImGui::Button("RESET TO DEFAULT"))
                    {
                        transform->m_position = glm::vec3(0.0f);
                        transform->SetRotationEuler(glm::vec3(0.0f));
                        transform->m_scale = glm::vec3(1.0f);

                        transformChanged = true;
                    }

                    if (transformChanged) {
                        transform->Update();
                        App::GetInstance().scene->ResetOctree();
                    }
                }
                // Mesh information
                if (ImGui::CollapsingHeader("MESH", ImGuiTreeNodeFlags_DefaultOpen)) {
                    auto* meshComponent = static_cast<MeshComponent*>(selectedObject->GetComponent(ComponentType::MESH));
                    if (meshComponent && meshComponent->m_mesh) {
                        Mesh& mesh = *meshComponent->m_mesh;

                        ImGui::Text("Vertices: %i", mesh.m_Positions.size());
                        ImGui::Text("Normals: %i", mesh.m_vertexNormals.size());
                        ImGui::Text("Indices: %i", mesh.m_Indices.size());
                        //ImGui::Text("Submeshes: %i", mesh.m_Meshes.size());
                        //ImGui::Text("Textures: %i", mesh.m_Textures.size());

                        ImGui::Text("");

                        ImGui::Checkbox("Show Vertex Normals", &meshComponent->m_showVertexNormals);
                        ImGui::Checkbox("Show Face Normals", &meshComponent->m_showFaceNormals);
                    }
                    else {
                        if (ImGui::Button("Create mesh component")) {
                            selectedObject->CreateComponents({ ComponentType::MESH });
                        }
                    }
                }

                if (ImGui::CollapsingHeader("MATERIAL", ImGuiTreeNodeFlags_DefaultOpen)) {
                    auto* materialComponent = static_cast<MaterialComponent*>(selectedObject->GetComponent(ComponentType::MATERIAL));
                    if (materialComponent) {
                        ImGui::Checkbox("Checkers Texture", &materialComponent->m_checkersTexture);
                        if (materialComponent->m_checkersTexture != materialComponent->m_changeToCheckers) {
                            if (materialComponent->m_checkersTexture) {
                                App::GetInstance().textureLoader->LoadCheckers(materialComponent->m_Texture);
                            }
                            else {
                                App::GetInstance().textureLoader->ReturnFromCheckers(materialComponent->m_Texture);
                            }
                        }
                        materialComponent->m_changeToCheckers = materialComponent->m_checkersTexture;

                        if (ImGui::Button("Change Texture")) {
                            FileExplorerTextures();
                            m_textureToChange = materialComponent->m_Texture;
                        }
                        if (materialComponent->m_Texture == NULL) {
                            ImGui::Text("No Texture path in this channel");
                            ImGui::Separator();
                        }
                        else {
                            ImGui::Text("Texture path: %s", materialComponent->m_Texture->m_fileName.c_str());
                            ImGui::Text("Texture size: %i", materialComponent->m_Texture->m_byteSize, " bytes");
                            ImGui::Separator();
                        }
                    }
                    else {
                        if (ImGui::Button("Create material component")) {
                            selectedObject->CreateComponents({ ComponentType::MATERIAL });
                        }
                    }


                }
                // Camera information
                auto* cameraComponent = static_cast<CameraComponent*>(selectedObject->GetComponent(ComponentType::CAMERA));
                if (cameraComponent) {
                    if (ImGui::CollapsingHeader("CAMERA", ImGuiTreeNodeFlags_DefaultOpen)) {
                        ImGui::Text("Camera be Selected");
                        ImGui::SliderFloat("FOV", &cameraComponent->m_fov, 0.1, 360.0, ImGuiSliderFlags(ImGuiSliderFlags_None));
                        ImGui::SliderFloat("Near Plane", &cameraComponent->m_nearPlane, 0.1, 1000.0, ImGuiSliderFlags(ImGuiSliderFlags_None));
                        ImGui::SliderFloat("Far Plane", &cameraComponent->m_farPlane, 0.1, 1000.0, ImGuiSliderFlags(ImGuiSliderFlags_None));

                        if (ImGui::Button("Set Active Camera")) {
                            Engine::Camera& camera = *App::GetInstance().camera;
                            camera.SetActiveCamera(cameraComponent);
                        }
                        if (ImGui::Button("Set Culling Camera")) {
                            App::GetInstance().render->SetCullingCamera(cameraComponent);
                        }
                    }
                }
                else {
                    if (ImGui::Button("Create camera component")) {
                        selectedObject->CreateComponents({ ComponentType::CAMERA });
                    }
                }
            }
            else {
                ImGui::Text("No object selected.");
            }
        }
        ImGui::End();
    }
    if (m_editorSettings.showAssets) {
        if (ImGui::Begin("Assets")) {
            ShowAssetFolderTree(m_root);
        }
        ImGui::End();

        if (!m_pendingAssetToDelete.empty()) {
            std::error_code error;
            if (std::filesystem::remove(m_pendingAssetToDelete, error)) {
                LOG("Asset deleted: " + m_pendingAssetToDelete.string());
                ScansAssets();
            }
            else {
                LOG("Cannot delete asset: " + m_pendingAssetToDelete.string());
            }
            m_pendingAssetToDelete.clear();
        }
    }
    if (ImGui::Begin("Loaded Resources (beta)")) {
        const auto& loadedResources = App::GetInstance().resourceManager->GetLoadedResources();
        for (auto const& resource : loadedResources) {
            if (resource.second->GetType() == ResourceType::TEXTURE) {
                ImGui::Text("Type: Texture");
                ImGui::Text("ID: %s", resource.first.c_str());
                ImGui::Text("Reference count: %d", resource.second->GetReferenceCount());
                ImGui::Separator();
            }
            else if (resource.second->GetType() == ResourceType::MESH) {
                ImGui::Text("Type: Mesh");
                ImGui::Text("ID: %s", resource.first.c_str());
                ImGui::Text("Reference count: %d", resource.second->GetReferenceCount());
                ImGui::Separator();
            }
            else {
                ImGui::Text("Type: Unknown");
                ImGui::Text("ID: %s", resource.first.c_str());
                ImGui::Text("Reference count: %d", resource.second->GetReferenceCount());
                ImGui::Separator();
            }

        }

    }
    ImGui::End();
    // Dark block for brightness
    float opacity = 1.0f - m_brightness;
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::GetForegroundDrawList(viewport)->AddRectFilled(viewport->Pos, ImVec2(viewport->Pos.x + viewport->Size.x, viewport->Pos.y + viewport->Size.y), IM_COL32(0, 0, 0, (int)(opacity * 255.0f)));

    // Render ImGui
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    //ImGui::EndFrame();
    // Swap window
    SDL_GL_SwapWindow(window);

    return true;
}

bool Editor::EditorModule::CleanUp() {
    // Deinit ImGui
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    return true;
}

void Editor::EditorModule::AddWindow(std::string newWindow) {
    for (const auto& window : m_windows) {
        if (window == newWindow) return;
    }
    m_windows.emplace_back(newWindow);
}

void Editor::EditorModule::ResizeWindows(ImVec2 windowSize) {
    m_currentWindowSize = windowSize;
    for (auto& window : m_windows) {
        RescaleWindow(window);
    }
    m_prevWindowsSize = m_currentWindowSize;
}

//privates

//Changes appearance of Editor
void Editor::EditorModule::SetStyle() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.Alpha = 1.0;
    style.WindowRounding = 3;
    style.GrabRounding = 1;
    style.GrabMinSize = 20;
    style.FrameRounding = 3;

    style.Colors[ImGuiCol_Text] = ImVec4(0.50f, 1.00f, 1.00f, 1.00f);
    style.Colors[ImGuiCol_TextDisabled] = ImVec4(0.00f, 0.40f, 0.41f, 1.00f);
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.00f, 0.00f, 0.00f, 1.00f);
    style.Colors[ImGuiCol_Border] = ImVec4(0.00f, 1.00f, 1.00f, 0.65f);
    style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    style.Colors[ImGuiCol_FrameBg] = ImVec4(0.44f, 0.80f, 0.80f, 0.18f);
    style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.44f, 0.80f, 0.80f, 0.27f);
    style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.44f, 0.81f, 0.86f, 0.66f);
    style.Colors[ImGuiCol_TitleBg] = ImVec4(0.14f, 0.18f, 0.21f, 0.73f);
    style.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.00f, 0.00f, 0.00f, 0.54f);
    style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.00f, 1.00f, 1.00f, 0.27f);
    style.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.20f);
    style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.22f, 0.29f, 0.30f, 0.71f);
    style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.00f, 1.00f, 1.00f, 0.44f);
    style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.00f, 1.00f, 1.00f, 0.74f);
    style.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
    style.Colors[ImGuiCol_CheckMark] = ImVec4(0.00f, 1.00f, 1.00f, 0.68f);
    style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.00f, 1.00f, 1.00f, 0.36f);
    style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.00f, 1.00f, 1.00f, 0.76f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.00f, 0.65f, 0.65f, 0.46f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.01f, 1.00f, 1.00f, 0.43f);
    style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.00f, 1.00f, 1.00f, 0.62f);
    style.Colors[ImGuiCol_Header] = ImVec4(0.00f, 1.00f, 1.00f, 0.33f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.00f, 1.00f, 1.00f, 0.42f);
    style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.00f, 1.00f, 1.00f, 0.54f);
    style.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.00f, 1.00f, 1.00f, 0.54f);
    style.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.00f, 1.00f, 1.00f, 0.74f);
    style.Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
    style.Colors[ImGuiCol_PlotLines] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
    style.Colors[ImGuiCol_PlotLinesHovered] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
    style.Colors[ImGuiCol_PlotHistogram] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
    style.Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
    style.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.00f, 1.00f, 1.00f, 0.22f);

    //ImGuiIO& io = ImGui::GetIO();
    //io.Fonts->AddFontFromFileTTF("../../Data/Fonts/VT323-Regular.ttf", 16);
}


void Editor::EditorModule::RescaleWindow(std::string window) {
    ImGuiWindow* win = ImGui::FindWindowByName(window.c_str());
    if (!win) return;

    float scaleX = (float)m_currentWindowSize.x / (float)m_prevWindowsSize.x;
    float scaleY = (float)m_currentWindowSize.y / (float)m_prevWindowsSize.y;

    ImVec2 newPos(win->Pos.x * scaleX, win->Pos.y * scaleY);
    ImVec2 newSize(win->Size.x * scaleX, win->Size.y * scaleY);

    ImGui::SetWindowPos(window.c_str(), newPos, ImGuiCond_Always);
    ImGui::SetWindowSize(window.c_str(), newSize, ImGuiCond_Always);
}

std::string Editor::EditorModule::GetCapsFromCpu(const cpu_features::X86Features& features) {
    std::string listOfFeatures = "";
    if (features.sse) { listOfFeatures += "SSE, "; }
    if (features.sse2) { listOfFeatures += "SSE2, "; }
    if (features.sse3) { listOfFeatures += "SSE3, "; }
    if (features.ssse3) { listOfFeatures += "SSSE3, "; }
    if (features.sse4_1) { listOfFeatures += "SSE4.1, "; }
    if (features.sse4_2) { listOfFeatures += "SSE4.2, "; }
    if (features.avx) { listOfFeatures += "AVX, "; }
    if (features.avx2) { listOfFeatures += "AVX2, "; }
    if (features.avx512f) { listOfFeatures += "AVX-512F, "; }
    if (features.avx512cd) { listOfFeatures += "AVX-512CD, "; }
    if (features.avx512er) { listOfFeatures += "AVX-512ER, "; }
    if (features.avx512pf) { listOfFeatures += "AVX-512PF, "; }
    if (features.avx512vl) { listOfFeatures += "AVX-512VL, "; }
    if (features.avx512dq) { listOfFeatures += "AVX-512DQ, "; }
    if (features.avx512bw) { listOfFeatures += "AVX-512BW, "; }
    if (features.avx512ifma) { listOfFeatures += "AVX-512IFMA, "; }
    if (features.avx512vbmi) { listOfFeatures += "AVX-512VBMI, "; }
    if (features.avx512_4vnniw) { listOfFeatures += "AVX-512 4VNNIW, "; }
    if (features.avx512_4fmaps) { listOfFeatures += "AVX-512 4FMAPS, "; }
    if (features.avx512vpopcntdq) { listOfFeatures += "AVX-512VPOPCNTDQ, "; }
    if (features.avx512vnni) { listOfFeatures += "AVX-512VNNI, "; }
    if (features.avx512vbmi2) { listOfFeatures += "AVX-512VBMI2, "; }
    if (features.avx512bitalg) { listOfFeatures += "AVX-512BITALG, "; }
    if (features.avx512_vp2intersect) { listOfFeatures += "AVX-512 VP2INTERSECT, "; }
    listOfFeatures.pop_back();
    listOfFeatures.pop_back();
    return listOfFeatures;
}

void Editor::EditorModule::HandleDragDrop(GameObject* gameObject) {
    if (ImGui::BeginDragDropSource()) {
        GameObject* draggedObject = gameObject;

        ImGui::SetDragDropPayload("GAMEOBJECT", &draggedObject, sizeof(GameObject*));
        ImGui::Text("%s", gameObject->m_name.c_str());

        ImGui::EndDragDropSource();
    }

    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECT")) {
            GameObject* droppedObject = *(GameObject**)payload->Data;

            if (droppedObject != gameObject) {
                if (!gameObject->IsDescendantOf(droppedObject)) {
                    m_pendingReparentChild = droppedObject;
                    m_pendingReparentParent = gameObject;
                }
            }
        }

        ImGui::EndDragDropTarget();
    }
}

void Editor::EditorModule::ShowGameObjectHierarchy(GameObject* gameObject) {
    ImGui::PushID(gameObject);

    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;

    if (!gameObject->HasChildren()) {
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    }
    if (gameObject == App::GetInstance().scene->GetSelectedGameObject()) {
        flags |= ImGuiTreeNodeFlags_Selected;
    }

    bool open = ImGui::TreeNodeEx(gameObject->m_name.c_str(), flags);

    if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {
        App::GetInstance().scene->SetSelectedGameObject(gameObject);

        auto& camera = *App::GetInstance().camera;
        auto* cameraComponent = static_cast<CameraComponent*>(gameObject->GetComponent(ComponentType::CAMERA));
        auto* transform = static_cast<TransformComponent*>(gameObject->GetComponent(ComponentType::TRANSFORM));
        if (transform != nullptr && cameraComponent != camera.GetActiveCamera()) {
            camera.m_orbitCentre = transform->m_position;
        }
    }

    if(ImGui::BeginPopupContextItem()) {
        if (ImGui::Button("Delete")) {
            m_pendingToDelete = gameObject;
            ImGui::CloseCurrentPopup();
        }
        if (ImGui::Button("Create children")) { 
            m_pendingToAddChild = std::make_unique<GameObject>("Empty children");
            m_pendingToAddChild->CreateComponents({ ComponentType::TRANSFORM });
            m_pendingToAddChildTo = gameObject;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }

    HandleDragDrop(gameObject);

    if (open && gameObject->HasChildren()) {
        for (auto& child : gameObject->GetChildren()) {
            ShowGameObjectHierarchy(child.get());
        }

        ImGui::TreePop();
    }

    ImGui::PopID();
}

void Editor::EditorModule::ReparentGameObject(GameObject* gameObject, GameObject* parent) {
    if (!gameObject->m_parent || gameObject == parent || parent->IsDescendantOf(gameObject)) return;

    std::unique_ptr<GameObject> owned = gameObject->m_parent->RemoveChild(gameObject);
    parent->AddChild(std::move(owned));
}

void Editor::EditorModule::DeleteGameObject(GameObject* gameObject) {
    GameObject* parent = gameObject->m_parent;
    if (!parent) return;
    std::unique_ptr<GameObject> owned = parent->RemoveChild(gameObject);

    std::vector<GameObject*> toMove;
    for (auto& child : owned->GetChildren()) {
        toMove.push_back(child.get());
    }

    for (GameObject* child : toMove) {
        parent->AddChild(owned->RemoveChild(child));
    }
}

void Editor::EditorModule::ProcessDropFile(const std::string fileFullPath) {
    std::filesystem::path fileName = fileFullPath;
    if (fileName.extension() == ".fbx" ||
        fileName.extension() == ".obj" ||
        fileName.extension() == ".FBX") {

        LOG("Loading 3D Model: " + fileName.filename().string());

        auto newGameObject = App::GetInstance().modelLoader->LoadMesh(fileFullPath);
        newGameObject->m_name = fileName.filename().string().substr(0, fileName.filename().string().size() - fileName.extension().string().size());

        auto* materialComponent = static_cast<MaterialComponent*>(newGameObject->GetComponent(ComponentType::MATERIAL));
        if (materialComponent) {
            if (!materialComponent->m_hasTexture) {
                App::GetInstance().textureLoader->LoadFromFile(materialComponent->m_Texture, App::GetInstance().textureLoader->GetCheckersPath(), materialComponent->m_hasTexture);
            }
        }
        App::GetInstance().scene->AddGameObject(std::move(newGameObject));
    }
    else if (fileName.extension() == ".png" ||
        fileName.extension() == ".dds" ||
        fileName.extension() == ".tga") {

        auto target = App::GetInstance().scene->GetSelectedGameObject();
        if (!target) {
            LOG("No Target to update texture");
            return;
        }
        auto* materialComponent = static_cast<MaterialComponent*>(target->GetComponent(ComponentType::MATERIAL));
        if (!materialComponent) {
            LOG("No texture to update");
        }
        else {
            App::GetInstance().textureLoader->LoadFromFile(materialComponent->m_Texture, App::GetInstance().textureLoader->GetCheckersPath(), materialComponent->m_hasTexture);
        }
    }
    else {
        LOG("Unsupported file format");
    }
}

void Editor::EditorModule::FileExplorerFor3D() {
    std::string selectedPath;
    const SDL_DialogFileFilter filters[] = {
        { "3D Models", "fbx;obj" }
    };

    SDL_ShowOpenFileDialog([](void* userdata, const char* const* filelist, int filter) {
        if (!filelist) {
            LOG("An error occured: %s", SDL_GetError());
            return;
        }
        if (filelist[0] == NULL) {
            return;
        }
        std::string path = filelist[0];
        LOG("Loaded file path: " + path);
        App::GetInstance().editor->Set3DFileToLoad(path);
        },
        nullptr, nullptr, filters, 1, nullptr, false
    );
}

void Editor::EditorModule::FileExplorerForScene() {
    std::string selectedPath;
    const SDL_DialogFileFilter filters[] = {
        { "Scenes", "jleScene" }
    };

    SDL_ShowOpenFileDialog([](void* userdata, const char* const* filelist, int filter) {
        if (!filelist) {
            LOG("An error occured: %s", SDL_GetError());
            return;
        }
        if (filelist[0] == NULL) {
            return;
        }
        std::string path = filelist[0];
        LOG("Loaded file path: " + path);
        App::GetInstance().editor->SetSceneToLoad(path);
        },
        nullptr, nullptr, filters, 1, nullptr, false
    );
}

void Editor::EditorModule::FileExplorerTextures() {
    std::string selectedPath;
    const SDL_DialogFileFilter filters[] = {
        { "Texture", "png;dds" }
    };

    SDL_ShowOpenFileDialog([](void* userdata, const char* const* filelist, int filter) {
        if (!filelist) {
            LOG("An error occured: %s", SDL_GetError());
            return;
        }
        if (filelist[0] == NULL) {
            return;
        }
        std::string path = filelist[0];
        LOG("Loaded file path: " + path);
        App::GetInstance().editor->SetTextureToLoad(path);
        },
        nullptr, nullptr, filters, 1, nullptr, false
    );
}

void Editor::EditorModule::ChangeSavedTexture() {
    bool hasTexture = false;
    App::GetInstance().textureLoader->LoadFromFile(m_textureToChange, m_fileTextureToChange, hasTexture);
    if (!hasTexture) {
        LOG("ERROR WHEN RECEIVING THE TEXTURE");
    }
    else {
        LOG("Texture changed to: " + m_fileTextureToChange);
    }
    m_textureToChange = nullptr;
    m_fileTextureToChange.clear();
}

void Editor::EditorModule::ScansAssets() {
    if (!std::filesystem::exists("Assets")) {
        return;
    }
    auto& resourceManager = *App::GetInstance().resourceManager;

    bool changedAssets = false;
    //first pass texture, second pass mesh
    for (int pass = 0; pass < 2; pass++) {
        for (const auto& entry : std::filesystem::recursive_directory_iterator("Assets")) {

            if (!entry.is_regular_file()) {
                continue;
            }

            std::string assetPath = entry.path().generic_string();
            std::string extension = entry.path().extension().string();
            if (extension == ".meta") {
                continue;
            }
            if (pass == 0) {
                if (extension == ".fbx") continue;
                if (extension == ".obj") continue;
                if (extension == ".FBX") continue;
            }
            if (pass == 1) {
                if (extension == ".png") continue;
                if (extension == ".dds") continue;
                if (extension == ".tga") continue;
            }
            std::filesystem::path metaPath = assetPath + ".meta";

            if (std::filesystem::exists(metaPath) &&
                resourceManager.GetResourceMetadata(assetPath) == nullptr) {
                resourceManager.RegisterResourceFromMetaFile(metaPath);
                changedAssets = true;
            }
            const auto* existingResource = resourceManager.GetResourceMetadata(assetPath);

            if (existingResource != nullptr) {
                if (!std::filesystem::exists(existingResource->libraryPath) || std::filesystem::last_write_time(assetPath) > std::filesystem::last_write_time(existingResource->libraryPath)) {
                    if (existingResource->resourceType == ResourceType::TEXTURE) {
                        App::GetInstance().importer->ImportTextureToCustomFile(assetPath, existingResource->libraryPath);
                        App::GetInstance().importer->GetOrCreateMetaFile(existingResource->libraryPath, ResourceType::TEXTURE, existingResource->uuid, assetPath);
                        changedAssets = true;
                        LOG("Texture Asset re-imported: " + assetPath);
                    }
                    else if (existingResource->resourceType == ResourceType::MODEL) {
                        auto model = App::GetInstance().modelLoader->LoadMesh(assetPath);
                        if (model != nullptr) {
                            if (App::GetInstance().importer->ImportModelToJsonFile(*model, existingResource->uuid, assetPath)) {
                                resourceManager.RegisterResourceFromMetaFile(metaPath);
                                changedAssets = true;
                                LOG("Model Asset re-imported: " + assetPath);
                            }
                        }
                    }
                }

                continue;
            }

            if (extension == ".png" || extension == ".dds" || extension == ".tga") {

                Engine::ResourceMetadata metadata;

                metadata.uuid = uuid::generate_uuid_v4();
                metadata.assetPath = assetPath;
                metadata.resourceType = ResourceType::TEXTURE;
                metadata.libraryPath = "Library/" + metadata.uuid + ".jleTexture";

                App::GetInstance().importer->ImportTextureToCustomFile(metadata.assetPath, metadata.libraryPath);
                std::string uuid = App::GetInstance().importer->GetOrCreateMetaFile(metadata.libraryPath, metadata.resourceType, metadata.uuid, metadata.assetPath);

                if (!uuid.empty() && std::filesystem::exists(metadata.libraryPath)) {
                    resourceManager.RegisterResourceFromMetaFile(metaPath);
                    changedAssets = true;
                    LOG("Asset registered: " + assetPath);
                }
                else {
                    LOG("Failed to register Texture Asset: " + assetPath);
                }
            }
            else if (extension == ".fbx" || extension == ".obj" || extension == ".FBX") {
                LOG("Found model asset: " + assetPath);
                auto model = App::GetInstance().modelLoader->LoadMesh(assetPath);

                if (!model) {
                    LOG("Failed to load model: " + assetPath);
                    continue;
                }

                Engine::ResourceMetadata metadata;

                metadata.uuid = uuid::generate_uuid_v4();
                metadata.assetPath = assetPath;
                metadata.resourceType = ResourceType::MODEL;
                metadata.libraryPath = "Library/" + metadata.uuid + "/" + metadata.uuid + ".jleModel";

                if (App::GetInstance().importer->ImportModelToJsonFile(*model, metadata.uuid, assetPath)) {
                    resourceManager.RegisterResourceFromMetaFile(metaPath);
                    changedAssets = true;
                    LOG("Model registered: " + assetPath);
                }
                else {
                    LOG("Failed to register Model Asset: " + assetPath);
                }
            }
        }
    }

    if (resourceManager.RemoveDeletedResources()) {
        changedAssets = true;
    }

    if (changedAssets) {
        resourceManager.SaveResourcesDBFile("Library/resource.db");
    }
    
}

void Editor::EditorModule::ShowAssetFolderTree(const std::filesystem::path& path)
{
    for (const auto& entry : std::filesystem::directory_iterator(path))
    {
        const bool isDir = entry.is_directory();
        const std::string name = entry.path().filename().string();

        if (isDir)
        {
            ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow;

            bool open = ImGui::TreeNodeEx(name.c_str(), flags);
            if (open)
            {
                ShowAssetFolderTree(entry.path());
                ImGui::TreePop();
            }
        }
        else
        {
            if (entry.path().extension() == ".meta") {
                continue;
            }

            ImGui::TreeNodeEx(name.c_str(), ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen);
            if (ImGui::BeginPopupContextItem()) {

                if (ImGui::MenuItem("Delete")) {
                    m_pendingAssetToDelete = entry.path();
                }

                ImGui::EndPopup();
            }
        }
    }
}