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
#include "ResourceManager.h"
#include "../FileReader.h"

#include "Render.h"

#include "../Primitives/Cube.h"

#include "../Octree.h"

Engine::Scene::Scene() {
	m_name = "Scene";
}

Engine::Scene::~Scene() {}

std::vector<GameObject*> Engine::Scene::GetGameObjects()
{
	if (!m_rootGameObject) {

		return std::vector<GameObject*>();
	}
	std::vector<GameObject*> ret;
	m_rootGameObject->GetAllGameObjects(ret);
	return ret;
}

void Engine::Scene::AddGameObject(std::unique_ptr<GameObject>& gameObject)
{
	auto* meshComponent = static_cast<MeshComponent*>(gameObject->GetComponent(ComponentType::MESH)); //set up AABB
	if (meshComponent) {
		gameObject->SetAABB(meshComponent->m_mesh->m_BoundingBox.min, meshComponent->m_mesh->m_BoundingBox.max);
	}
	if (!m_rootGameObject) {
		m_rootGameObject = std::move(gameObject);
		m_rootGameObject->SetAABB({ -20,-20,-20 }, { 20,20,20 });
		return;
	}

	GameObject* raw = gameObject.get();
	m_rootGameObject->AddChild(std::move(gameObject));
	m_setOctree = true;
	/*RegisterInOctree(raw);*/
}

std::unique_ptr<GameObject> Engine::Scene::ExtractRootGameObject() {
	return std::move(m_rootGameObject);
}

bool Engine::Scene::DeleteGameObject(GameObject* gameObject) {
	//dont delete the root
	if (!gameObject || gameObject == m_rootGameObject.get()) {
		return false;
	}

	GameObject* parent = gameObject->m_parent;

	std::vector<GameObject*> objects;
	objects.push_back(gameObject);
	gameObject->GetAllGameObjects(objects);

	for (GameObject* object : objects) {
		//prevent deleting the camera
		if (object->GetComponent(ComponentType::CAMERA)) {
			return false;
		}
	}

	parent->RemoveChild(gameObject);

	m_selectedGameObject = nullptr;

	m_setOctree = true;

	return true;
}

std::unique_ptr<GameObject> Engine::Scene::CreatePrimitive(Primitive& primitive, glm::vec3 position, std::string name) {
	auto newGameObject = std::make_unique<GameObject>();
	newGameObject->m_name = name;
	newGameObject->CreateComponents({ ComponentType::TRANSFORM, ComponentType::MESH, ComponentType::MATERIAL });

	auto* transformComponent = static_cast<TransformComponent*>(newGameObject->GetComponent(ComponentType::TRANSFORM));
	auto* meshComponent = static_cast<MeshComponent*>(newGameObject->GetComponent(ComponentType::MESH));
	auto* materialComponent = static_cast<MaterialComponent*>(newGameObject->GetComponent(ComponentType::MATERIAL));

	transformComponent->m_position = position;

	meshComponent->m_mesh = &App::GetInstance().modelLoader->LoadPrimitive(primitive.vertex, primitive.index);

	//add indices
	meshComponent->m_mesh->m_Indices.clear();
	for (const auto& index : primitive.index) {
		meshComponent->m_mesh->m_Indices.emplace_back((unsigned int)index);
	}

	App::GetInstance().modelLoader->LoadFaceNormals(*meshComponent->m_mesh);

	meshComponent->m_mesh->PopulateFaceNormalsBuffers();

	//texture
	materialComponent->m_Texture = new Texture(App::GetInstance().textureLoader->GetCheckersPath());
	App::GetInstance().textureLoader->LoadFromFile(materialComponent->m_Texture, App::GetInstance().textureLoader->GetCheckersPath(), materialComponent->m_hasTexture);

	return newGameObject;
}

std::unique_ptr<GameObject> Engine::Scene::CreateCamera(glm::vec3 position, std::string name) {
	auto newGameObject = std::make_unique<GameObject>();
	newGameObject->m_name = name;
	newGameObject->CreateComponents({ ComponentType::TRANSFORM, ComponentType::CAMERA});

	auto* transformComponent = static_cast<TransformComponent*>(newGameObject->GetComponent(ComponentType::TRANSFORM));
	auto* cameraComponent = static_cast<CameraComponent*>(newGameObject->GetComponent(ComponentType::CAMERA));

	transformComponent->m_position = position;

	return newGameObject;
}

bool Engine::Scene::Awake() {
	m_octree = new Engine::Octree(AABB({100, 100, 100}, { 0, 0, 0 }), 8, 3);
	return true;
}

bool Engine::Scene::Start() {
	auto root = std::make_unique<GameObject>();
	root->CreateComponents({ ComponentType::TRANSFORM });
	root->SetPosition({ 0,0,0 });

	AddGameObject(root);

	// load street fbx
	const auto* metadata = App::GetInstance().resourceManager->GetResourceMetadata("Assets/Street environment_V01.FBX");

	if (metadata != nullptr) {
		auto street = FileReader::GetGameObjectFromJsonFile(metadata->libraryPath);

		if (street) {
			street->m_name = "Street";
			street->SetPosition({ 0, 0, 0 });

			AddGameObject(std::move(street));
		}
	}

	auto cameraMain = CreateCamera({ 0,0,0 }, "Main Camera");
	App::GetInstance().camera->SetActiveCamera(static_cast<CameraComponent*>(cameraMain->GetComponent(ComponentType::CAMERA)));
	App::GetInstance().render->SetCullingCamera(static_cast<CameraComponent*>(cameraMain->GetComponent(ComponentType::CAMERA)));
	AddGameObject(std::move(cameraMain));

	return true;
}

