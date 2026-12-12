#include "Scene.h"
#include "../Modules/Scene.h"
#include "../GameObject.h"
#include <iostream>
#include "../../Engine/Components/MeshComponent.h"
#include "../../Engine/Components/TransformComponent.h"
#include "../../Engine/Components/MaterialComponent.h"
#include "../../Engine/Components/CameraComponent.h"
#include "../../Editor/App.h"
#include "../../Editor/Modules/ModelLoader.h"
#include "../../Editor/Modules/TextureLoader.h"
#include "../../Editor/Log.h"
//temp include
#include "../../Editor/Modules/Importer.h"

#include "Render.h"

#include "../Primitives/Cube.h"

#include "../Octree.h"

Scene::Scene() {
	name = "Scene";
}

Scene::~Scene() {}

std::vector<GameObject*> Scene::GetGameObjects()
{
	if (!rootGameObject) {

		return std::vector<GameObject*>();
	}
	std::vector<GameObject*> ret;
	rootGameObject->GetAllGameObjects(ret);
	return ret;
}

void Scene::AddGameObject(std::unique_ptr<GameObject>& gameObject)
{
	auto* meshComponent = static_cast<MeshComponent*>(gameObject->GetComponent(ComponentType::MESH)); //set up AABB
	if (meshComponent) {
		gameObject->SetAABB(meshComponent->mesh.m_BoundingBox.min, meshComponent->mesh.m_BoundingBox.max);
	}
	if (!rootGameObject) {
		rootGameObject = std::move(gameObject);
		rootGameObject->SetAABB({ -20,-20,-20 }, { 20,20,20 });
		return;
	}

	GameObject* raw = gameObject.get();
	rootGameObject->AddChild(std::move(gameObject));
	/*RegisterInOctree(raw);*/
}

std::unique_ptr<GameObject> Scene::CreatePrimitive(Primitive& primitive, glm::vec3 position, std::string name) {
	auto newGameObject = std::make_unique<GameObject>();
	newGameObject->name = name;
	newGameObject->CreateComponents({ ComponentType::TRANSFORM, ComponentType::MESH, ComponentType::MATERIAL });

	auto* transformComponent = static_cast<TransformComponent*>(newGameObject->GetComponent(ComponentType::TRANSFORM));
	auto* meshComponent = static_cast<MeshComponent*>(newGameObject->GetComponent(ComponentType::MESH));
	auto* materialComponent = static_cast<MaterialComponent*>(newGameObject->GetComponent(ComponentType::MATERIAL));

	transformComponent->position = position;

	meshComponent->mesh = App::GetInstance().modelLoader->LoadPrimitive(primitive.vertex, primitive.index);

	//add indices
	meshComponent->mesh.m_Indices.clear();
	for (const auto& index : primitive.index) {
		meshComponent->mesh.m_Indices.emplace_back((unsigned int)index);
	}

	App::GetInstance().modelLoader->LoadFaceNormals(meshComponent->mesh);

	meshComponent->mesh.PopulateFaceNormalsBuffers();

	//texture
	materialComponent->m_Texture = new Texture(App::GetInstance().textureLoader->GetCheckersPath());
	App::GetInstance().textureLoader->LoadFromFile(materialComponent->m_Texture, App::GetInstance().textureLoader->GetCheckersPath(), materialComponent->hasTexture);

	return newGameObject;
}

std::unique_ptr<GameObject> Scene::CreateCamera(glm::vec3 position, std::string name) {
	auto newGameObject = std::make_unique<GameObject>();
	newGameObject->name = name;
	newGameObject->CreateComponents({ ComponentType::TRANSFORM, ComponentType::CAMERA});

	auto* transformComponent = static_cast<TransformComponent*>(newGameObject->GetComponent(ComponentType::TRANSFORM));
	auto* cameraComponent = static_cast<CameraComponent*>(newGameObject->GetComponent(ComponentType::CAMERA));

	transformComponent->position = position;

	return newGameObject;
}

CameraComponent* Scene::GetCurrentCamera() const
{
	return currentCamera;
}

bool Scene::Awake() {
	octree = new Engine::Octree(AABB({20, 20, 20}, { 0, 0, 0 }), 8, 3);
	return true;
}

