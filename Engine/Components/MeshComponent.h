#include "../Component.h"
#include <glad/glad.h>
#include "../Resources/Mesh.h"
#include <string>

namespace Engine {
	class ResourceManager;
}

class MeshComponent : public Component { 
public:
	MeshComponent() { m_type = ComponentType::MESH; }
	MeshComponent(GameObject* owner);

	~MeshComponent() override;

	void Enable() { m_active = true; }
	void Update();
	void Disable() { m_active = false; }

	void CleanUp() override;

	void SetData(const MeshComponent& meshComponent);

	void SetMeshResource(Engine::ResourceManager* resourceManager, const std::string& uuid);
	glm::vec3 GetCenter();

	GLsizei m_index = 0;

	bool m_showVertexNormals = false;
	bool m_showTriangles = false;
	bool m_showFaceNormals = false;
	bool m_showCheckers = false;

	std::string m_meshUUID;
	Mesh* m_mesh = nullptr;
	int m_importMeshIndex = -1;
	bool m_ownsMesh = false;
private:
	Engine::ResourceManager* m_resourceManager = nullptr;
};