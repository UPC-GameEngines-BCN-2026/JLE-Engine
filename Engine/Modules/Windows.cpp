#include "Windows.h"
#include "../../Editor/App.h"
#include "../../Editor/Log.h"
#include "Render.h"
#include "../FileReader.h"

#include <iostream>
#include <memory>

// OpenGL
#include <glad/glad.h>
#include <SDL3/SDL.h>

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

//Additional C++ Headers
#include <vector>

Engine::Windows::Windows() : Module(){
	m_name = "windows";
}

Engine::Windows::~Windows() {

}

bool Engine::Windows::Awake() {
    // Init SDL
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        LOG("Failed to init SDL");
        std::cout << "windows: failed init video" << std::endl;
        return false;
    }
    LOG("SDL initialized");

    // Setup Min/Major version for using OpenGL 4.6
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
    LOG("OpenGL set up version 4.6");
    // Set Core Profile Mode
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    // Create OpenGL window using SDL
    m_window = SDL_CreateWindow("JLE-Engine",
        m_SCREEN_WIDTH, m_SCREEN_HEIGHT,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
    );
    if (m_window == nullptr)
    {
        std::cout << "failed to create window" << std::endl;
        SDL_Quit();
        return false;
    }

    SDL_SetWindowFullscreen(m_window, FileReader::GetWindowSettings().fullScreen);

    return true;
}

bool Engine::Windows::CleanUp() {
    SDL_DestroyWindow(m_window);
    return true;
}
