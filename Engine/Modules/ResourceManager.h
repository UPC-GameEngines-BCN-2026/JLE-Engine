#pragma once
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
        Resource* RequestResource(std::string uuid);
        void ReleaseResource(std::string uuid);
    private:
        void MirrorAssetsFolder();
        Resource* CreateNewResource(const char* assetsFile, ResourceType type);
        Resource* LoadResourceFromDB(std::string uuid);
        Resource* CreateResource(const char* libraryFile, std::string uuid, ResourceType resourceType);
    public:

    private:
        float m_timeWait = 0.0f;
        const float m_timeWaitReset = 1000.0f;

        //<uuid, resource pointer>
        std::unordered_map<std::string, Resource*> m_loadedResources;
        std::unordered_map<std::string, ResourceMetadata> m_resourceDB;
	};
}