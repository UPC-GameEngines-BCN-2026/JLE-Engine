#include "../Component.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

class TransformComponent;

class CameraComponent : public Component {
public:
	CameraComponent() { type = ComponentType::TRANSFORM; }
	CameraComponent(GameObject* owner) { this->owner = owner; type = ComponentType::TRANSFORM; }
	~CameraComponent() {}

	void Enable() { active = true; }
	void Update();
	void Disable() { active = false; }

	void CleanUp() override {}

	glm::mat4 modelMat;

	float fov = 80.0f;
	float nearPlane = 0.1f;
	float farPlane = 1000.0f;

private:
	TransformComponent* transform = nullptr;
};