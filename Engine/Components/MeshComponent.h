#include "../Component.h"
#include <glad/glad.h>
#include "../Resources/Mesh.h"

class MeshComponent : public Component { //TODO: Add the assimp for loading meshes
public:
	MeshComponent() { m_type = ComponentType::MESH; }
	MeshComponent(GameObject* owner);

	~MeshComponent() { }

	void Enable() { m_active = true; }
	void Update();
	void Disable() { m_active = false; }

	void CleanUp() override { m_mesh.Clear(); }

	void SetData(const MeshComponent& meshComponent);
	glm::vec3 GetCenter();

	GLsizei m_index = 0;

	bool m_showVertexNormals = false;
	bool m_showTriangles = false;
	bool m_showFaceNormals = false;
	bool m_showCheckers = false;

	//Loading Meshes and textures
	Mesh m_mesh;
};