bool Engine::Scene::Update() {
	if (m_rootGameObject) m_rootGameObject->Update();

	if (m_setOctree) {
		ResetOctree();
		m_setOctree = false;
	}

	m_octree->RenderDebug();
	return true;
}

bool Engine::Scene::CleanUp() {
	m_selectedGameObject = nullptr;

	delete m_octree;
	m_octree = nullptr;

	m_gameObjects.clear();
	m_rootGameObject.reset();

	return true;
}

bool Engine::Scene::LoadScene(const std::filesystem::path& path, bool preserveCamera) {
	auto loadedScene = FileReader::GetSceneFromJsonFile(path);
	if (!loadedScene) {
		LOG_ERROR("Failed to load scene: " + path.string());
		return false;
	}

	auto newRoot = loadedScene->ExtractRootGameObject();
	if (!newRoot) {
		LOG_ERROR("Loaded scene has no root GameObject");
		return false;
	}

	std::vector<GameObject*> gameObjects;
	gameObjects.push_back(newRoot.get());
	newRoot->GetAllGameObjects(gameObjects);

	CameraComponent* mainCamera = nullptr;
	for (GameObject* gameObject : gameObjects) {
		auto* cameraComponent = static_cast<CameraComponent*>(gameObject->GetComponent(ComponentType::CAMERA));

		if (cameraComponent) {
			mainCamera = cameraComponent;
			break;
		}
	}

	if (!mainCamera) {
		auto camera = CreateCamera({ 0, 0, 0 }, "Main Camera");
		mainCamera = static_cast<CameraComponent*>(camera->GetComponent(ComponentType::CAMERA));
		newRoot->AddChild(std::move(camera));
	}

	if (preserveCamera) {
		auto* previousCamera = App::GetInstance().camera->GetActiveCamera();

		if (previousCamera) {
			auto* previousTransform = previousCamera->GetTransform();
			auto* newTransform = mainCamera->GetTransform();

			if (previousTransform && newTransform) {
				newTransform->m_position = previousTransform->m_position;
			}

			mainCamera->m_yaw = previousCamera->m_yaw;
			mainCamera->m_pitch = previousCamera->m_pitch;

			mainCamera->m_fov = previousCamera->m_fov;
			mainCamera->m_nearPlane = previousCamera->m_nearPlane;
			mainCamera->m_farPlane = previousCamera->m_farPlane;
		}
	}
	m_selectedGameObject = nullptr;
	m_octree->Clear();

	App::GetInstance().camera->SetActiveCamera(mainCamera);
	App::GetInstance().render->SetCullingCamera(mainCamera);

	m_gameObjects.clear();
	m_rootGameObject = std::move(newRoot);
	ResetOctree();

	LOG("Scene loaded: " + path.string());
	return true;
}

void Engine::TransformAABB(const AABB& local, const glm::mat4& model, glm::vec3& outMin, glm::vec3& outMax)
{
	outMin = glm::vec3(1e10);
	outMax = glm::vec3(-1e10);

	for (const glm::vec3& vertex : local.GetVertex()) {
		glm::vec3 world = glm::vec3(model * glm::vec4(vertex, 1.f));
		outMin = glm::min(outMin, world);
		outMax = glm::max(outMax, world);
	}
}

void Engine::Scene::RegisterInOctree(GameObject* gameObject)
{
	auto* meshComponent = static_cast<MeshComponent*>(gameObject->GetComponent(ComponentType::MESH));
	auto* transformComponent = static_cast<TransformComponent*>(gameObject->GetComponent(ComponentType::TRANSFORM));
	if (meshComponent && transformComponent) {
		AABB local;
		local.Set(meshComponent->m_mesh->m_BoundingBox.min, meshComponent->m_mesh->m_BoundingBox.max);

		glm::vec3 min, max;
		Engine::TransformAABB(local, gameObject->GetWorldMatrix(), min, max);

		gameObject->SetAABB(min, max);
		m_octree->Insert(gameObject);
	}
	for (auto& child : gameObject->GetChildren()) {
		RegisterInOctree(child.get());
	}

	/*glm::vec3 min, max;
	gameObject->GetAABB().GetMinMax(min, max);
	LOG("GameObject registered.AABB(min, max) : {" + std::to_string(min.x) + ", " + std::to_string(min.y) + ", " + std::to_string(min.z) + "}, {" + std::to_string(max.x) + ", " + std::to_string(max.y) + ", " + std::to_string(max.z) + "}");*/
}

void Engine::Scene::ResetOctree()
{
	m_octree->Clear();
	m_octree->Reset();
	RegisterInOctree(m_rootGameObject.get());
}
