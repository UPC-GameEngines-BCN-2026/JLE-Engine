#pragma once
#include "../Module.h"

namespace Engine {
	class ResourceManager : public Module {
    public:
        ResourceManager();

        ~ResourceManager();

        // Called before render is available
        bool Awake();

        // Called each loop iteration after the main update 
        bool PostUpdate();

        // Called before quitting
        bool CleanUp();
    private:
        void MirrorAssetsFolder();

    public:

    private:
        float m_timeWait = 0.0f;
        const float m_timeWaitReset = 1000.0f;
	};
}