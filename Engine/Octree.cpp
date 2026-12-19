#include "Octree.h"
#include "Components/MeshComponent.h"
#include "../Modules/ShaderManager.h"
#include "../Modules/Render.h"
#include "../Editor/Log.h"
#include "../Frustrum Culling/FrustrumCulling.h"

Engine::Octree::Octree(const AABB& sceneAABB, uint8_t maxDepth, uint32_t maxObjectsPerNode) {
	m_lastRootAABB = sceneAABB;
	m_root = new Node(sceneAABB);
	m_maxDepth = maxDepth;
	m_maxObjectsPerNode = maxObjectsPerNode;
}

Engine::Octree::~Octree() {
	Clear();
}

void Engine::Octree::Clear() {
	ClearInternal(m_root);
	m_root = nullptr;
}

void Engine::Octree::Reset() 
{
	m_root = new Node(m_lastRootAABB);
}

void Engine::Octree::ClearInternal(Node* node)
{
	if (node == nullptr) return;

	for (Node* child : node->children) {
		ClearInternal(child);
	}

	delete node;
}

void Engine::Octree::RenderDebug() {
	RenderDebugInternal(m_root);
}

void Engine::Octree::RenderDebugInternal(Node* node) {
	if (node == nullptr) return;

	App::GetInstance().render->GetDebugDraw()->AddAABB(node->aabb, OwnerAABB::NODE);

	for (GameObject* gameObject : node->gameObjects) {
		AABBDebugDraw(gameObject);
	}

	for (Node* child : node->children) {
		RenderDebugInternal(child);
	}
}

void Engine::Octree::AABBDebugDraw(GameObject* gameObject)
{
	App::GetInstance().render->GetDebugDraw()->AddAABB(gameObject->GetAABB(), OwnerAABB::GAME_OBJECT);
}

void Engine::Octree::Insert(GameObject* gameObject)
{
	InsertInternal(m_root, gameObject, 0);
}

