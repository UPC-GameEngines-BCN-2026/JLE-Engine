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
	GameObject* GetRootGameObject() { return rootGameObject.get(); }

	void AddGameObject(std::unique_ptr<GameObject>& gameObject);

	GameObject* GetSelectedGameObject() { return selectedGameObject; }
	void SetSelectedGameObject(GameObject* newSelectedGameObject) { selectedGameObject = newSelectedGameObject; }
	void ApplyTransformation(GameObject* gameObject, TransformComponent* transformComponent,const glm::mat4& model);

	std::unique_ptr<GameObject> CreatePrimitive(Primitive& primitive, glm::vec3 position, std::string name = "Primitive");

	Engine::Octree* const GetOctree() { return octree; }
	void RegisterInOctree(GameObject* go);

private:
	void ApplyTransformationInternal(GameObject* gameObject, const glm::mat4& transform);

private:
	std::unique_ptr<GameObject> rootGameObject;
	std::vector<std::unique_ptr<GameObject>> gameObjects;
	GameObject* selectedGameObject = nullptr;

	Engine::Octree* octree;
};