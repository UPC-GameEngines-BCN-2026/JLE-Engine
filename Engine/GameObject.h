#pragma once
#include <iostream>
#include "../Engine/Component.h"
#include <vector>
//#include "uuid.h"

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

class GameObject {
public:
	/*GameObject() {
		id = uuid::generate_uuid_v4();
	}
	GameObject(std::string name) {
		this->name = name;
		id = uuid::generate_uuid_v4();
	}
	GameObject(std::string name, std::string id) {
		this->name = name;
		this->id = id;
	}*/
	GameObject();

	~GameObject();

	void CreateComponents(const std::vector<ComponentType>& newComponents);
	glm::vec3 GetPosition();

	void Update();

	void Render();

	void RenderWireframe();
	void RenderNormalsPerTriangle();
	void RenderVertexNormals();

	std::string GetID() { return this->id; }
public:
	Component* GetComponent(ComponentType type);
	void GetAllGameObjects(std::vector<GameObject*>& vec); //call only with the rootGameObject

	bool HasChildren() { return !children.empty(); }

	std::string name = "GameObject";
	bool active = true;

	std::vector<std::unique_ptr<Component>> components;

	std::vector<std::unique_ptr<GameObject>> children;
	GameObject* parent = nullptr;

private:
	std::string id = "0";
	Component& CreateComponent(ComponentType type);
};