#pragma once

#include "../Module.h"
#include "../../Editor/Log.h"

#include <iostream>
#include <memory>

// OpenGL
#include <glad/glad.h>
#include <SDL3/SDL.h>

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// ImGui
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_opengl3.h"

#include "ImGuizmo.h"

#include "../../Engine/Components/CameraComponent.h"

class GameObject;

class Camera : public Module {
public:
	Camera();
	~Camera();

	// Called each loop iteration
	bool Update();

	void SetActiveCamera(CameraComponent* camera);
	CameraComponent* GetActiveCamera() const;

private:
	void UpdateCameraPosition();
	void UpdateOrbitPosition();

public:

	glm::vec3 y_axis = glm::vec3(0.0f, 1.0f, 0.0f);

	glm::mat4 modelMatrix = 1.0f;

	glm::vec3 direction = glm::vec3(0.0f, 0.0f, 1.0f);

	float radYaw;
	float radPitch;
	float rotation = 0.0f;

	float sensitivity = 0.5f;
	float panningSensitivity = 0.1f;
	float movementSpeed = 5.0f;

	//Vars for the camera orbit controls
	glm::vec3 orbitCentre{ 0.0f };
	float obitDistasnce = -10.0f;
	bool isOrbiting = false;

private:
	CameraComponent* activeCamera = nullptr;
};