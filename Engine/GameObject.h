#pragma once
#include <iostream>
#include "../Engine/Component.h"
#include <vector>

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "AABB.h"

class TransformComponent;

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

	const AABB& GetAABB() { return aabb; }
	void SetAABB(const AABB& aabb) { this->aabb = aabb; }
	void SetAABB(const glm::vec3& min, const glm::vec3& max) { aabb.Set(min, max); }

public:
	Component* GetComponent(const ComponentType& type);
	void GetAllGameObjects(std::vector<GameObject*>& vec); //call only with the rootGameObject

	std::vector<std::unique_ptr<GameObject>>& GetChildren() { return children; }
	bool HasChildren() { return !children.empty(); }
	void AddChild(std::unique_ptr<GameObject> gameObject);
	std::unique_ptr<GameObject> RemoveChild(GameObject* child);

	bool IsDescendantOf(GameObject* ancestor);

	void ApplyTransformation(const glm::mat4& model); //Use when multiple transforms value can change. If only one, use specific functions.
	void SetPosition(const glm::vec3& pos); //Also applies to descendants

	std::string name = "GameObject";
	bool active = true;

	
	GameObject* parent = nullptr;
private:
	std::vector<std::unique_ptr<Component>> components;
	std::vector<std::unique_ptr<GameObject>> children;
	
	//std::vector<GameObject*> children;

	std::string id = "0";
	Component& CreateComponent(const ComponentType& type);

	AABB aabb;
};