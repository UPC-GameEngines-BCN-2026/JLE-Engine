#pragma once
#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include <map>
#include <unordered_map>
#include "../Module.h"
#include "../Resource.h"

namespace Engine {
    struct ResourceMetadata
    {
        std::string uuid;
        std::string libraryPath;
        ResourceType resourceType;
        std::string assetPath;
    };

	class ResourceManager : public Module {
    public:
        ResourceManager();

        ~ResourceManager();

        bool Awake();
        //bool Update();
        bool PostUpdate();
        bool CleanUp();

        void LoadResourcesDBFile(const char* resourceDBFile);
        bool SaveResourcesDBFile(const char* resourceDBFile);
        Resource* RequestResource(std::string uuid);
        void ReleaseResource(std::string uuid);
        void RegisterResource(const ResourceMetadata& metadata);
        const ResourceMetadata* GetResourceMetadata(const std::string& assetPath) const;
        bool RemoveDeletedResources();
        void ScanMetaFiles();
        void RegisterResourceFromMetaFile(const std::filesystem::path& metaPath);
        const std::unordered_map<std::string, Resource*>& GetLoadedResources() const { return m_loadedResources;   }
    private:
        Resource* LoadResourceFromDB(std::string uuid);
        Resource* CreateResource(const char* libraryFile, std::string uuid, ResourceType resourceType);
    public:

    private:
        float m_timeWait = 0.0f;
        const float m_timeWaitReset = 1.0f;

        //<uuid, resource pointer>
        std::unordered_map<std::string, Resource*> m_loadedResources;
        std::unordered_map<std::string, ResourceMetadata> m_resourceDB;
	};
}