#pragma once
#include "../Engine/GameObject.h"
#include "../Engine/Components/MaterialComponent.h"
#include "../Engine/Components/MeshComponent.h"
#include "../Engine/Components/TransformComponent.h"
#include "../Engine/Components/CameraComponent.h"
#include "uuid.h"

// ImGui
#include "imgui.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/euler_angles.hpp>

#define COLOR_TEXTURE_UNIT GL_TEXTURE0

GameObject::GameObject() {
	m_id = uuid::generate_uuid_v4();
}

GameObject::GameObject(std::string name) {
	this->m_name = name;
	m_id = uuid::generate_uuid_v4();
}

GameObject::GameObject(std::string name, std::string id) {
	this->m_name = name;
	this->m_id = id;
}

GameObject::~GameObject() {}

void GameObject::CreateComponents(const std::vector<ComponentType>& newComponents)
{
	for (const auto& component : newComponents) {
		this->CreateComponent(component);
	}
}

Component& GameObject::CreateComponent(const ComponentType& type) {
	std::unique_ptr<Component> component;

	switch(type) {
		case ComponentType::MESH:
		{
			component = std::make_unique<MeshComponent>(this);
			break;
		}
		case ComponentType::MATERIAL:
		{
			component = std::make_unique<MaterialComponent>(this);
			break;
		}
		case ComponentType::TRANSFORM:
		{
			component = std::make_unique<TransformComponent>(this);
			break;
		}
		case ComponentType::CAMERA:
		{
			component = std::make_unique<CameraComponent>(this);
			break;
		}
	}

	Component* ret = component.get();
	m_components.emplace_back(std::move(component));
	return *ret;
}

glm::mat4 GameObject::GetWorldMatrix() {
	glm::mat4 local(1.0f);
	auto* transformComponent = static_cast<TransformComponent*>(GetComponent(ComponentType::TRANSFORM));
	if (transformComponent) {
		local = transformComponent->m_modelMat;
		return m_parent ? m_parent->GetWorldMatrix() * local : local;
	}
}

Component* GameObject::GetComponent(const ComponentType& type) {
	for (auto& component : m_components) {
		if (component->m_type == type) {
			return component.get();
		}
	}

	return nullptr;
}

void GameObject::Update() {
	if (m_components.size() != 0) {
		for (auto& component : m_components) {
			if (component) component->Update();
		}
	}
	if (m_children.size() != 0) {
		for (auto& child : m_children) {
			if (child) child->Update();
		}
	}
}

glm::vec3 GameObject::GetPosition(){

	auto* transform = static_cast<TransformComponent*>(GetComponent(ComponentType::TRANSFORM));

	if (transform) {
		return transform->m_position;
	}

	return glm::vec3(0.0f);
}

void GameObject::GetAllGameObjects(std::vector<GameObject*>& vec) {
	if (m_children.size() != 0) {
		vec.push_back(this);
		for (auto& child : m_children) {
			child->GetAllGameObjects(vec);
		}
	}
	else {
		vec.emplace_back(this);
		return;
	}
}

void GameObject::AddChild(std::unique_ptr<GameObject> gameObject)
{
	if (!gameObject) return;
	gameObject->m_parent = this;
	m_children.emplace_back(std::move(gameObject));
}

std::unique_ptr<GameObject> GameObject::RemoveChild(GameObject* child)
{
	auto it = std::find_if(m_children.begin(), m_children.end(), [child](const std::unique_ptr<GameObject>& gameObject) { return gameObject.get() == child; });
	if (it == m_children.end()) return nullptr;

	std::unique_ptr<GameObject> removed = std::move(*it);
	m_children.erase(it);
	removed->m_parent = nullptr;
	return removed;
}

bool GameObject::IsDescendantOf(GameObject* ancestor)
{
	for (GameObject* parent = this->m_parent; parent != nullptr; parent = parent->m_parent)
	{
		if (parent == ancestor) return true;
	}
	return false;
}

