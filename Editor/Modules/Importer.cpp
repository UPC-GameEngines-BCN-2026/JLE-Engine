#include "Importer.h"
#include "../Log.h"
#include <iostream>
#include <fstream>
#include <chrono>
#include <il.h>
#include <cstdint>
#include <vector>
#include <nlohmann/json.hpp>
#include <filesystem>
#include "../../Engine/Resources/Mesh.h"
#include "../../Engine/GameObject.h"
#include "../../Engine/Components/MaterialComponent.h"
#include "../../Engine/Components/MeshComponent.h"
#include "../../Engine/Components/TransformComponent.h"
#include "../../Engine/Components/CameraComponent.h"
#include "../../Engine/Resource.h"
#include "../../Engine/uuid.h"

#define TAB '\t'

using json = nlohmann::json;
//using fs = std::filesystem;

Editor::Importer::Importer() {

}
Editor::Importer::~Importer() {

}

bool Editor::Importer::ImportMeshToCustomFile(const Mesh& mesh, const std::string& path) {
	std::ofstream meshFile(path, std::ios::binary);

    unsigned int vertexCount = mesh.m_Positions.size();
    unsigned int texCount = mesh.m_TextCoords.size();
    unsigned int indexCount = mesh.m_Indices.size();
    unsigned int triangleNormalsCount = mesh.m_triangleNormals.size();
    unsigned int vertexNormalsCount = mesh.m_vertexNormals.size();
    unsigned int vertexLayout = (unsigned int)(mesh.m_vertexLayout.type);
    //header
    meshFile.write((const char*)(&vertexCount), sizeof(vertexCount));
    meshFile.write((const char*)(&texCount), sizeof(texCount));
    meshFile.write((const char*)(&indexCount), sizeof(indexCount));
    meshFile.write((const char*)(&triangleNormalsCount), sizeof(triangleNormalsCount));
    meshFile.write((const char*)(&vertexNormalsCount), sizeof(vertexNormalsCount));
    meshFile.write((const char*)(&vertexLayout), sizeof(vertexLayout));

    meshFile.write((const char*)(&mesh.m_BoundingBox.min.x), sizeof(mesh.m_BoundingBox.min.x));
    meshFile.write((const char*)(&mesh.m_BoundingBox.min.y), sizeof(mesh.m_BoundingBox.min.y));
    meshFile.write((const char*)(&mesh.m_BoundingBox.min.z), sizeof(mesh.m_BoundingBox.min.z));
    meshFile.write((const char*)(&mesh.m_BoundingBox.max.x), sizeof(mesh.m_BoundingBox.max.x));
    meshFile.write((const char*)(&mesh.m_BoundingBox.max.y), sizeof(mesh.m_BoundingBox.max.y));
    meshFile.write((const char*)(&mesh.m_BoundingBox.max.z), sizeof(mesh.m_BoundingBox.max.z));
    for (int a = 0; a < mesh.m_Positions.size(); a++) {
        meshFile.write((const char*)(&mesh.m_Positions[a].x), sizeof(mesh.m_Positions[a].x));
        meshFile.write((const char*)(&mesh.m_Positions[a].y), sizeof(mesh.m_Positions[a].y));
        meshFile.write((const char*)(&mesh.m_Positions[a].z), sizeof(mesh.m_Positions[a].z));
    }
    for (int a = 0; a < mesh.m_TextCoords.size(); a++) {
        meshFile.write((const char*)(&mesh.m_TextCoords[a].x), sizeof(mesh.m_TextCoords[a].x));
        meshFile.write((const char*)(&mesh.m_TextCoords[a].y), sizeof(mesh.m_TextCoords[a].y));
    }
    for (int a = 0; a < mesh.m_Indices.size(); a++) {
        meshFile.write((const char*)(&mesh.m_Indices[a]), sizeof(mesh.m_Indices[a]));
    }
    for (int a = 0; a < mesh.m_triangleNormals.size(); a++) {
        meshFile.write((const char*)(&mesh.m_triangleNormals[a].normal.x), sizeof(mesh.m_triangleNormals[a].normal.x));
        meshFile.write((const char*)(&mesh.m_triangleNormals[a].normal.y), sizeof(mesh.m_triangleNormals[a].normal.y));
        meshFile.write((const char*)(&mesh.m_triangleNormals[a].normal.z), sizeof(mesh.m_triangleNormals[a].normal.z));
        meshFile.write((const char*)(&mesh.m_triangleNormals[a].position.x), sizeof(mesh.m_triangleNormals[a].position.x));
        meshFile.write((const char*)(&mesh.m_triangleNormals[a].position.y), sizeof(mesh.m_triangleNormals[a].position.y));
        meshFile.write((const char*)(&mesh.m_triangleNormals[a].position.z), sizeof(mesh.m_triangleNormals[a].position.z));
        meshFile.write((const char*)(&mesh.m_triangleNormals[a].length), sizeof(mesh.m_triangleNormals[a].length));
    }
    for (int a = 0; a < mesh.m_vertexNormals.size(); a++) {
        meshFile.write((const char*)(&mesh.m_vertexNormals[a].x), sizeof(mesh.m_vertexNormals[a].x));
        meshFile.write((const char*)(&mesh.m_vertexNormals[a].y), sizeof(mesh.m_vertexNormals[a].y));
        meshFile.write((const char*)(&mesh.m_vertexNormals[a].z), sizeof(mesh.m_vertexNormals[a].z));
    }
	meshFile.close();
	LOG("Imported to custom mesh file: " + path);
    return true;
}
bool Editor::Importer::ImportTextureToCustomFile(const std::string& fileName, const std::string& path) {
    //Load the image here, Texture class DOESNT store the pixel data
    ILuint imageID;
    ilGenImages(1, &imageID);
    ilBindImage(imageID);
    if (!ilLoadImage(fileName.c_str())) {
        LOG("Failed to load Texture:" + fileName);
        ilDeleteImages(1, &imageID);
        return false;
    }
    ilConvertImage(IL_RGBA, IL_UNSIGNED_BYTE);
    size_t byteSize = ilGetInteger(IL_IMAGE_SIZE_OF_DATA);
    const unsigned int width = ilGetInteger(IL_IMAGE_WIDTH);
    const unsigned int height = ilGetInteger(IL_IMAGE_HEIGHT);
    const ILubyte* pixels = ilGetData();
    const unsigned int channels = 4;
    const unsigned long long dataSize = width * height * channels; //all pixels

    //import to custom file
    std::ofstream textureFile(path, std::ios::binary);

    textureFile.write((const char*)(&byteSize), sizeof(byteSize));
    textureFile.write((const char*)(&width), sizeof(width));
    textureFile.write((const char*)(&height), sizeof(height));

    textureFile.write((const char*)(pixels), dataSize);

    textureFile.close();
    ilDeleteImages(1, &imageID);
    LOG("Imported to custom texture file: " + path);
    return true;
}
bool Editor::Importer::ImportModelToJsonFile(GameObject& gameObject, std::string name, const std::string& assetPath) {
    LOG("Importing model: " + assetPath);
    std::filesystem::path modelDirectory = "Library/" + name;
    std::string path = (modelDirectory / (name + ".jleModel")).string();
    std::string modelUUID = GetOrCreateMetaFile(path, ResourceType::MODEL, name, assetPath);
    if (modelUUID.empty()) {
        LOG("Failed to create meta file for model:" + name);
        return false;
    }
    std::filesystem::path metaPath = assetPath + ".meta";
    json meta;
    {
        std::ifstream metaFile(metaPath);

        if (!metaFile.is_open()) {
            return false;
        }

        metaFile >> meta;
    }
    std::filesystem::path assetDirectory = modelDirectory / "Assets";
    std::filesystem::path objectDirectory = modelDirectory / "Children";

    std::filesystem::create_directories(assetDirectory / "Meshes");
    std::filesystem::create_directories(assetDirectory / "Textures");
    std::filesystem::create_directories(objectDirectory);

    json file = SerializeGameObject(gameObject, modelDirectory / (name + ".jleModel"), assetDirectory, objectDirectory, &meta);

    std::ofstream modelFile(path);

    if (!modelFile.is_open()) {
        LOG("Failed to create model file: " + path);
        return true;
    }

    modelFile << file.dump(4);
    modelFile.close();

    meta["lastModified"] = GetCurrentTimestamp();

    if (!SaveMetaFile(metaPath, meta)) {
        return false;
    }

    LOG("Imported to custom model file: " + name);
    return true;
}

