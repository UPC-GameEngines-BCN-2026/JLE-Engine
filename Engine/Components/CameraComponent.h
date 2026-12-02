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
	CameraComponent() { type = ComponentType::CAMERA; }
	CameraComponent(GameObject* owner) { this->owner = owner; type = ComponentType::CAMERA; }

	~CameraComponent() {}

	void Enable() { active = true; }
	void Update();
	void Disable() { active = false; }

	void CleanUp() override {}

	TransformComponent* GetTransform() const;

	void SelectPickedGameObject();

	glm::mat4 viewMatrix{ 1.0f };
	glm::mat4 projectionMatrix{ 1.0f };

	float yaw = -90.0f;
	float pitch = 0.0f;

	float fov = 80.0f;
	float nearPlane = 0.1f;
	float farPlane = 1000.0f;

private:
	TransformComponent* transform = nullptr;
};