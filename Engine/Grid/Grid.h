#pragma once

#include <iostream>
#include <vector>

class MeshComponent;

class Grid {
public:
    Grid();
    ~Grid();

    void SetData(unsigned int size);

    void Render();

private:
    void Init();

    void Clean();

private:
    std::unique_ptr<MeshComponent> meshComponent = nullptr;

    std::vector<float> m_vertex;
    std::vector<int> m_indices;
    const int m_unit = 1;
    unsigned int m_N = 100; //default points per line/column
};