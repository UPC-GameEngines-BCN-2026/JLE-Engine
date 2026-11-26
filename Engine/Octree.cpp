#include "Octree.h"
#include "Components/MeshComponent.h"

#include "../Editor/Log.h"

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

void Engine::Octree::RenderDebug() {
	RenderDebugInternal(m_root);
}

void Engine::Octree::RenderDebugInternal(Node* node) {
	if (node == nullptr) return;

	for (GameObject* gameObject : node->gameObjects) {
		AABBDebugDraw(gameObject);
	}

	for (Node* child : node->children) {
		RenderDebugInternal(child);
	}
}

void Engine::Octree::AABBDebugDraw(GameObject* gameObject)
{
	Mesh mesh;
	for (const auto& vertex : gameObject->GetAABB().GetVertex()) {
		mesh.m_Positions.emplace_back(vertex.x);
		mesh.m_Positions.emplace_back(vertex.y);
		mesh.m_Positions.emplace_back(vertex.z);

		/*mesh.
		vertices.emplace_back(255.f);
		vertices.emplace_back(255.f);
		vertices.emplace_back(255.f);*/

		mesh.m_TextCoords.emplace_back(Vector2f(1.f, 1.f));
	}

	mesh.m_Indices = {

	3, 2, 6,
	6, 7, 3,

	0, 1, 5,
	5, 4, 0,

	0, 4, 7,
	7, 3, 0,

	1, 5, 6,
	6, 2, 1,

	0, 1, 2,
	2, 3, 0,

	4, 5, 6,
	6, 7, 4

	};

	glGenVertexArrays(1, &mesh.m_VAO);
	glGenBuffers(1, &mesh.m_VBO);
	glGenBuffers(1, &mesh.m_EBO);

	glBindVertexArray(mesh.m_VAO);

	glBindBuffer(GL_ARRAY_BUFFER, mesh.m_VBO);
	glBufferData(GL_ARRAY_BUFFER, mesh.m_Positions.size() * sizeof(float), mesh.m_Positions.data(), GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.m_EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh.m_Indices.size() * sizeof(int), mesh.m_Indices.data(), GL_STATIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(2);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));

	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	mesh.Render(nullptr);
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

GameObject* Engine::Octree::GetClickedGameObject(const glm::vec3& rayOrigin, const glm::vec3 rayDirection)
{
	ClosestHit closestHit;
	CollectGameObjectsIntersectionWithRayInternal(m_root, rayOrigin, rayDirection, nullptr, &closestHit);
	return closestHit.closestGameObject;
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