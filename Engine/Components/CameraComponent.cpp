#pragma once
#include "CameraComponent.h"
#include "CameraComponent.h"
#include "../GameObject.h"
#include "TransformComponent.h"

#include "../../Editor/App.h"
#include "../Modules/Scene.h"
#include "../Octree.h"

#include "../Modules/Input.h"
#include "../Modules/Render.h"

void CameraComponent::Update() {
    if (!active) return;

    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        SelectPickedGameObject();
    }

    transform = static_cast<TransformComponent*>(owner->GetComponent(ComponentType::TRANSFORM));

    if (transform == nullptr) return;

    glm::vec3 position = transform->position;
    glm::vec3 rotation = transform->rotation;
    glm::vec3 scale = transform->scale;
}

TransformComponent* CameraComponent::GetTransform() const {
    return transform;
}

void CameraComponent::SelectPickedGameObject()
{
    if (!App::GetInstance().scene->GetOctree()) return;

    transform = static_cast<TransformComponent*>(owner->GetComponent(ComponentType::TRANSFORM));

    if (transform == nullptr) return;

    ImVec2 mouse = ImGui::GetMousePos();
    float x = mouse.x - App::GetInstance().render->m_sceneMousePos.x;
    float y = mouse.y - App::GetInstance().render->m_sceneMousePos.y;

    if (x < 0.0f || y < 0.0f || x >= App::GetInstance().render->m_sceneWindowSize.x || y >= App::GetInstance().render->m_sceneWindowSize.y) return;

    float sceneSpaceX = (2.f * x) / App::GetInstance().render->m_sceneWindowSize.x - 1.f;
    float sceneSpaceY = 1.f - (2.f * y) / App::GetInstance().render->m_sceneWindowSize.y;

    glm::mat4 invProjection = glm::inverse(projectionMatrix);
    glm::mat4 invView = glm::inverse(viewMatrix);

    glm::vec4 clipPosition(sceneSpaceX, sceneSpaceY, -1.0f, 1.0f);

    glm::vec4 viewPosition = invProjection * clipPosition;

    if (std::abs(viewPosition.w) < 1e-10) return;
    viewPosition /= viewPosition.w;

    glm::vec3 viewDirection = glm::normalize(glm::vec3(viewPosition));

    glm::vec3 worldDirection = glm::normalize(glm::vec3(invView * glm::vec4(viewDirection, 0.0f)));

    GameObject* pickedGO = App::GetInstance().scene->GetOctree()->GetClickedGameObject(transform->position, worldDirection);
    if (pickedGO) {
        App::GetInstance().scene->SetSelectedGameObject(pickedGO);
    }
}