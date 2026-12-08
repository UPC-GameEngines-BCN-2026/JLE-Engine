#pragma once
#include "../Module.h"
#include <iostream>
#include <vector>
#include "glm/glm.hpp"

class GameObject;
class Primitive;
class TransformComponent;

namespace Engine {
	class Octree;
}

class Scene : public Module {
public:
	Scene();
	~Scene();

	bool Awake();
	bool Start();
	bool Update();

	std::vector<GameObject*> GetGameObjects();
	GameObject* GetRootGameObject() { return m_rootGameObject.get(); }

	void AddGameObject(std::unique_ptr<GameObject>& gameObject);

	GameObject* GetSelectedGameObject() { return m_selectedGameObject; }
	void SetSelectedGameObject(GameObject* newSelectedGameObject) { m_selectedGameObject = newSelectedGameObject; }
	
	std::unique_ptr<GameObject> CreateCamera(glm::vec3 position, std::string name);
	std::unique_ptr<GameObject> CreatePrimitive(Primitive& primitive, glm::vec3 position, std::string name = "Primitive");

	Engine::Octree* const GetOctree() { return m_octree; }
	void RegisterInOctree(GameObject* go);
	void ResetOctree();

private:
	std::unique_ptr<GameObject> m_rootGameObject;
	std::vector<std::unique_ptr<GameObject>> m_gameObjects;
	GameObject* m_selectedGameObject = nullptr;

	Engine::Octree* m_octree;
};