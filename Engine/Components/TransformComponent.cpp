#include "TransformComponent.h"

void TransformComponent::Update() {
    m_modelMat = glm::translate(glm::mat4(1.0f), m_position)* glm::mat4_cast(m_rotationQuat)* glm::scale(glm::mat4(1.0f), m_scale);
}

void TransformComponent::SetRotationQuat(const glm::quat& q) {
    m_rotationQuat = glm::normalize(q);
    m_rotation = glm::degrees(glm::eulerAngles(m_rotationQuat));
}

void TransformComponent::SetRotationEuler(const glm::vec3& degrees) {
    m_rotation = degrees;
    m_rotationQuat = glm::quat(glm::radians(degrees));
}