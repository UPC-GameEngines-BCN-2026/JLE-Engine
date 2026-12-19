#pragma once
#include "CameraComponent.h"
#include "../GameObject.h"
#include "TransformComponent.h"

#include "../../Editor/App.h"
#include "../Modules/Scene.h"
#include "../Octree.h"

#include "../Modules/Input.h"
#include "../Modules/Render.h"

#include "../Frustrum Culling/FrustrumCulling.h"

CameraComponent::CameraComponent() {
    m_type = ComponentType::CAMERA;
    m_frustrum = new Engine::FrustrumCulling();
    m_frustrum->SetCamera(this);
}

CameraComponent::CameraComponent(GameObject* owner) {
    this->m_owner = owner;
    m_type = ComponentType::CAMERA;
    m_frustrum = new Engine::FrustrumCulling();
    m_frustrum->SetCamera(this);
}

CameraComponent::~CameraComponent() {
    CleanUp();
}

void CameraComponent::Update() {
    m_transform = static_cast<TransformComponent*>(m_owner->GetComponent(ComponentType::TRANSFORM));
    /*if renderDebug*/m_frustrum->RenderDebug();
    if (!m_active) return;

    if (m_transform == nullptr) return;

    glm::vec3 position = m_transform->m_position;
    glm::vec3 rotation = m_transform->m_rotation;
    glm::vec3 scale = m_transform->m_scale;
}

TransformComponent* CameraComponent::GetTransform() const {
    return static_cast<TransformComponent*>(m_owner->GetComponent(ComponentType::TRANSFORM));
}

void CameraComponent::CleanUp() {
    delete m_frustrum;
    m_frustrum = nullptr;
}

void CameraComponent::SelectPickedGameObject()
{
    if (!App::GetInstance().scene->GetOctree()) return;

    m_transform = static_cast<TransformComponent*>(m_owner->GetComponent(ComponentType::TRANSFORM));

    if (m_transform == nullptr) return;

    ImVec2 mouse = ImGui::GetMousePos();
    float x = mouse.x - App::GetInstance().render->m_sceneMousePos.x;
    float y = mouse.y - App::GetInstance().render->m_sceneMousePos.y;

    if (x < 0.0f || y < 0.0f || x >= App::GetInstance().render->m_sceneWindowSize.x || y >= App::GetInstance().render->m_sceneWindowSize.y) return;

    float sceneSpaceX = (2.f * x) / App::GetInstance().render->m_sceneWindowSize.x - 1.f;
    float sceneSpaceY = 1.f - (2.f * y) / App::GetInstance().render->m_sceneWindowSize.y;

    glm::mat4 invProjection = glm::inverse(m_projectionMatrix);
    glm::mat4 invView = glm::inverse(m_viewMatrix);

    glm::vec4 clipPosition(sceneSpaceX, sceneSpaceY, -1.0f, 1.0f);

    glm::vec4 viewPosition = invProjection * clipPosition;

    if (std::abs(viewPosition.w) < 1e-10) return;
    viewPosition /= viewPosition.w;

    glm::vec3 viewDirection = glm::normalize(glm::vec3(viewPosition));

    glm::vec3 worldDirection = glm::normalize(glm::vec3(invView * glm::vec4(viewDirection, 0.0f)));

    GameObject* pickedGO = App::GetInstance().scene->GetOctree()->GetClickedGameObject(m_transform->m_position, worldDirection);
    if (pickedGO) {
        App::GetInstance().scene->SetSelectedGameObject(pickedGO);
    }
}