void Engine::Octree::InsertInternal(Node* node, GameObject* gameObject, uint8_t depth)
{
	if (!IsAABBInside(gameObject->GetAABB(), node->aabb)) return;

	if (node->IsLeaf()) {
		if (node->gameObjects.size() < m_maxObjectsPerNode) {
			node->gameObjects.emplace_back(gameObject);
			return;
		}
		//subdivide and redistribute
		if (depth < m_maxDepth) {
			std::vector<GameObject*> gameObjects = node->gameObjects;
			gameObjects.emplace_back(gameObject);
			node->gameObjects.clear();

			std::vector<AABB> subAABBs = node->aabb.GetSubAABB();
			for (size_t i = 0; i < 8; ++i) {
				node->children[i] = new Node(subAABBs[i]);
			}

			for (auto gameObjectToMove : gameObjects) {
				InsertInternal(node, gameObjectToMove, depth);
			}

			return;
		}
		
		node->gameObjects.emplace_back(gameObject);
		return;
	}

	for (auto child : node->children) {
		if (IsAABBInside(gameObject->GetAABB(), child->aabb)) {
			InsertInternal(child, gameObject, depth + 1);
			return;
		}
	}

	node->gameObjects.emplace_back(gameObject);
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

void Engine::Octree::CollectGameObjectsIntersectionWithRay(glm::vec3& rayOrigin, glm::vec3& rayDirection, std::vector<GameObject*>& objects)
{
	CollectGameObjectsIntersectionWithRayInternal(m_root, rayOrigin, rayDirection, &objects);
}

GameObject* Engine::Octree::GetClickedGameObject(const glm::vec3& rayOrigin, const glm::vec3& rayDirection)
{
	ClosestHit closestHit;
	CollectGameObjectsIntersectionWithRayInternal(m_root, rayOrigin, rayDirection, nullptr, &closestHit);
	return closestHit.closestGameObject;
}

void Engine::Octree::GetGameObjectsInFrustrum(std::vector<GameObject*>& gameObjects, FrustrumCulling* frustrum)
{
	GetGameObjectsInFrustrumInternal(m_root, gameObjects, frustrum);
}

void Engine::Octree::GetGameObjectsInFrustrumInternal(Node* node, std::vector<GameObject*>& gameObjects, FrustrumCulling* frustrum)
{
	if (node == nullptr) return;

	if (frustrum->ContainsAABB(node->aabb) == BoxSideOfFrustrum::OUTSIDE) return;

	std::vector<GameObject*> toAdd;
	for (const auto& gameObject : node->gameObjects) {
		BoxSideOfFrustrum side = frustrum->ContainsAABB(gameObject->GetAABB());
		if (side != BoxSideOfFrustrum::OUTSIDE) {
			toAdd.push_back(gameObject);
		}
	}

	gameObjects.insert(gameObjects.begin(), toAdd.begin(), toAdd.end());

	for (auto& child : node->children) {
		GetGameObjectsInFrustrumInternal(child, gameObjects, frustrum);
	}
}

void Engine::Octree::CollectGameObjectsIntersectionWithRayInternal(Node* node, const glm::vec3& rayOrigin, const glm::vec3& rayDirection, std::vector<GameObject*>* objects, ClosestHit* closestHit)
{
	if (node == nullptr) return;

	glm::vec3 min, max;
	node->aabb.GetMinMax(min, max);

	RayCollision rayCollision;
	if (!RayCollidesAABB(rayOrigin, rayDirection, min, max, rayCollision)) return;

	for (GameObject* gameObject : node->gameObjects) {
		gameObject->GetAABB().GetMinMax(min, max);
		if (RayCollidesAABB(rayOrigin, rayDirection, min, max, rayCollision)) {
			if (objects) {
				objects->push_back(gameObject);
			}

			if (closestHit) {
				float t = std::max(rayCollision.t, 0.f);
				if (t < closestHit->closestT) {
					closestHit->closestT = t;
					closestHit->closestGameObject = gameObject;
				}
			}
		}
	}

	for (Node* child : node->children) {
		CollectGameObjectsIntersectionWithRayInternal(child, rayOrigin, rayDirection, objects, closestHit);
	}
}

bool Engine::Octree::RayCollidesAABB(const glm::vec3& rayOrigin, const glm::vec3& rayDirection, const glm::vec3& min, const glm::vec3& max, RayCollision& rayCollision)
{
	float tIn = -1e10f;
	float tOut = 1e10f;

	for (int axis = 0; axis < 3; ++axis) {
		if (std::abs(rayDirection[axis]) < 1e-10f) {
			if (rayOrigin[axis] < min[axis] || rayOrigin[axis] > max[axis]) {
				return false;
			}
			continue;
		}

		float t1 = (min[axis] - rayOrigin[axis]) / rayDirection[axis];
		float t2 = (max[axis] - rayOrigin[axis]) / rayDirection[axis];

		if (t1 > t2) std::swap(t1, t2);

		tIn = std::max(tIn, t1);
		tOut = std::min(tOut, t2);

		if (tIn > tOut) return false;
	}

	rayCollision.t = tIn;
	return tOut >= 0.f;
}

bool Engine::Octree::AABBsIntersect(const AABB& aabb1, const AABB& aabb2)
{
	glm::vec3 min1, max1;
	aabb1.GetMinMax(min1, max1);
	glm::vec3 min2, max2;
	aabb2.GetMinMax(min2, max2);

	for (int axis = 0; axis < 3; ++axis) {
		if (max1[axis] < min2[axis] || min1[axis] > max2[axis]) {
			return false;
		}
	}

	return true;
}

bool Engine::Octree::IsAABBInside(const AABB& aabb1, const AABB& aabb2)
{
	glm::vec3 min1, max1;
	aabb1.GetMinMax(min1, max1);
	glm::vec3 min2, max2;
	aabb2.GetMinMax(min2, max2);

	for (int axis = 0; axis < 3; ++axis) {
		if (!(min1[axis] >= min2[axis] && max1[axis] <= max2[axis])) return false;
	}

	return true;
}