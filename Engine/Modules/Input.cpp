#include "Input.h"
#include "../../Editor/App.h"
#include "../../Editor/Log.h"
#include "../../Editor/Modules/Editor.h"
#include "Render.h"
#include "Scene.h"
#include "../GameObject.h"
#include "../Components/TransformComponent.h"
#include "../Components/CameraComponent.h"
#include "../Component.h"
#include <iostream>

Engine::Input::Input() : Module() {
	m_name = "input";
}
Engine::Input::~Input() {

}

bool Engine::Input::PreUpdate() {

    Camera& camera = *App::GetInstance().camera;
    CameraComponent* activeCamera = camera.GetActiveCamera();
    TransformComponent* transform = nullptr;
    transform = activeCamera->GetTransform();
    Scene& scene = *App::GetInstance().scene;
	float deltaTime = App::GetInstance().dt;
    const Uint32 mouse = SDL_GetMouseState(nullptr, nullptr);

    glm::vec3 forward = glm::normalize(camera.m_direction);
    glm::vec3 right = glm::normalize(glm::cross(forward, camera.m_Y_axis));
    glm::vec3 up = glm::normalize(glm::cross(right, forward));

    while (SDL_PollEvent(&m_event))
    {
        m_currentEvents.push_back(m_event);
        ImGui_ImplSDL3_ProcessEvent(&m_event);

        //Camera look
        if (m_event.type == SDL_EVENT_MOUSE_MOTION && m_isHoveringScene) {
            if (SDL_GetModState() & SDL_KMOD_ALT && mouse & SDL_BUTTON_LMASK) {
                if (!camera.m_isOrbiting) {
                    camera.m_isOrbiting = true;
                    camera.m_obitDistasnce = -glm::distance(transform->m_position, camera.m_orbitCentre);
                }
                activeCamera->m_yaw += m_event.motion.xrel * camera.m_sensitivity;
                activeCamera->m_pitch -= m_event.motion.yrel * camera.m_sensitivity;
                //clamps camera to prevent the user from looking so far up or down the pitch the camera turns upside down
                activeCamera->m_pitch = glm::clamp(activeCamera->m_pitch, -89.0f, 89.0f);
                //clamps orbit distance to prevent the user from going way past the object
                camera.m_obitDistasnce = glm::clamp(camera.m_obitDistasnce, -150.0f, -1.0f);
            }
            else {
                camera.m_isOrbiting = false;
            }
            if (mouse & SDL_BUTTON_RMASK) {
                activeCamera->m_yaw += m_event.motion.xrel * camera.m_sensitivity;
                activeCamera->m_pitch -= m_event.motion.yrel * camera.m_sensitivity;
                //clamps camera to prevent the user from looking so far up or down the pitch the camera turns upside down
                activeCamera->m_pitch = glm::clamp(activeCamera->m_pitch, -89.0f, 89.0f);
            }
            if (mouse & SDL_BUTTON_MMASK) {
                transform->m_position += right * m_event.motion.xrel * camera.m_panningSensitivity;
                transform->m_position -= up * m_event.motion.yrel * camera.m_panningSensitivity;
            }
        }

        //Camera scroll zoom
        if (m_event.type == SDL_EVENT_MOUSE_WHEEL && m_isHoveringScene) {
            if (camera.m_isOrbiting) {
                camera.m_obitDistasnce += m_event.wheel.y * 2.0f;
            }
            else {
                transform->m_position += camera.m_direction * m_event.wheel.y * 2.0f;
            }
        }
    }

    if (m_isHoveringScene && !(SDL_GetModState() & SDL_KMOD_ALT) && !(mouse & SDL_BUTTON_MMASK) && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        camera.GetActiveCamera()->SelectPickedGameObject();
    }
    
    const bool* keyboard = SDL_GetKeyboardState(nullptr);

    if (mouse & SDL_BUTTON_RMASK && m_isHoveringScene) {
        float speed = camera.m_movementSpeed * deltaTime;

        //Movment speed boost when Lshift is held
        if (keyboard[SDL_SCANCODE_LSHIFT]) {
            speed = speed * 2;
        }

        //Camera movement
        if (keyboard[SDL_SCANCODE_W]) {
            transform->m_position += forward * speed;
        }

        if (keyboard[SDL_SCANCODE_S]) {
            transform->m_position -= forward * speed;
        }

        if (keyboard[SDL_SCANCODE_A]) {
            transform->m_position -= right * speed;
        }

        if (keyboard[SDL_SCANCODE_D]) {
            transform->m_position += right * speed;
        }

        if (keyboard[SDL_SCANCODE_Q]) {
            transform->m_position -= camera.m_Y_axis * speed;
        }

        if (keyboard[SDL_SCANCODE_E]) {
            transform->m_position += camera.m_Y_axis * speed;
        }

    }
    //Guizmo toggles for different controllers
    else {
        Editor::EditorModule& editor = *App::GetInstance().editor;
        if (keyboard[SDL_SCANCODE_W]) {
            editor.m_currentOperation = ImGuizmo::TRANSLATE;
        }
        if (keyboard[SDL_SCANCODE_E]) {
            editor.m_currentOperation = ImGuizmo::ROTATE;
        }
        if (keyboard[SDL_SCANCODE_R]) {
            editor.m_currentOperation = ImGuizmo::SCALE;
        }
    }

    //Focus on selected object when F is pressed
    if (keyboard[SDL_SCANCODE_F]&& !(scene.GetSelectedGameObject() == nullptr) && m_isHoveringScene) {
        transform->m_position = static_cast<TransformComponent*>(scene.GetSelectedGameObject()->GetComponent(ComponentType::TRANSFORM))->m_position - camera.m_direction * 10.0f;
    }

    return true;
}

bool Engine::Input::PostUpdate() {
    m_currentEvents.clear();
    return true;
}