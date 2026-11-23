#include "Editor.h"
#include "../App.h"
#include "../Log.h"
#include "../../Engine/Modules/Camera.h"
#include "../../Engine/Modules/Render.h"
#include "../../Engine/Modules/Windows.h"
#include "../../Engine/Modules/Input.h"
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
#include "../Engine/GameObject.h"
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

//Additional C++ Headers
#include <vector>
#include <dxgi1_4.h> //<----- needed to see VRAM values
#include <cpuinfo_x86.h> //<----- needed to check the caps of the cpu
#include <filesystem>

Editor::Editor() : Module() {
    name = "Editor";
}

Editor::~Editor() {

}

bool Editor::Awake() {
    SDL_Window* window = App::GetInstance().windows->window;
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

    flags = ImGuiWindowFlags_NoCollapse;// | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    editorSettings = FileReader::GetEditorSettings(); //get editor settings before updating
	SetStyle();

    if (SDL_EventEnabled(SDL_EVENT_DROP_FILE))
        LOG("SDL_EVENT_DROP_FILE is enabled");
    else LOG("SDL_EVENT_DROP_FILE is not enabled");

    return true;
}

bool Editor::PreUpdate() {
    //Load drag and dropped model
    if (!fileToLoad3D.empty()) {
        ProcessDropFile(fileToLoad3D);
        fileToLoad3D.clear();
    }
    //Load from change Texture button
    if (!fileTextureToChange.empty() && textureToChange != nullptr) {
        ChangeSavedTexture();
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
            SDL_GetWindowSize(App::GetInstance().windows->window, &w, &h);
            ResizeWindows(ImVec2(w, h));
            break;
        case SDL_EVENT_DROP_FILE:
            dropFileDir = event.drop.data;
            LOG("Recieved path: " + dropFileDir);
            ProcessDropFile(dropFileDir);
            dropFileDir.clear();
            break;
        default:
            break;
        }
    }
    return true;
}

