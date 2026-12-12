#pragma once

#include "../Component.h"
#include "../GameObject.h"
#include "TransformComponent.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

class GameObject;
class TransformComponent;

class CameraComponent : public Component {
public:
	CameraComponent() { m_type = ComponentType::CAMERA; }
	CameraComponent(GameObject* owner) { this->m_owner = owner; m_type = ComponentType::CAMERA; }

	~CameraComponent() {}

	void Enable() { m_active = true; }
	void Update();
	void Disable() { m_active = false; }

	void CleanUp() override {}

	TransformComponent* GetTransform() const;

	void SelectPickedGameObject();

	glm::mat4 m_viewMatrix{ 1.0f };
	glm::mat4 m_projectionMatrix{ 1.0f };

	float m_yaw = -90.0f;
	float m_pitch = 0.0f;

	float m_fov = 80.0f;
	float m_nearPlane = 0.1f;
	float m_farPlane = 1000.0f;

private:
	TransformComponent* m_transform = nullptr;
};