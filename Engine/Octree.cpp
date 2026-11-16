//#include "Octree.h"
//
//Engine::Octree::Octree(const AABB& sceneAABB, uint8_t maxDepth, uint32_t maxObjectsPerNode) {
//	m_root = new Node(sceneAABB);
//	m_maxDepth = maxDepth;
//	m_maxObjectsPerNode = maxObjectsPerNode;
//}
//
//void Engine::Octree::RenderDebug() const {
//	RenderDebugInternal(m_root);
//}
//
//void Engine::Octree::RenderDebugInternal(Node* node) const {
//	if (node == nullptr) return;
//
//	//Mesh* mesh = GetAABBfromMesh(node->aabb);
//	//mesh->Render();
//
//	for (Node* node : node->children) {
//		RenderDebugInternal(node);
//	}
//}
//
//void Engine::Octree::Insert(GameObject* gameObject)
//{
//	InsertInternal(m_root, gameObject, 0);
//}
//
//std::vector<GameObject*> Engine::Octree::CollectGameObjectsIntersectionWithRay()
//{
//	std::vector<GameObject*> gameObjects;
//	CollectGameObjectsIntersectionWithRayInternal(m_root, /*ray info*/, gameObject);
//}
//
//void Engine::Octree::InsertInternal(Node* node, GameObject* gameObject, uint8_t depth)
//{
//	if (depth > m_maxDepth) return;
//	//intersect node AABB with GameObject, if outside: return
//	//check if its a leaf, if it is, insert G.O. in the node
//	// if we are over capacity, what do we do?
//	// if we have maximum depth, what do we do?
//	//if not a leaf, call recursively InsertInternal
//
//}
//
//
//
