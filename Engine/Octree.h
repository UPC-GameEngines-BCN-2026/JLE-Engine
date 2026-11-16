//#pragma once
////ordered by alphabet
//#include <array>
//#include <vector>
//
//#include "../Engine/GameObject.h"
//
//namespace Engine
//{
//	//MOVE THIS OUT OF HERE
//	struct AABB {
//
//	};
//
//	class Octree
//	{
//		struct Node { //inside because of invisibility. No need for others to know about Node
//			static const size_t CHILD_NODE_COUNT = 8;
//
//			const size_t CHILD_NODE_COUNT = 8;
//			AABB aabb;
//			std::vector<GameObject*> gameObjects;
//			std::array<Node*, CHILD_NODE_COUNT> children;
//
//			//More info is needed
//
//			Node();
//			Node(const AABB& nodeAABB);
//
//			bool IsLeaf() const {
//				for (const Node* child : children) {
//					if (child != nullptr) {
//						return false;
//					}
//
//				}
//				return true;
//			}
// 		};
//
//		Node* m_root;
//		uint8_t m_maxDepth;
//		uint32_t m_maxObjectsPerNode;
//
//	private:
//		void RenderDebugInternal(Node* node) const;
//		void InsertInternal(Node* node, GameObject* gameObject, uint8_t depth);
//		void CollectGameObjectsIntersectionWithRayInternal(/*data*/); //traverse the tree, then Ray AABB test: if passes -> add it in gameObject vector
//	public:
//		//add this to cpp
//		Octree(const AABB& sceneAABB, uint8_t maxDepth, uint32_t maxObjectsPerNode);
//
//		void RenderDebug() const;
//		void Insert(GameObject* gameObject);
//		void CollectGameObjectsIntersectionWithRay(/*ray info*/);
//	};
//}