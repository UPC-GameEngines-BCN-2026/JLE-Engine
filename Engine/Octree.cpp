#include "Octree.h"
#include "Components/MeshComponent.h"

Engine::Octree::Octree(const AABB& sceneAABB, uint8_t maxDepth, uint32_t maxObjectsPerNode) {
	m_root = new Node(sceneAABB);
	m_maxDepth = maxDepth;
	m_maxObjectsPerNode = maxObjectsPerNode;
}

void Engine::Octree::Clear() {
	ClearInternal(m_root);
}

void Engine::Octree::ClearInternal(Node* node)
{
	if (node == nullptr) return;

	for (Node* child : node->children) {
		ClearInternal(child);
	}

	delete node;
}

void Engine::Octree::RenderDebug() const {
	RenderDebugInternal(m_root);
}

void Engine::Octree::RenderDebugInternal(Node* node) const {
	if (node == nullptr) return;

	//Mesh* mesh = GetAABBfromMesh(node->aabb);
	//mesh->Render();
	for (GameObject* gameObject : node->gameObjects) {
		Mesh mesh;
		std::vector<GLuint> indices;
		gameObject->GetAABB().GetVertex();
	}

	for (Node* child : node->children) {
		RenderDebugInternal(child);
	}
}

void Engine::Octree::Insert(GameObject* gameObject)
{
	InsertInternal(m_root, gameObject, 0);
}

void Engine::Octree::InsertInternal(Node* node, GameObject* gameObject, uint8_t depth)
{
	if (depth > m_maxDepth) return;
	//intersect node AABB with GameObject, if outside: return
	//check if its a leaf, if it is, insert G.O. in the node
	// if we are over capacity, what do we do?
	// if we have maximum depth, what do we do?
	//if not a leaf, call recursively InsertInternal

}

void Engine::Octree::Remove(GameObject* gameObject) {
	RemoveInternal(m_root,gameObject);
}

void Engine::Octree::RemoveInternal(Node* node, GameObject* gameObject)
{
	if (node == nullptr) return;

	auto it = std::find(node->gameObjects.begin(), node->gameObjects.end(), gameObject);

	if (it != node->gameObjects.end()) {
		node->gameObjects.erase(it);
		return;
	}

	for (Node* child : node->children) {
		RemoveInternal(child, gameObject);
	}
}

void Engine::Octree::CollectGameObjectsIntersectionWithRay(glm::vec3 rayOrigin, glm::vec3 rayDirection, std::vector<GameObject*>& objects)
{
	for (auto gameObject : objects) {
		CollectGameObjectsIntersectionWithRayInternal(m_root, rayOrigin, rayDirection, gameObject);
	}
}

void Engine::Octree::CollectGameObjectsIntersectionWithRayInternal(Node* node, const glm::vec3& rayOrigin, const glm::vec3 rayDirection, GameObject* gameObject)
{

}