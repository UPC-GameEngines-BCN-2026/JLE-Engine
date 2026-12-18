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

	std::string GetID() { return this->m_id; }

	void SetParent(GameObject* p) { if (m_parent) m_parent = nullptr; m_parent = p; }

	const AABB& GetAABB() { return m_aabb; }
	void SetAABB(const AABB& aabb) { this->m_aabb = aabb; }
	void SetAABB(const glm::vec3& min, const glm::vec3& max) { m_aabb.Set(min, max); }

	glm::mat4 GetWorldMatrix();

public:
	Component* GetComponent(const ComponentType& type);
	void GetAllGameObjects(std::vector<GameObject*>& vec); //call only with the rootGameObject

	std::vector<std::unique_ptr<GameObject>>& GetChildren() { return m_children; }
	bool HasChildren() { return !m_children.empty(); }
	void AddChild(std::unique_ptr<GameObject> gameObject);
	std::unique_ptr<GameObject> RemoveChild(GameObject* child);

	bool IsDescendantOf(GameObject* ancestor);

	void ApplyTransformation(const glm::mat4& model); //Use when multiple transforms value can change. If only one, use specific functions.
	void SetPosition(const glm::vec3& pos); //Also applies to descendants

	std::string m_name = "GameObject";
	bool m_active = true;
	
	GameObject* m_parent = nullptr;
private:
	std::vector<std::unique_ptr<Component>> m_components;
	std::vector<std::unique_ptr<GameObject>> m_children;
	
	//std::vector<GameObject*> children;

	std::string m_id = "0";
	Component& CreateComponent(const ComponentType& type);

	AABB m_aabb;
};