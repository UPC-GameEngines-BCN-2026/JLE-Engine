#pragma once
#include <iostream>
#include "../Engine/Component.h"
#include <vector>

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "AABB.h"

class GameObject {
public:
	GameObject();
	GameObject(std::string name);
	GameObject(std::string name, std::string id);

	~GameObject();

	void CreateComponents(const std::vector<ComponentType>& newComponents);
	glm::vec3 GetPosition();

	void Update();

	void Render();

	void RenderWireframe();
	void RenderNormalsPerTriangle();
	void RenderVertexNormals();

	std::string GetID() { return this->id; }

	void SetParent(GameObject* p) { if (parent) parent = nullptr; parent = p; }

	AABB GetAABB() { return aabb; }
	void SetAABB(const AABB& aabb) { this->aabb = aabb; }

public:
	Component* GetComponent(const ComponentType& type);
	void GetAllGameObjects(std::vector<GameObject*>& vec); //call only with the rootGameObject

	//std::vector<GameObject*> GetChildren() { return children; }
	bool HasChildren() { return !children.empty(); }
	//void AddChild(GameObject* gameObject);
	//void RemoveChild(GameObject* gameObject);

	bool IsDescendantOf(GameObject* ancestor);

	std::string name = "GameObject";
	bool active = true;

	
	GameObject* parent = nullptr;
	std::vector<std::unique_ptr<GameObject>> children;
private:
	std::vector<std::unique_ptr<Component>> components;
	
	//std::vector<GameObject*> children;

	std::string id = "0";
	Component& CreateComponent(const ComponentType& type);

	AABB aabb;
};