void GameObject::ApplyTransformation(const glm::mat4& local)
{
	auto* transform = static_cast<TransformComponent*>(GetComponent(ComponentType::TRANSFORM));
	if (!transform) return;

	glm::vec3 scale(glm::length(glm::vec3(local[0])), glm::length(glm::vec3(local[1])), glm::length(glm::vec3(local[2])));

	glm::mat4 rot(1.0f);
	if (scale.x != 0.0f) rot[0] = glm::vec4(glm::vec3(local[0]) / scale.x, 0.0f);
	if (scale.y != 0.0f) rot[1] = glm::vec4(glm::vec3(local[1]) / scale.y, 0.0f);
	if (scale.z != 0.0f) rot[2] = glm::vec4(glm::vec3(local[2]) / scale.z, 0.0f);

	float x, y, z;
	glm::extractEulerAngleZYX(rot, z, y, x);

	transform->m_position = glm::vec3(local[3]);
	transform->m_rotation = glm::degrees(glm::vec3(x, y, z));
	transform->m_scale = scale;
	transform->Update();
}

void GameObject::SetPosition(const glm::vec3& pos)
{
	glm::mat4 model = glm::mat4(1.0f);

	model = glm::translate(model, pos);

	ApplyTransformation(model);
}

void GameObject::Render() {

	/*auto* meshComponent = static_cast<MeshComponent*>(GetComponent(ComponentType::MESH));
	if (!meshComponent) return;
	auto* materialComponent = static_cast<MaterialComponent*>(GetComponent(ComponentType::MATERIAL));
	if (!materialComponent) return;

	glBindVertexArray(meshComponent->mesh.m_VAO);

	if (materialComponent && materialComponent->m_Texture) {
		materialComponent->m_Texture->Bind(COLOR_TEXTURE_UNIT);
	}

	glDrawElements(GL_TRIANGLES,
		meshComponent->mesh.m_Indices.size(),
		GL_UNSIGNED_INT,
		nullptr
	);
	glBindVertexArray(0);*/
}

void GameObject::RenderWireframe() { //TOO: Make it work when also rendering the mesh
	auto* meshComponent = static_cast<MeshComponent*>(GetComponent(ComponentType::MESH));
	if (!meshComponent) return;
	auto* materialComponent = static_cast<MaterialComponent*>(GetComponent(ComponentType::MATERIAL));
	if (!materialComponent) return;

	glBindVertexArray(meshComponent->m_mesh->m_VAO);

	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

	/*for (unsigned int i = 0; i < meshComponent->mesh.m_Meshes.size(); i++) {
		unsigned int materialIndex = meshComponent->mesh.m_Meshes[i].materialIndex;

		if (materialIndex < materialComponent->m_Textures.size() && materialComponent->m_Textures[materialIndex]) {
			materialComponent->m_Textures[materialIndex]->Bind(COLOR_TEXTURE_UNIT);
		}


		glDrawElementsBaseVertex(GL_TRIANGLES,
			meshComponent->mesh.m_Meshes[i].numIndices,
			GL_UNSIGNED_INT,
			(void*)(sizeof(unsigned int) * meshComponent->mesh.m_Meshes[i].baseIndex),
			meshComponent->mesh.m_Meshes[i].baseVertex
		);
	}*/

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

	glDepthFunc(GL_LESS);
	glBindVertexArray(0);
}

void GameObject::RenderNormalsPerTriangle()
{
	auto* meshComponent = static_cast<MeshComponent*>(GetComponent(ComponentType::MESH));
	if (!meshComponent) return;

	Mesh& mesh = *meshComponent->m_mesh;
	if (mesh.m_FaceNormalsVAO == 0 || mesh.m_triangleNormals.size() == 0) return;

	glBindVertexArray(mesh.m_FaceNormalsVAO);
	glDrawArrays(GL_LINES, 0, mesh.m_triangleNormals.size() * 2);
	glBindVertexArray(0);
}

void GameObject::RenderVertexNormals()
{
	auto* meshComponent = static_cast<MeshComponent*>(GetComponent(ComponentType::MESH));
	if (!meshComponent) return;

	Mesh& mesh = *meshComponent->m_mesh;
	if (mesh.m_vertexNormals.size() == 0) return;

	glBindVertexArray(mesh.m_VertexNormalsVAO);
	glDrawArrays(GL_LINES, 0, mesh.m_vertexNormals.size() * 2);
	glBindVertexArray(0);
}