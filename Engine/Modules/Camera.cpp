#include "Camera.h"
#include "../../Editor/App.h"
#include "Windows.h"
#include "Render.h"
#include "../../Engine/Components/CameraComponent.h"

Engine::Camera::Camera() : Module() {
    m_name = "camera";
}

Engine::Camera::~Camera() {
}

bool Engine::Camera::Update() {
    UpdateCameraPosition();
    return true;
}

void Engine::Camera::UpdateCameraPosition() {
	if (m_activeCamera == nullptr) return;

    float cameraFov = m_activeCamera->m_fov;
    auto* transform = m_activeCamera->GetTransform();
    if (transform == nullptr) return;
    glm::vec3& position = transform->m_position;
    m_radYaw = glm::radians(m_activeCamera->m_yaw);
    m_radPitch = glm::radians(m_activeCamera->m_pitch);

    if (m_isOrbiting) {
        UpdateOrbitPosition();
    }
    else {
        // View Matrix
        m_direction.x = cos(m_radYaw) * cos(m_radPitch);
        m_direction.y = sin(m_radPitch);
        m_direction.z = sin(m_radYaw) * cos(m_radPitch);

        m_activeCamera->m_viewMatrix = glm::lookAt(position, position + m_direction, m_Y_axis);
    }
    
    // Model Matrix
    m_activeCamera->m_projectionMatrix = glm::perspective(glm::radians(m_activeCamera->m_fov), static_cast<float>(App::GetInstance().windows->m_SCREEN_WIDTH) / static_cast<float>(App::GetInstance().windows->m_SCREEN_HEIGHT), m_activeCamera->m_nearPlane, m_activeCamera->m_farPlane);

    m_activeCamera->GetTransform()->Update();

    return;
}

void Engine::Camera::UpdateOrbitPosition() {
    glm::vec3 offset;
    glm::vec3& position = m_activeCamera->GetTransform()->m_position;
    m_radYaw = glm::radians(m_activeCamera->m_yaw);
    m_radPitch = glm::radians(m_activeCamera->m_pitch);

    offset.x = m_obitDistasnce * cos(m_radPitch) * cos(m_radYaw);
    offset.y = m_obitDistasnce * sin(m_radPitch);
    offset.z = m_obitDistasnce * cos(m_radPitch) * sin(m_radYaw);

    position = m_orbitCentre + offset;

	m_direction = glm::normalize(m_orbitCentre - position);

    m_activeCamera->m_viewMatrix = glm::lookAt(position, m_orbitCentre, m_Y_axis);

    m_activeCamera->GetTransform()->Update();

	return;
}

void Engine::Camera::SetActiveCamera(CameraComponent* camera) {
    m_activeCamera = camera;
}

CameraComponent* Engine::Camera::GetActiveCamera() const {
    return m_activeCamera;
}