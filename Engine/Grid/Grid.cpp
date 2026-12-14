#include "Grid.h"
#include "../Components/MeshComponent.h"
#include "../../Editor/App.h"
#include "../Modules/Render.h"

Grid::Grid()
{
    meshComponent = std::make_unique<MeshComponent>();
    SetData(m_N);
}

Grid::~Grid()
{
    Clean();
}

void Grid::SetData(unsigned int size) {
    Clean();
    //vertex
    m_vertex.clear();
    for (int x = 0; x < size; ++x) {
        for (int z = 0; z < size; ++z) {
            m_vertex.emplace_back((x- (float)(size-1)/2) * m_unit);
            m_vertex.emplace_back(0);
            m_vertex.emplace_back((z -(float)(size-1)/2) * m_unit);

            m_vertex.emplace_back(1);
            m_vertex.emplace_back(1);
            m_vertex.emplace_back(1);

            m_vertex.emplace_back(0);
            m_vertex.emplace_back(0);
        }
    }
    
    //indices
    m_indices.clear();
    for (unsigned int i = 0; i < size * size; ++i) {
        unsigned int x = i / size;
        unsigned int z = i % size;

        if (z < size - 1) {
            m_indices.emplace_back(i);
            m_indices.emplace_back(i + 1);
        }
        if (x < size - 1) {
            m_indices.emplace_back(i);
            m_indices.emplace_back(i + size);
        }
    }

    Init();
}

void Grid::Init() {
    App::GetInstance().render->CreateMesh(*meshComponent, m_vertex.data(), m_vertex.size() * sizeof(float), m_indices.data(), m_indices.size());
}

void Grid::Render() {
    if (!meshComponent->m_mesh ||
        meshComponent->m_mesh->m_VAO == 0) {
        return;
    }
    glBindVertexArray(meshComponent->m_mesh->m_VAO);
    glDrawElements(GL_LINES, meshComponent->m_index, GL_UNSIGNED_INT, 0);

    glBindVertexArray(0);
}

void Grid::Clean() {
    if (meshComponent && meshComponent->m_mesh) {
        meshComponent->m_mesh->Clear();
        delete meshComponent->m_mesh;
        meshComponent->m_mesh = nullptr;
    }

    if (meshComponent) {
        meshComponent->m_index = 0;
    }
}