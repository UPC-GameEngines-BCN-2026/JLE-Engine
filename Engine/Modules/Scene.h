#pragma once
#include "../Module.h"
#include <iostream>
#include <vector>
#include "glm/glm.hpp"

class GameObject;
class Primitive;

class Scene : public Module {
public:
	Scene();
	~Scene();

	bool Awake();
	bool Start();
	bool Update();

	std::vector<GameObject*> GetGameObjects();
	GameObject* GetRootGameObject() { return rootGameObject; }

	void AddGameObject(GameObject* gameObject);

	GameObject* GetSelectedGameObject() { return selectedGameObject; }
	void SetSelectedGameObject(GameObject* newSelectedGameObject) { selectedGameObject = newSelectedGameObject; }

	GameObject* CreatePrimitive(Primitive& primitive, glm::vec3 position, std::string name = "Primitive");

private:
	GameObject* rootGameObject;
	std::vector<GameObject*> gameObjects;
	GameObject* selectedGameObject = nullptr;
};