json Editor::Importer::SerializeGameObject(GameObject& gameObject, const std::filesystem::path& jsonPath, const std::filesystem::path& assetDirectory, const std::filesystem::path& objectDirectory, json* meta) {
    json data;

    data["version"] = 1;
    data["name"] = gameObject.m_name;
    data["id"] = gameObject.GetID();

    auto* transform = static_cast<TransformComponent*>(gameObject.GetComponent(ComponentType::TRANSFORM));

    if (transform) {
        data["transform"] = {
            { "position",{
                transform->m_position.x,
                transform->m_position.y,
                transform->m_position.z
            } },
            { "rotation",{
                transform->m_rotation.x,
                transform->m_rotation.y,
                transform->m_rotation.z
            } },
            { "scale",{
                transform->m_scale.x,
                transform->m_scale.y,
                transform->m_scale.z
            } }
        };
    }

    auto* meshComponent = static_cast<MeshComponent*>(gameObject.GetComponent(ComponentType::MESH));

    if (meshComponent && meshComponent->m_mesh) {
        if (!meshComponent->m_meshUUID.empty()) {
            data["mesh"] = meshComponent->m_meshUUID;
        }
        else if (meta && meshComponent->m_importMeshIndex >= 0) {
            std::string resourceKey = "mesh_" + meshComponent->m_importMeshIndex;

            std::string meshUUID = GetOrCreateSubResource(*meta, resourceKey, ResourceType::MESH);

            std::filesystem::path meshPath = std::filesystem::path((*meta)["libraryPath"].get<std::string>()).parent_path() / "Assets" / "Meshes" / (meshUUID + ".jleMesh");

            ImportMeshToCustomFile(*meshComponent->m_mesh, meshPath.string());

            (*meta)["subResources"][resourceKey]["libraryPath"] = meshPath.generic_string();

            data["mesh"] = meshUUID;
        }
        else {
            LOG_ERROR("Cannot serialize mesh without a resource identity");
        }
    }

    auto* materialComponent = static_cast<MaterialComponent*>(gameObject.GetComponent(ComponentType::MATERIAL));

    if (materialComponent && materialComponent->m_hasTexture && materialComponent->m_Texture) {
        if (!materialComponent->m_textureUUID.empty()) {
            data["texture"] = materialComponent->m_textureUUID;
        }
        else if (meta) {
            std::string sourcePath = materialComponent->m_Texture->m_fileName;

            std::string resourceKey = "texture_" + std::filesystem::path(sourcePath).lexically_normal().generic_string();

            std::string textureUUID = GetOrCreateSubResource(*meta, resourceKey, ResourceType::TEXTURE);

            std::filesystem::path texturePath = std::filesystem::path((*meta)["libraryPath"].get<std::string>()).parent_path() / "Assets" / "Textures" / (textureUUID + ".jleTexture");

            ImportTextureToCustomFile(sourcePath, texturePath.string());

            (*meta)["subResources"][resourceKey]["libraryPath"] = texturePath.generic_string();

            data["texture"] = textureUUID;
        }
        else {
            LOG_ERROR("Cannot serialize texture without a resource identity");
        }
    }
    //Camera component

    data["active"] = gameObject.m_active;
    data["children"] = json::array();

    for (const auto& child : gameObject.GetChildren()) {
        if (child) {
            std::filesystem::path childDirectory = objectDirectory / child->GetID();

            std::filesystem::path childAssetDirectory = childDirectory / "Assets";
            std::filesystem::path childObjectDirectory = childDirectory / "Children";

            std::filesystem::create_directories(childAssetDirectory / "Meshes");
            std::filesystem::create_directories(childAssetDirectory / "Textures");
            std::filesystem::create_directories(childObjectDirectory);

            std::filesystem::path childPath = childDirectory / (child->GetID() + ".jleModel");

            json childData = SerializeGameObject(*child, childPath, childAssetDirectory, childObjectDirectory, meta);

            std::ofstream childFile(childPath);

            if (!childFile.is_open()) {
                LOG("Failed to create model file: " + childPath.string());
                continue;
            }

            childFile << childData.dump(4);
            childFile.close();
            data["children"].push_back(std::filesystem::relative(childPath, jsonPath.parent_path()).generic_string());
        }
    }

    return data;
}

