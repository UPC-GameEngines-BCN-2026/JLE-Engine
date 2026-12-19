#pragma once
//ordered by alphabet
#include <array>
#include <vector>
#include <functional>

#include "../Engine/GameObject.h"

namespace Engine
{
	class FrustrumCulling;

	class Octree
	{
		struct RayCollision {
			float t;
		};

		struct ClosestHit{
			GameObject* closestGameObject = nullptr; 
			float closestT = 1e10;
		};

		struct Node { //inside because of invisibility. No need for others to know about Node
			static constexpr size_t CHILD_NODE_COUNT = 8;
			AABB aabb;
			std::vector<GameObject*> gameObjects;
			std::array<Node*, CHILD_NODE_COUNT> children{};

			Node() {}
			Node(const AABB& nodeAABB) : aabb(nodeAABB) {}

			bool IsLeaf() const {
				for (const Node* child : children) {
					if (child != nullptr) {
						return false;
					}

				}
				return true;
			}
 		};

		Node* m_root;
		uint8_t m_maxDepth = 20;
		uint32_t m_maxObjectsPerNode = 5;

		AABB m_lastRootAABB;

	private:
		void ClearInternal(Node* node);

		void RenderDebugInternal(Node* node);
		void AABBDebugDraw(GameObject* gameObject);
		void InsertInternal(Node* node, GameObject* gameObject, uint8_t depth);
		void RemoveInternal(Node* node, GameObject* gameObject);
		void CollectGameObjectsIntersectionWithRayInternal(Node* node, const glm::vec3& rayOrigin, const glm::vec3& rayDirection, std::vector<GameObject*>* objects = nullptr, ClosestHit* closestHit = nullptr);
		bool RayCollidesAABB(const glm::vec3& rayOrigin, const glm::vec3& rayDirection, const glm::vec3& min, const glm::vec3& max, RayCollision& rayCollision = RayCollision());
		bool AABBsIntersect(const AABB& aabb1, const AABB& aabb2);
		bool IsAABBInside(const AABB& aabb1, const AABB& aabb2); //Is aabb1 inside aabb2?
		void GetGameObjectsInFrustrumInternal(Node* node, std::vector<GameObject*>& gameObjects, FrustrumCulling* frustrum);

	public:
		Octree(const AABB& sceneAABB, uint8_t maxDepth, uint32_t maxObjectsPerNode);
		~Octree();
		void Clear();

		void RenderDebug();
		void Insert(GameObject* gameObject);
		void Remove(GameObject* gameObject);
		void CollectGameObjectsIntersectionWithRay(glm::vec3& rayOrigin, glm::vec3& rayDirection, std::vector<GameObject*>& objects);
		GameObject* GetClickedGameObject(const glm::vec3& rayOrigin, const glm::vec3& rayDirection);
		void GetGameObjectsInFrustrum(std::vector<GameObject*>& gameObjects, FrustrumCulling* frustrum);
		//Call only after clearing!
		void Reset();
	};
}