bool Editor::PostUpdate() {

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    ImGuizmo::BeginFrame();

    ImGui::DockSpaceOverViewport();

    SDL_Window* window = App::GetInstance().windows->window;
    const bool gizmoActive = ImGuizmo::IsOver() || ImGuizmo::IsUsing();
    if (gizmoActive)
    {
        flags |= ImGuiWindowFlags_NoMove;
    }
    if (editorSettings.showScene) {

        ImGui::Begin("Scene", nullptr, flags);
        AddWindow("Scene");
        ImVec2 cursorScreenPos = ImGui::GetCursorScreenPos();
        ImVec2 newSceneWindowSize = ImGui::GetContentRegionAvail();
        App::GetInstance().render->shouldRefreshSceneWindow = (newSceneWindowSize.x != App::GetInstance().render->sceneWindowSize.x || newSceneWindowSize.y != App::GetInstance().render->sceneWindowSize.y);
        App::GetInstance().render->sceneWindowSize = newSceneWindowSize;
        ImGui::Image(App::GetInstance().render->frameBufferObject.RENDER_TO_TEXTURE_ID, newSceneWindowSize, ImVec2(0, 1), ImVec2(1, 0));
        App::GetInstance().input->isHoveringScene = ImGui::IsWindowHovered(0);
        glDisable(GL_DEPTH_TEST);
        ImGuizmo::SetRect(cursorScreenPos.x, cursorScreenPos.y, newSceneWindowSize.x, newSceneWindowSize.y);
        ImGuizmo::SetDrawlist();

        //Guizmo transforms
        GameObject* selectedObject = App::GetInstance().scene->GetSelectedGameObject();
        if (selectedObject != nullptr) {
            auto* transform = static_cast<TransformComponent*>(selectedObject->GetComponent(ComponentType::TRANSFORM));
            if (transform != nullptr) {
                glm::mat4 model = glm::mat4(1.0f);

                model = glm::translate(model, transform->position);

                model = glm::rotate(model, glm::radians(transform->rotation.x), glm::vec3(1, 0, 0));

                model = glm::rotate(model, glm::radians(transform->rotation.y), glm::vec3(0, 1, 0));

                model = glm::rotate(model, glm::radians(transform->rotation.z), glm::vec3(0, 0, 1));

                model = glm::scale(model, transform->scale);

                ImGuizmo::Manipulate(glm::value_ptr(App::GetInstance().render->viewMatrix),glm::value_ptr(App::GetInstance().render->projectionMatrix),currentOperation, ImGuizmo::WORLD,glm::value_ptr(model));

                transform->position = glm::vec3(model[3]);
                
                glm::mat4 rotationMatrix = glm::mat4(1.0f);
                rotationMatrix[0] = glm::vec4(glm::vec3(model[0]) / transform->scale.x, 0.0f);
                rotationMatrix[1] = glm::vec4(glm::vec3(model[1]) / transform->scale.y, 0.0f);
                rotationMatrix[2] = glm::vec4(glm::vec3(model[2]) / transform->scale.z, 0.0f);
                float x, y, z;
                glm::extractEulerAngleXYZ(rotationMatrix, x, y, z); //THIS IS AN EXPERIMENTAL GLM FUNCTION
                transform->rotation = glm::degrees(glm::vec3(x, y, z));

                transform->scale = glm::vec3(glm::length(glm::vec3(model[0])),glm::length(glm::vec3(model[1])),glm::length(glm::vec3(model[2])));
			}
		}
        glEnable(GL_DEPTH_TEST);
        ImGui::End();
    }

    if (editorSettings.showConsole) {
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
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("View")) {
            if (ImGui::MenuItem("Configuraton Window")) {
                editorSettings.showConfig = !editorSettings.showConfig;
                FileReader::SetEditorSettings(editorSettings);
            }
            if (ImGui::MenuItem("Scene")) {
                editorSettings.showScene = !editorSettings.showScene;
                FileReader::SetEditorSettings(editorSettings);
            }
            if (ImGui::MenuItem("Inspector")) {
                editorSettings.showInspector = !editorSettings.showInspector;
                FileReader::SetEditorSettings(editorSettings);
            }
            if (ImGui::MenuItem("Console")) {
                editorSettings.showConsole = !editorSettings.showConsole;
                FileReader::SetEditorSettings(editorSettings);
            }
            if (ImGui::MenuItem("Hierarchy")) {
                editorSettings.showHierarchy = !editorSettings.showHierarchy;
                FileReader::SetEditorSettings(editorSettings);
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
                editorSettings.showAbout = true;
                FileReader::SetEditorSettings(editorSettings);
            }
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }

    //about us window with license and credits
    if (editorSettings.showAbout)
    {
        ImGui::Begin("About", &editorSettings.showAbout);
        FileReader::SetEditorSettings(editorSettings);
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
    if (editorSettings.showConfig) {
        ImGui::Begin("Configuration window", nullptr, flags);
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

            ImGui::SliderFloat("Brightness", &brightness, 0.1, 1.0, ImGuiSliderFlags(ImGuiSliderFlags_None));

            static int currentSize = 1;
            if (ImGui::Combo("Window sizes", &currentSize, windowSizes, GLM_COUNTOF(windowSizes))) {
                SDL_SetWindowSize(window, windowSizesValues[currentSize].x, windowSizesValues[currentSize].y);
                glViewport(0, 0, windowSizesValues[currentSize].x, windowSizesValues[currentSize].y);
                renderSettings.windowsSizeX = windowSizesValues[currentSize].x;
                renderSettings.windowsSizeY = windowSizesValues[currentSize].y;
                FileReader::SetRenderSettings(renderSettings);
            }

            ImGui::Text("Refresh rate: %i", (int)App::GetInstance().fps);

            if (ImGui::Checkbox("Fullscreen", &windowSettings.fullScreen)) {
                SDL_SetWindowFullscreen(window, windowSettings.fullScreen);
                FileReader::SetWindowSettings(windowSettings);
            }

            if (ImGui::Checkbox("Resizable", &windowSettings.resizable)) {
                SDL_SetWindowResizable(window, windowSettings.resizable);
                FileReader::SetWindowSettings(windowSettings);
            }

            if (ImGui::Checkbox("Borderless", &windowSettings.borderless)) {
                SDL_SetWindowBordered(window, !windowSettings.borderless);
                FileReader::SetWindowSettings(windowSettings);
            }
        }
        if (ImGui::CollapsingHeader("Hardware")) {
            //get info from the cpu
            const cpu_features::X86Features features = cpu_features::GetX86Info().features;
            std::string capsCPU = GetCapsFromCpu(features);
            pFactory.reset();
            adapter.reset();

            HRESULT hr = CreateDXGIFactory1(__uuidof(IDXGIFactory4), (void**)&pFactory);
            pFactory->EnumAdapters(0, reinterpret_cast<IDXGIAdapter**>(&adapter));
            pFactory->Release();
            DXGI_QUERY_VIDEO_MEMORY_INFO videoMemoryInfo;
            adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &videoMemoryInfo);
            adapter->Release();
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
                Camera& camera = *App::GetInstance().camera;
                ImGui::SliderFloat("Movement Speed", &camera.movementSpeed, 0.1, 15.0, ImGuiSliderFlags(ImGuiSliderFlags_None));
                ImGui::SliderFloat("Mouse Sensitivity", &camera.sensitivity, 0.1, 2.0, ImGuiSliderFlags(ImGuiSliderFlags_None));
                ImGui::SliderFloat("Panning Sensitivity", &camera.panningSensitivity, 0.01, 1.0, ImGuiSliderFlags(ImGuiSliderFlags_None));

                if (ImGui::Button("Reset To Default Values")) {
                    camera.movementSpeed = 5.0f;
                    camera.sensitivity = 0.5f;
                    camera.panningSensitivity = 0.1f;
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
    if (editorSettings.showHierarchy) {
        if (ImGui::Begin("Hierarchy")) {
            ShowGameObjectHierarchy(App::GetInstance().scene->GetRootGameObject());
        }
        ImGui::End();
        /*if (ImGui::Begin("Hierarchy")) {
            if (ImGui::BeginPopupContextItem()) {
                if (ImGui::Button("Add empty")) {
                    GameObject* newGameObject = new GameObject();
                    newGameObject->name = "Empty";
                    newGameObject->CreateComponents({ ComponentType::TRANSFORM });
                    pendingToAdd = newGameObject;
                }

                ImGui::EndPopup();
            }

            ShowGameObjectHierarchy(App::GetInstance().scene->GetRootGameObject());
            
            ImGui::End();
        }

        if (pendingReparentChild && pendingReparentParent) {
            ReparentGameObject(pendingReparentChild, pendingReparentParent);
            pendingReparentChild = nullptr;
            pendingReparentParent = nullptr;
        }
        if (pendingToDelete) {
            if (pendingToDelete == App::GetInstance().scene->GetSelectedGameObject()) {
                App::GetInstance().scene->SetSelectedGameObject(nullptr);
            }
            DeleteGameObject(pendingToDelete);
            pendingToDelete = nullptr;
        }
        if (pendingToAdd) {
            App::GetInstance().scene->AddGameObject(pendingToAdd);
            pendingToAdd = nullptr;
        }
        if (pendingToAddChild) {
            pendingToAddChildTo->AddChild(pendingToAddChild);
            pendingToAddChild = nullptr;
            pendingToAddChildTo = nullptr;
        }*/
    }

    //Inspector window
    if (editorSettings.showInspector) {
        if (ImGui::Begin("Inspector")) {
            //need the scene to get the currently selected gameobject
            GameObject* selectedObject = App::GetInstance().scene->GetSelectedGameObject();

            if (selectedObject != nullptr) {
                ImGui::Text("Name: %s", selectedObject->name.c_str());
                auto* transform = static_cast<TransformComponent*>(selectedObject->GetComponent(ComponentType::TRANSFORM));

                ImGui::Text("TRAMSFORM");
                ImGui::SliderFloat("Transform Increments", &transformIncrements, 0.1, 5.0, ImGuiSliderFlags(ImGuiSliderFlags_None));

                ImGui::Text("TRANSFORM");
                ImGui::Text("");
                //Position
                ImGui::Text("Position");
                ImGui::DragFloat3("P", &transform->position.x, transformIncrements); //DO NOT REMOVE THE STRING IN ANY OF THESE DRAGFLOAT3
                ImGui::Text("X: %f", transform->position.x);
                ImGui::Text("Y: %f", transform->position.y);
                ImGui::Text("Z: %f", transform->position.z);
                ImGui::Text("");
                //Rotation
                ImGui::Text("Rotation");
                ImGui::DragFloat3("R", &transform->rotation.x, transformIncrements);
                ImGui::Text("X: %f", transform->rotation.x);
                ImGui::Text("Y: %f", transform->rotation.y);
                ImGui::Text("Z: %f", transform->rotation.z);
                ImGui::Text("");
                //Scale
                ImGui::Text("Scale");
                ImGui::DragFloat3("S", &transform->scale.x, transformIncrements, 0.01f,9999.0f);
                ImGui::Text("X: %f", transform->scale.x);
                ImGui::Text("Y: %f", transform->scale.y);
                ImGui::Text("Z: %f", transform->scale.z);
                ImGui::Text("");
                if (ImGui::Button("RESET TO DEFAULT")) {
                    transform->position = glm::vec3(0.0f);
                    transform->rotation = glm::vec3(0.0f);
                    transform->scale = glm::vec3(1.0f);
                }

                // Mesh information
                if (ImGui::CollapsingHeader("MESH", ImGuiTreeNodeFlags_DefaultOpen)) {
                    auto* meshComponent = static_cast<MeshComponent*>(selectedObject->GetComponent(ComponentType::MESH));
                    if (meshComponent) {
                        Mesh& mesh = meshComponent->mesh;

                        ImGui::Text("Vertices: %i", mesh.m_Positions.size());
                        ImGui::Text("Normals: %i", mesh.m_vertexNormals.size());
                        ImGui::Text("Indices: %i", mesh.m_Indices.size());
                        //ImGui::Text("Submeshes: %i", mesh.m_Meshes.size());
                        //ImGui::Text("Textures: %i", mesh.m_Textures.size());

                        ImGui::Text("");

                        ImGui::Checkbox("Show Vertex Normals", &meshComponent->showVertexNormals);
                        ImGui::Checkbox("Show Face Normals", &meshComponent->showFaceNormals);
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
                        ImGui::Checkbox("Checkers Texture", &materialComponent->checkersTexture);
                        if (materialComponent->checkersTexture != materialComponent->changeToCheckers) {
                            if (materialComponent->checkersTexture) {
                                App::GetInstance().textureLoader->LoadCheckers(materialComponent->m_Texture);
                            }
                            else {
                                App::GetInstance().textureLoader->ReturnFromCheckers(materialComponent->m_Texture);
                            }
                        }
                        materialComponent->changeToCheckers = materialComponent->checkersTexture;

                        if (ImGui::Button("Change Texture")) {
                            FileExplorerTextures();
                            textureToChange = materialComponent->m_Texture;
                        }
                        if (materialComponent->m_Texture == NULL) {
                            ImGui::Text("No Texture path in this channel");
                            ImGui::Separator();
                        }
                        else {
                            ImGui::Text("Texture path: %s", materialComponent->m_Texture->m_fileName.c_str());
                            ImGui::Text("Texture size: %i", materialComponent->m_Texture->byteSize, " bytes");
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
                if (cameraComponent && ImGui::CollapsingHeader("CAMERA", ImGuiTreeNodeFlags_DefaultOpen)) {
                    ImGui::Text("Camera be Selected");
                    ImGui::SliderFloat("FOV", &cameraComponent->fov, 0.1, 360.0, ImGuiSliderFlags(ImGuiSliderFlags_None));
                    ImGui::SliderFloat("Near Plane", &cameraComponent->nearPlane, 0.1, 10000.0, ImGuiSliderFlags(ImGuiSliderFlags_None));
                    ImGui::SliderFloat("Far Plane", &cameraComponent->farPlane, 0.1, 10000.0, ImGuiSliderFlags(ImGuiSliderFlags_None));

                    if (ImGui::Button("Set Active Camera")) {
                        
                    }
                }
            }
            else {
                ImGui::Text("No object selected.");
                }
        }
        ImGui::End();
    }
    // Dark block for brightness
    float opacity = 1.0f - brightness;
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

bool Editor::CleanUp() {
    // Deinit ImGui
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    return true;
}

void Editor::AddWindow(std::string newWindow) {
    for (const auto& window : windows) {
        if (window == newWindow) return;
    }
    windows.emplace_back(newWindow);
}

void Editor::ResizeWindows(ImVec2 windowSize) {
    currentWindowSize = windowSize;
    for (auto& window : windows) {
        RescaleWindow(window);
    }
    prevWindowsSize = currentWindowSize;
}

//privates

//Changes appearance of Editor
void Editor::SetStyle() {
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


void Editor::RescaleWindow(std::string window) {
    ImGuiWindow* win = ImGui::FindWindowByName(window.c_str());
    if (!win) return;

    float scaleX = (float)currentWindowSize.x / (float)prevWindowsSize.x;
    float scaleY = (float)currentWindowSize.y / (float)prevWindowsSize.y;

    ImVec2 newPos(win->Pos.x * scaleX, win->Pos.y * scaleY);
    ImVec2 newSize(win->Size.x * scaleX, win->Size.y * scaleY);

    ImGui::SetWindowPos(window.c_str(), newPos, ImGuiCond_Always);
    ImGui::SetWindowSize(window.c_str(), newSize, ImGuiCond_Always);
}

std::string Editor::GetCapsFromCpu(const cpu_features::X86Features& features) {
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

void Editor::HandleDragDrop(GameObject* gameObject) {
    if (ImGui::BeginDragDropSource()) {
        GameObject* draggedObject = gameObject;

        ImGui::SetDragDropPayload("GAMEOBJECT", &draggedObject, sizeof(GameObject*));
        ImGui::Text("%s", gameObject->name.c_str());

        ImGui::EndDragDropSource();
    }

    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECT")) {
            GameObject* droppedObject = *(GameObject**)payload->Data;

            if (droppedObject != gameObject) {
                if (!gameObject->IsDescendantOf(droppedObject)) {
                    pendingReparentChild = droppedObject;
                    pendingReparentParent = gameObject;
                }
            }
        }

        ImGui::EndDragDropTarget();
    }
}

void Editor::ShowGameObjectHierarchy(GameObject* gameObject) {
    ImGui::PushID(gameObject);

    App::GetInstance().camera->orbitCentre = static_cast<TransformComponent*>(gameObject->GetComponent(ComponentType::TRANSFORM))->position;

    if (!gameObject->HasChildren()) {
        if (ImGui::Selectable(gameObject->name.c_str(), gameObject == App::GetInstance().scene->GetSelectedGameObject())) {
            App::GetInstance().scene->SetSelectedGameObject(gameObject);
        }
    }
    else {
        ImGuiTreeNodeFlags selected = ImGuiTreeNodeFlags_None;
        if (gameObject == App::GetInstance().scene->GetSelectedGameObject()) {
            selected = ImGuiTreeNodeFlags_Selected;
        }

        if (ImGui::TreeNodeEx(gameObject->name.c_str(), selected)) {
            if (ImGui::IsItemClicked()) {
                App::GetInstance().scene->SetSelectedGameObject(gameObject);
            }

            for (auto& child : gameObject->children) {
                ShowGameObjectHierarchy(child.get());
            }

            ImGui::TreePop();
        }
    }

    ImGui::PopID();
    /*ImGui::PushID(gameObject);

    App::GetInstance().camera->orbitCentre = static_cast<TransformComponent*>(gameObject->GetComponent(ComponentType::TRANSFORM))->position;

    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;

    if (!gameObject->HasChildren()) {
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    }
    if (gameObject == App::GetInstance().scene->GetSelectedGameObject()) {
        flags |= ImGuiTreeNodeFlags_Selected;
    }

    bool open = ImGui::TreeNodeEx(gameObject->name.c_str(), flags);

    if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {
        App::GetInstance().scene->SetSelectedGameObject(gameObject);
    }

    if(ImGui::BeginPopupContextItem()) {
        if (ImGui::Button("Delete")) {
            pendingToDelete = gameObject;
            ImGui::CloseCurrentPopup();
        }
        if (ImGui::Button("Create children")) { 
            GameObject* newGameObject = new GameObject();
            newGameObject->name = "Empty children";
            newGameObject->CreateComponents({ ComponentType::TRANSFORM });
            pendingToAddChild = newGameObject;
            pendingToAddChildTo = gameObject;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }

    HandleDragDrop(gameObject);

    if (open && gameObject->HasChildren()) {
        for (auto child : gameObject->GetChildren()) {
            ShowGameObjectHierarchy(child);
        }

        ImGui::TreePop();
    }

    ImGui::PopID();*/
}

//void Editor::ReparentGameObject(GameObject* gameObject, GameObject* parent) {
//    if (gameObject->parent) {
//        gameObject->parent->RemoveChild(gameObject);
//    }
//    gameObject->parent = parent;
//    gameObject->parent->AddChild(gameObject);
//}

//void Editor::DeleteGameObject(GameObject* gameObject) {
//    if (!gameObject->parent) {
//        return; //delete root?
//    }
//    gameObject->parent->RemoveChild(gameObject);
//    for (auto child : gameObject->GetChildren()) {
//        child->parent = gameObject->parent;
//        gameObject->parent->AddChild(child);
//    }
//        
//    delete gameObject;
//}

void Editor::ProcessDropFile(const std::string fileFullPath) {
    std::filesystem::path fileName = fileFullPath;
    if (fileName.extension() == ".fbx" ||
        fileName.extension() == ".obj" ||
        fileName.extension() == ".FBX") {

        LOG("Loading 3D Model: " + fileName.filename().string());

        auto newGameObject = App::GetInstance().modelLoader->LoadMesh(fileFullPath);
        newGameObject->name = fileName.filename().string().substr(0, fileName.filename().string().size() - fileName.extension().string().size());

        auto* materialComponent = static_cast<MaterialComponent*>(newGameObject->GetComponent(ComponentType::MATERIAL));
        if (materialComponent) {
            if (!materialComponent->hasTexture) {
                App::GetInstance().textureLoader->LoadFromFile(materialComponent->m_Texture, App::GetInstance().textureLoader->GetCheckersPath(), materialComponent->hasTexture);
            }
        }
        App::GetInstance().scene->AddGameObject(std::move(newGameObject));
    }
    else if (fileName.extension() == ".png" ||
        fileName.extension() == ".dds") {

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
            App::GetInstance().textureLoader->LoadFromFile(materialComponent->m_Texture, App::GetInstance().textureLoader->GetCheckersPath(), materialComponent->hasTexture);
        }
    }
    else {
        LOG("Unsupported file format");
    }
}

void Editor::FileExplorerFor3D() {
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

void Editor::FileExplorerTextures() {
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

void Editor::ChangeSavedTexture() {
    bool hasTexture = false;
    App::GetInstance().textureLoader->LoadFromFile(textureToChange, fileTextureToChange, hasTexture);
    if (!hasTexture) {
        LOG("ERROR WHEN RECEIVING THE TEXTURE");
    }
    else {
        LOG("Texture changed to: " + fileTextureToChange);
    }
    textureToChange = nullptr;
    fileTextureToChange.clear();
}