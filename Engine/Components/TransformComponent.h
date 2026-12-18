#pragma once

#include "../Component.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

class TransformComponent : public Component {
public:
	TransformComponent() { m_type = ComponentType::TRANSFORM; }
	TransformComponent(GameObject* owner) { this->m_owner = owner; m_type = ComponentType::TRANSFORM;}
	~TransformComponent() {}

	void Enable() { m_active = true; }
	void Update();
	void Disable() { m_active = false; }

	void CleanUp() override {}

	void SetRotationQuat(const glm::quat& q);
	void SetRotationEuler(const glm::vec3& degrees);

	glm::mat4 m_modelMat{1.0f};

	glm::vec3 m_position{ 0.0f };
	glm::vec3 m_scale{ 1.0f };
	glm::vec3 m_rotation{ 0.0f };

	glm::quat m_rotationQuat = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
};