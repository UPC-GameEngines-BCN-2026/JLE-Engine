#include "Scene.h"
#include "../Modules/Scene.h"
#include "../GameObject.h"
#include <iostream>
#include "../../Engine/Components/MeshComponent.h"
#include "../../Engine/Components/TransformComponent.h"
#include "../../Engine/Components/MaterialComponent.h"
#include "../../Editor/App.h"
#include "../../Editor/Modules/ModelLoader.h"
#include "../../Editor/Modules/TextureLoader.h"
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
		//gameObject->SetAABB();
		rootGameObject = std::move(gameObject);
		rootGameObject->SetAABB({ -20,-20,-20 }, { 20,20,20 });
		return;
	}
	octree->Insert(gameObject.get());
	rootGameObject->AddChild(std::move(gameObject));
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

bool Scene::Awake() {
	//parse scene jsons to load GameObjects
	octree = new Engine::Octree(AABB({25, 25, 25}, { 0, 0, 0 }), 8, 3);
	return true;
}

bool Scene::Start() {
	auto root = std::make_unique<GameObject>();
	root->CreateComponents({ ComponentType::TRANSFORM });

	AddGameObject(root);

	auto bakerHouse = App::GetInstance().modelLoader->LoadMesh("Data/BakerHouse.fbx");
	if (bakerHouse) {
		bakerHouse->name = "Baker House";

		auto* transformComponent = static_cast<TransformComponent*>(bakerHouse->GetComponent(ComponentType::TRANSFORM));
		auto* materialComponent = static_cast<MaterialComponent*>(bakerHouse->GetComponent(ComponentType::MATERIAL));

		transformComponent->position = { 0, 0, 0 };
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

		auto* transformComponent = static_cast<TransformComponent*>(lash->GetComponent(ComponentType::TRANSFORM));
		auto* materialComponent = static_cast<MaterialComponent*>(lash->GetComponent(ComponentType::MATERIAL));

		transformComponent->position = { -10, 0, 0 };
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

		auto* transformComponent = static_cast<TransformComponent*>(srChina->GetComponent(ComponentType::TRANSFORM));
		auto* materialComponent = static_cast<MaterialComponent*>(srChina->GetComponent(ComponentType::MATERIAL));

		transformComponent->position = { 10, 0, 0 };
		if (materialComponent) {
			if (!materialComponent->hasTexture) {
				App::GetInstance().textureLoader->LoadFromFile(materialComponent->m_Texture, App::GetInstance().textureLoader->GetCheckersPath(), materialComponent->hasTexture);
			}
		}

		AddGameObject(std::move(srChina));
	}

	octree->Insert(rootGameObject.get());

	return true;
}

bool Scene::Update() {
	if (rootGameObject) rootGameObject->Update();
	octree->RenderDebug();
	return true;
}