void Editor::Importer::ImportSceneToJsonFile(Engine::Scene& scene, std::string name) {
    //create model file from root gameobject
    std::filesystem::path sceneDirectory = "Library/" + name;

    std::filesystem::path rootDirectory = sceneDirectory / "Objects" / "root";

    std::filesystem::path rootJsonPath = rootDirectory / "root.jleModel";
    std::filesystem::path assetDirectory = rootDirectory / "Assets";
    std::filesystem::path childrenDirectory = rootDirectory / "Children";

    std::filesystem::create_directories(assetDirectory / "Meshes");
    std::filesystem::create_directories(assetDirectory / "Textures");
    std::filesystem::create_directories(childrenDirectory);

    GameObject* root = scene.GetRootGameObject();

    if (!root) {
        LOG("Cannot import scene: scene has no root GameObject.");
        return;
    }

    json rootData = SerializeGameObject(*root, rootJsonPath, assetDirectory, childrenDirectory);

    std::ofstream rootFile(rootJsonPath);

    if (!rootFile.is_open()) {
        LOG("Failed to create root GameObject file: " + rootJsonPath.string());
        return;
    }

    rootFile << rootData.dump(4);
    rootFile.close();

    //create scene file
    json sceneData;

    sceneData["version"] = 1;
    sceneData["name"] = name;

    sceneData["root"] = std::filesystem::relative(rootJsonPath, sceneDirectory).generic_string();

    std::filesystem::path scenePath = sceneDirectory / (name + ".jleScene");

    std::ofstream sceneFile(scenePath);

    if (!sceneFile.is_open()) {
        LOG("Failed to create scene file: " + scenePath.string());
        return;
    }

    sceneFile << sceneData.dump(4);
    sceneFile.close();

    LOG("Imported scene: " + name);
}

