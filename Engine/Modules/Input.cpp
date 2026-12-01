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

Input::Input() : Module() {
	name = "input";
}
Input::~Input() {

}

bool Input::PreUpdate() {

    Camera& camera = *App::GetInstance().camera;
    CameraComponent* activeCamera = camera.GetActiveCamera();
    TransformComponent* transform = nullptr;
    transform = activeCamera->GetTransform();
    Scene& scene = *App::GetInstance().scene;
	float deltaTime = App::GetInstance().dt;
    const Uint32 mouse = SDL_GetMouseState(nullptr, nullptr);

    glm::vec3 forward = glm::normalize(camera.direction);
    glm::vec3 right = glm::normalize(glm::cross(forward, camera.y_axis));
    glm::vec3 up = glm::normalize(glm::cross(right, forward));

    while (SDL_PollEvent(&event))
    {
        currentEvents.push_back(event);
        ImGui_ImplSDL3_ProcessEvent(&event);

        //Camera look
        if (event.type == SDL_EVENT_MOUSE_MOTION && isHoveringScene){
            if (SDL_GetModState() & SDL_KMOD_ALT && mouse & SDL_BUTTON_LMASK) {
                if (!camera.isOrbiting) {
                    camera.isOrbiting = true;
                    camera.obitDistasnce = -glm::distance(transform->position, camera.orbitCentre);
                }
                activeCamera->yaw += event.motion.xrel * camera.sensitivity;
                activeCamera->pitch -= event.motion.yrel * camera.sensitivity;
                //clamps camera to prevent the user from looking so far up or down the pitch the camera turns upside down
                activeCamera->pitch = glm::clamp(activeCamera->pitch, -89.0f, 89.0f);
                //clamps orbit distance to prevent the user from going way past the object
                camera.obitDistasnce = glm::clamp(camera.obitDistasnce, -150.0f, -1.0f);
            }
            else{
                camera.isOrbiting = false;
            }
            if (mouse & SDL_BUTTON_RMASK) {
                activeCamera->yaw += event.motion.xrel * camera.sensitivity;
                activeCamera->pitch -= event.motion.yrel * camera.sensitivity;
                //clamps camera to prevent the user from looking so far up or down the pitch the camera turns upside down
                activeCamera->pitch = glm::clamp(activeCamera->pitch, -89.0f, 89.0f);
            }
            if (mouse & SDL_BUTTON_MMASK) {
                transform->position += right*event.motion.xrel * camera.panningSensitivity;
                transform->position -= up*event.motion.yrel * camera.panningSensitivity;
            }
        }

        //Camera scroll zoom
        if (event.type == SDL_EVENT_MOUSE_WHEEL && isHoveringScene){
            if (camera.isOrbiting) {
                camera.obitDistasnce += event.wheel.y * 2.0f;
            }
            else{
                transform->position += camera.direction * event.wheel.y * 2.0f;
            }
        }
    }
    
    const bool* keyboard = SDL_GetKeyboardState(nullptr);

    if (mouse & SDL_BUTTON_RMASK && isHoveringScene) {
        float speed = camera.movementSpeed * deltaTime;

        //Movment speed boost when Lshift is held
        if (keyboard[SDL_SCANCODE_LSHIFT]) {
            speed = speed * 2;
        }

        //Camera movement
        if (keyboard[SDL_SCANCODE_W]) {
            transform->position += forward * speed;
        }

        if (keyboard[SDL_SCANCODE_S]) {
            transform->position -= forward * speed;
        }

        if (keyboard[SDL_SCANCODE_A]) {
            transform->position -= right * speed;
        }

        if (keyboard[SDL_SCANCODE_D]) {
            transform->position += right * speed;
        }

        if (keyboard[SDL_SCANCODE_Q]) {
            transform->position -= camera.y_axis * speed;
        }

        if (keyboard[SDL_SCANCODE_E]) {
            transform->position += camera.y_axis * speed;
        }

    }
    //Guizmo toggles for different controllers
    else {
        Editor& editor = *App::GetInstance().editor;
        if (keyboard[SDL_SCANCODE_W]) {
            editor.currentOperation = ImGuizmo::TRANSLATE;
        }
        if (keyboard[SDL_SCANCODE_E]) {
            editor.currentOperation = ImGuizmo::ROTATE;
        }
        if (keyboard[SDL_SCANCODE_R]) {
            editor.currentOperation = ImGuizmo::SCALE;
        }
    }

    //Focus on selected object when F is pressed
    if (keyboard[SDL_SCANCODE_F]&& !(scene.GetSelectedGameObject() == nullptr) && isHoveringScene) {
        transform->position = static_cast<TransformComponent*>(scene.GetSelectedGameObject()->GetComponent(ComponentType::TRANSFORM))->position;
    }

    return true;
}

bool Input::PostUpdate() {
    currentEvents.clear();
    return true;
}