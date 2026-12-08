#include "TransformComponent.h"

void TransformComponent::Update() {
    //update model matrix
    m_modelMat = glm::mat4(1.0f);
    m_modelMat = glm::translate(m_modelMat, m_position);
    m_modelMat = glm::rotate(m_modelMat, glm::radians(m_rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
    m_modelMat = glm::rotate(m_modelMat, glm::radians(m_rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
    m_modelMat = glm::rotate(m_modelMat, glm::radians(m_rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
    m_modelMat = glm::scale(m_modelMat, m_scale);
}