std::string Editor::Importer::GetOrCreateMetaFile(const std::filesystem::path& path, ResourceType resourceType, const std::string& resourceUUID, const std::string& assetPath) {
    if (assetPath.empty() || !std::filesystem::exists(assetPath)) {
        LOG_ERROR("Asset does not exist: " + assetPath);
        return "";
    }

    std::filesystem::path metaPath = assetPath + ".meta";

    json meta = json::object();

    //if the meta file exists, get the uuid instead
    if (std::filesystem::exists(metaPath)) {
        std::ifstream metaFile(metaPath);
        if (metaFile.is_open()) {
            metaFile >> meta;
        }
        else {
            return "";
        }
    }

    if (!meta.contains("uuid")) {
        if (resourceUUID.empty()) {
            meta["uuid"] = uuid::generate_uuid_v4();
        }
        else {
            meta["uuid"] = resourceUUID;
        }
    }
    //check if theres another duplicate
    if (!resourceUUID.empty() && meta["uuid"].get<std::string>() != resourceUUID) {
        LOG_ERROR("Resource UUID mismatch: " + path.string());
        return "";
    }

    //create a the meta file
    meta["version"] = 1;
    meta["type"] = resourceType;
    meta["libraryPath"] = path.generic_string();
    meta["lastModified"] = GetCurrentTimestamp();

    if (!meta.contains("subResources")) {
        meta["subResources"] = json::object();
    }

    if (!SaveMetaFile(metaPath, meta)) {
        return "";
    }

    LOG("Created metadata file: " + metaPath.string());
    return meta["uuid"].get<std::string>();
}

int64_t Editor::Importer::GetCurrentTimestamp() {
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

int64_t Editor::Importer::GetTimestampFromMetaFile(const std::filesystem::path& path) {
    if (path.extension() != ".meta") {
        LOG_ERROR("Tried to access a not .meta file: " + path.string());
        return -1;
    }
    std::ifstream metaFile(path);
    if (!metaFile.is_open()) {
        LOG_ERROR("Could not open meta file: " + path.string());
        return -1;
    }

    json meta;
    metaFile >> meta;
    return meta.value("lastModified", int64_t(-1));
}

std::string Editor::Importer::GetOrCreateSubResource(json& meta, const std::string& resourceKey, ResourceType resourceType) {
    auto& subResource = meta["subResources"][resourceKey];

    if (!subResource.contains("uuid")) {
        subResource["uuid"] = uuid::generate_uuid_v4();
    }

    subResource["type"] = resourceType;

    return subResource["uuid"].get<std::string>();
}

bool  Editor::Importer::SaveMetaFile(const std::filesystem::path& metaPath, const json& meta) {
    std::ofstream metaFile(metaPath);

    if (!metaFile.is_open()) {
        LOG_ERROR("Could not save meta file: " + metaPath.string());
        return false;
    }

    metaFile << meta.dump(4);
    metaFile.close();

    return true;
}