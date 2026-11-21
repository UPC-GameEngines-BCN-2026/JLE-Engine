#pragma once
//ordered by alphabet
#include <array>
#include <vector>

#include "../Engine/GameObject.h"

namespace Engine
{
	class Octree
	{
		struct Node { //inside because of invisibility. No need for others to know about Node
			static constexpr size_t CHILD_NODE_COUNT = 8;
			AABB aabb;
			std::vector<GameObject*> gameObjects;
			std::array<Node*, CHILD_NODE_COUNT> children;

			//More info is needed

			Node() {}
			Node(const AABB& nodeAABB) { this->aabb = nodeAABB; }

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

	private:
		void ClearInternal(Node* node);

		void RenderDebugInternal(Node* node) const;
		void AABBDebugDraw(GameObject* gameObject);
		void InsertInternal(Node* node, GameObject* gameObject, uint8_t depth);
		void RemoveInternal(Node* node, GameObject* gameObject);
		void CollectGameObjectsIntersectionWithRayInternal(Node* node, const glm::vec3& rayOrigin, const glm::vec3 rayDirection, std::vector<GameObject*>& objects); //traverse the tree, then Ray AABB test: if passes -> add it in gameObject vector
		bool RayCollidesAABB(const glm::vec3& rayOrigin, const glm::vec3& rayDirection, const glm::vec3& min, const glm::vec3& max);
		bool AABBsIntersect(const AABB& aabb1, const AABB& aabb2);
		bool IsAABBInside(const AABB& aabb1, const AABB& aabb2); //Is aabb1 inside aabb2?

	public:
		Octree(const AABB& sceneAABB, uint8_t maxDepth, uint32_t maxObjectsPerNode);

		void Clear();

		void RenderDebug() const;
		void Insert(GameObject* gameObject);
		void Remove(GameObject* gameObject);
		void CollectGameObjectsIntersectionWithRay(glm::vec3 rayOrigin, glm::vec3 rayDirection, std::vector<GameObject*>& objects);
	};
}