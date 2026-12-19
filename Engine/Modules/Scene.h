#pragma once
#include "../Module.h"
#include "../GameObject.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <vector>
#include "glm/glm.hpp"

class GameObject;
class Primitive;
class TransformComponent;
class CameraComponent;

namespace Engine {
	class Octree;
}

namespace Engine {
	class Scene : public Module {
	public:
		Scene();
		~Scene();

		bool Awake();
		bool Start();
		bool Update();

		bool LoadScene(const std::filesystem::path& path, bool preserveCamera = false);

		bool CleanUp() override;

		std::vector<GameObject*> GetGameObjects();
		GameObject* GetRootGameObject() { return m_rootGameObject.get(); }
		std::unique_ptr<GameObject> ExtractRootGameObject();

		void AddGameObject(std::unique_ptr<GameObject>& gameObject);
		bool DeleteGameObject(GameObject* gameObject);

		GameObject* GetSelectedGameObject() { return m_selectedGameObject; }
		void SetSelectedGameObject(GameObject* newSelectedGameObject) { m_selectedGameObject = newSelectedGameObject; }

		std::unique_ptr<GameObject> CreateCamera(glm::vec3 position, std::string name);
		std::unique_ptr<GameObject> CreatePrimitive(Primitive& primitive, glm::vec3 position, std::string name = "Primitive");

		Engine::Octree* const GetOctree() { return m_octree; }
		void RegisterInOctree(GameObject* go);
		void ResetOctree();

		bool m_setOctree = false;
	private:
		friend void TransformAABB(const AABB& local, const glm::mat4& model, glm::vec3& outMin, glm::vec3& outMax);

	private:
		std::unique_ptr<GameObject> m_rootGameObject;
		std::vector<std::unique_ptr<GameObject>> m_gameObjects;
		GameObject* m_selectedGameObject = nullptr;

		Engine::Octree* m_octree = nullptr;
	};
}