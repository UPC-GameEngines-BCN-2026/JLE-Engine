#include "Logger.h"
#include <iostream>
// OpenGL
#include <glad/glad.h>
#include <SDL3/SDL.h>
// GLM
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
// ImGui
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_opengl3.h"

#include "ImGuizmo.h"

void Log::LogMessage(std::string message) {
	m_msgLog.push_back(message);
    while (m_msgLog.size() > 300) {
        m_msgLog.erase(m_msgLog.begin());
    }
}
void Log::LogMessage(const char* message, ...) {
    m_msgLog.push_back(std::string(message));
    while (m_msgLog.size() > 300) {
        m_msgLog.erase(m_msgLog.begin());
    }
}

void Log::Clear() {
	m_msgLog.clear();
}

void Log::DrawConsole() {
    //Console window
    ImGui::Begin("Console", nullptr);
    for (const auto& a : m_msgLog) {
        ImGui::Text(a.c_str());
    }
    ImGui::End();
}