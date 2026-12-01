#include "Camera.h"
#include "../../Editor/App.h"
#include "Windows.h"
#include "Render.h"
#include "../../Engine/Components/CameraComponent.h"


Camera::Camera() : Module() {
    name = "camera";
}

Camera::~Camera() {
}

bool Camera::Update() {
    UpdateCameraPosition();
    return true;
}

void Camera::UpdateCameraPosition() {
	if (activeCamera == nullptr) return;

    float cameraFov = activeCamera->fov;
    auto* transform = activeCamera->GetTransform();
    if (transform == nullptr) return;
    glm::vec3& position = transform->position;
    radYaw = glm::radians(activeCamera->yaw);
    radPitch = glm::radians(activeCamera->pitch);

    if (isOrbiting) {
        UpdateOrbitPosition();
    }

    // View Matrix
    direction.x = cos(radYaw) * cos(radPitch);
    direction.y = sin(radPitch);
    direction.z = sin(radYaw) * cos(radPitch);

    activeCamera->viewMatrix = glm::lookAt(position, position + direction, y_axis);
    // Model Matrix
    activeCamera->projectionMatrix = glm::rotate(modelMatrix, glm::radians(rotation), y_axis);
    activeCamera->projectionMatrix = glm::perspective(glm::radians(activeCamera->fov), static_cast<float>(App::GetInstance().windows->SCREEN_WIDTH) / static_cast<float>(App::GetInstance().windows->SCREEN_HEIGHT), activeCamera->nearPlane, activeCamera->farPlane);

    return;
}

void Camera::UpdateOrbitPosition() {
    glm::vec3 offset;
    glm::vec3& position = activeCamera->GetTransform()->position;
    radYaw = glm::radians(activeCamera->yaw);
    radPitch = glm::radians(activeCamera->pitch);

    offset.x = obitDistasnce * cos(radPitch) * cos(radYaw);
    offset.y = obitDistasnce * sin(radPitch);
    offset.z = obitDistasnce * cos(radPitch) * sin(radYaw);

    position = orbitCentre + offset;

	direction = glm::normalize(orbitCentre - position);

    activeCamera->viewMatrix = glm::lookAt(position, orbitCentre, y_axis);

	return;
}

void Camera::SetActiveCamera(CameraComponent* camera) {
    activeCamera = camera;
}

CameraComponent* Camera::GetActiveCamera() const {
    return activeCamera;
}