bool Scene::Start() {
	auto root = std::make_unique<GameObject>();
	root->CreateComponents({ ComponentType::TRANSFORM });
	root->SetPosition({ 0,0,0 });

	AddGameObject(root);

	auto bakerHouse = App::GetInstance().modelLoader->LoadMesh("Data/BakerHouse.fbx");
	if (bakerHouse) {
		bakerHouse->name = "Baker House";

		auto* materialComponent = static_cast<MaterialComponent*>(bakerHouse->GetComponent(ComponentType::MATERIAL));

		bakerHouse->SetPosition({ -10, 10, -10 });
		if (materialComponent) {
			if (!materialComponent->hasTexture) {
				App::GetInstance().textureLoader->LoadFromFile(materialComponent->m_Texture, App::GetInstance().textureLoader->GetCheckersPath(), materialComponent->hasTexture);
			}
		}

		AddGameObject(std::move(bakerHouse));
	}

	auto lash = App::GetInstance().modelLoader->LoadMesh("Data/lash.fbx");
	if (lash) {
		lash->name = "LAsh";

		auto* materialComponent = static_cast<MaterialComponent*>(lash->GetComponent(ComponentType::MATERIAL));

		lash->SetPosition({ -9, -10, -10 });
		if (materialComponent) {
			if (!materialComponent->hasTexture) {
				App::GetInstance().textureLoader->LoadFromFile(materialComponent->m_Texture, App::GetInstance().textureLoader->GetCheckersPath(), materialComponent->hasTexture);
			}
		}

		AddGameObject(std::move(lash));
	}

	auto srChina = App::GetInstance().modelLoader->LoadMesh("Data/Sr.China.fbx");
	if (srChina) {
		srChina->name = "Sr. China";

		auto* materialComponent = static_cast<MaterialComponent*>(srChina->GetComponent(ComponentType::MATERIAL));

		srChina->SetPosition({ 10, 10, 10 });
		if (materialComponent) {
			if (!materialComponent->hasTexture) {
				App::GetInstance().textureLoader->LoadFromFile(materialComponent->m_Texture, App::GetInstance().textureLoader->GetCheckersPath(), materialComponent->hasTexture);
			}
		}

		AddGameObject(std::move(srChina));
	}

	auto cameraMain = CreateCamera({ 0,0,0 }, "Main Camera");
	App::GetInstance().camera->SetActiveCamera(static_cast<CameraComponent*>(cameraMain->GetComponent(ComponentType::CAMERA)));
	AddGameObject(std::move(cameraMain));

	RegisterInOctree(rootGameObject.get());

	return true;
}

bool Scene::Update() {
	if (rootGameObject) rootGameObject->Update();
	octree->RenderDebug();
	return true;
}

void TransformAABB(const AABB& local, const glm::mat4& model, glm::vec3& outMin, glm::vec3& outMax)
{
	outMin = glm::vec3(1e10);
	outMax = glm::vec3(-1e10);

	for (const glm::vec3& vertex : local.GetVertex()) {
		glm::vec3 world = glm::vec3(model * glm::vec4(vertex, 1.f));
		outMin = glm::min(outMin, world);
		outMax = glm::max(outMax, world);
	}
}

void Scene::RegisterInOctree(GameObject* gameObject)
{
	auto* meshComponent = static_cast<MeshComponent*>(gameObject->GetComponent(ComponentType::MESH));
	auto* transformComponent = static_cast<TransformComponent*>(gameObject->GetComponent(ComponentType::TRANSFORM));
	if (meshComponent && transformComponent) {
		AABB local;
		local.Set(meshComponent->mesh.m_BoundingBox.min, meshComponent->mesh.m_BoundingBox.max);

		glm::vec3 min, max;
		TransformAABB(local, transformComponent->modelMat, min, max);

		gameObject->SetAABB(min, max);
		octree->Insert(gameObject);
	}
	for (auto& child : gameObject->GetChildren()) {
		RegisterInOctree(child.get());
	}

	/*glm::vec3 min, max;
	gameObject->GetAABB().GetMinMax(min, max);
	LOG("GameObject registered.AABB(min, max) : {" + std::to_string(min.x) + ", " + std::to_string(min.y) + ", " + std::to_string(min.z) + "}, {" + std::to_string(max.x) + ", " + std::to_string(max.y) + ", " + std::to_string(max.z) + "}");*/
}

void Scene::ResetOctree()
{
	octree->Clear();
	octree->Reset();
	RegisterInOctree(rootGameObject.get());
}
