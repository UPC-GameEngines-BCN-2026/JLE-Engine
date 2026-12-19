#pragma once
#include <stdio.h>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include <vector>
#include "../../Engine/Module.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "ImGuizmo.h"
#include <SDL3/SDL.h>

#include <dxgi1_4.h> //<----- needed to see VRAM values
#include <cpuinfo_x86.h> //<----- needed to check the caps of the cpu

#include "../../Engine/settings.h"

#include "../../Engine/Resources/Texture.h"
class GameObject;

namespace Editor {
    class EditorModule : public Engine::Module {
    public:
        EditorModule();

        ~EditorModule();

        // Called before render is available
        bool Awake();

        // Called each loop iteration before the main update
        bool PreUpdate();

        // Called each loop iteration after the main update 
        bool PostUpdate();

        // Called before quitting
        bool CleanUp();

        //Called to add a window from ImGui
        void AddWindow(std::string newWindow);

        //Called when ALL the windows are in need of a resize
        void ResizeWindows(ImVec2 windowSize);

        //For Loading
        void Set3DFileToLoad(std::string name) { m_fileToLoad3D = name; }
        void SetTextureToLoad(std::string name) { m_fileTextureToChange = name; }
        void SetSceneToLoad(std::string name) { m_sceneToLoad = name; }

        //scans over the assests folder for the resource.db file
        void ScansAssets();
    private:
        //Has imgui style in it
        void SetStyle();

        //Called to rescale a window
        void RescaleWindow(std::string window);

        //checks individually each and every feature avalailable from the cpu and returns a string of all of them
        std::string GetCapsFromCpu(const cpu_features::X86Features& features);

        //for showing in the Hierarchy
        void ShowGameObjectHierarchy(GameObject* node);

        void DeleteGameObject(GameObject* gameObject);
        void ReparentGameObject(GameObject* gameObject, GameObject* parent);
        void HandleDragDrop(GameObject* gameObject);

        //Process dropfile
        void ProcessDropFile(const std::string fileFullPath);

        //Open File Explorer to import models
        void FileExplorerFor3D();
        void FileExplorerForScene();

        //OpenFile Explorer to Import/Change Textures
        void FileExplorerTextures();

        //Pending Changes of Texture by the buttons
        void ChangeSavedTexture();

        void ShowAssetFolderTree(const std::filesystem::path& path);
    public:
        // Window Resolution
        const int m_SCREEN_WIDTH = 1920;
        const int m_SCREEN_HEIGHT = 1080;

        //ImGui flags
        ImGuiWindowFlags m_flags;

        ImGuizmo::OPERATION m_currentOperation = ImGuizmo::TRANSLATE;
        
    private:
        std::string m_fileToLoad3D;
        std::filesystem::path m_sceneToLoad;
        bool m_conserveCamera = false;

        //Changing texture by button variables
        Texture* m_textureToChange = nullptr;
        std::string m_fileTextureToChange;

        std::vector<std::string> m_windows;
        ImVec2 m_currentWindowSize;
        ImVec2 m_prevWindowsSize{ 1920, 1080 };

        //maybe return them as pointers
        std::shared_ptr<IDXGIFactory4> m_pFactory;
        std::shared_ptr<IDXGIAdapter3> m_adapter;

        const ImVec2 m_windowSizesValues[4] = {
                    ImVec2(1080, 720),
                    ImVec2(1920, 1080),
                    ImVec2(2560, 1440),
                    ImVec2(3840, 2160)
        };
        const char* m_windowSizes[4] = {
            "1080x720",
            "1920x1080",
            "2560x1440",
            "3840x2160"
        };

        //Windows settings
        WindowSettings m_windowSettings;

        float m_brightness = 1.0f;

        float m_transformIncrements = 0.1f;

        //EditorSettings
        EditorSettings m_editorSettings;

        //Hierarchy
        GameObject* m_pendingReparentChild = nullptr;
        GameObject* m_pendingReparentParent = nullptr;
        GameObject* m_pendingToDelete = nullptr;
        std::unique_ptr<GameObject> m_pendingToAdd = nullptr;
        std::unique_ptr<GameObject> m_pendingToAddChild;
        GameObject* m_pendingToAddChildTo;

        std::filesystem::path m_root = "./Assets/";
        std::filesystem::path m_pendingAssetToDelete;
    };
}