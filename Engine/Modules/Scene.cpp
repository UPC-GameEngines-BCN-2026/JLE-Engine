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
//temp include
#include "../../Editor/Modules/Importer.h"

#include "Render.h"

#include "../Primitives/Cube.h"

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

void Scene::AddGameObject(std::unique_ptr<GameObject> gameObject)
{
	if (!rootGameObject) {
		rootGameObject = std::move(gameObject);
		return;
	}
	rootGameObject->children.emplace_back(std::move(gameObject));
}

std::unique_ptr<GameObject> Scene::CreatePrimitive(Primitive& primitive, glm::vec3 position, std::string name) {
	auto newGameObject = std::make_unique<GameObject>();
	newGameObject->name = name;
	newGameObject->CreateComponents({ ComponentType::TRANSFORM, ComponentType::MESH, ComponentType::MATERIAL });

	auto* transformComponent = static_cast<TransformComponent*>(newGameObject->GetComponent(ComponentType::TRANSFORM));
	auto* meshComponent = static_cast<MeshComponent*>(newGameObject->GetComponent(ComponentType::MESH));
	auto* materialComponent = static_cast<MaterialComponent*>(newGameObject->GetComponent(ComponentType::MATERIAL));

	transformComponent->position = position;

	meshComponent->mesh = App::GetInstance().modelLoader->LoadPrimitive(primitive.vertex, primitive.index); //function tdwadsao make the mesh of primitives. This is because they are not leaded from the FBX so they need to have their VAO binded.
	App::GetInstance().textureLoader->LoadFromFile(materialComponent->m_Texture, App::GetInstance().textureLoader->GetCheckersPath(), materialComponent->hasTexture);// same with textures, as they come in the FBX for the normal GameObjects

	//add indices
	meshComponent->mesh.m_Indices.clear();
	for (const auto& index : primitive.index) {
		meshComponent->mesh.m_Indices.emplace_back((unsigned int)index);
	}

	App::GetInstance().modelLoader->LoadFaceNormals(meshComponent->mesh);

	meshComponent->mesh.PopulateFaceNormalsBuffers();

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

bool Scene::Awake() {
	//parse scene jsons to load GameObjects
	return true;
}

bool Scene::Start() {
	rootGameObject = std::make_unique<GameObject>();
	rootGameObject->CreateComponents({ ComponentType::TRANSFORM });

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

		bakerHouse->SetParent(App::GetInstance().scene->rootGameObject.get());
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
		lash->SetParent(App::GetInstance().scene->rootGameObject.get());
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

		srChina->SetParent(App::GetInstance().scene->rootGameObject.get());
		AddGameObject(std::move(srChina));
	}

	auto cameraMain = CreateCamera({ 0,0,0 }, "Main Camera");
	AddGameObject(std::move(cameraMain));

	return true;
}

bool Scene::Update() {
	if (rootGameObject) rootGameObject->Update();
	return true;
}