#include "CameraComponent.h"
#include "../GameObject.h"
#include "TransformComponent.h"

void CameraComponent::Update() {
    if (!active) return;

    transform = static_cast<TransformComponent*>(owner->GetComponent(ComponentType::TRANSFORM));

    if (transform == nullptr) return;

    glm::vec3 position = transform->position;
    glm::vec3 rotation = transform->rotation;
    glm::vec3 scale = transform->scale;
}

TransformComponent* CameraComponent::GetTransform() const {
    return transform;
}