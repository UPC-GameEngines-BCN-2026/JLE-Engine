#include "Importer.h"
#include "../Log.h"
#include <iostream>
#include <fstream>
#include <Windows.h>

#include "../../Engine/Mesh.h"

#define TAB '\t'
Editor::Importer::Importer() {

}
Editor::Importer::~Importer() {

}
bool Editor::Importer::Awake() {
	wchar_t path[] = L"Library";
	if (CreateDirectoryW(path, NULL) || ERROR_ALREADY_EXISTS == GetLastError())
	{
		LOG("Created Library");
	}
	else
	{
		LOG("Failed to create a Library");
		return false;
	}
	return true;
}
void Editor::Importer::ImportMeshToCustomFile(const Mesh& mesh, const std::string name) {
	std::string path = "Library/" + name + ".jleMesh";
	std::ofstream meshFile(path, std::ios::binary);

    unsigned int vertexCount = mesh.m_Positions.size();
    unsigned int texCount = mesh.m_TextCoords.size();
    unsigned int indexCount = mesh.m_Indices.size();
    unsigned int triangleNormalsCount = mesh.m_triangleNormals.size();
    unsigned int vertexNormalsCount = mesh.m_vertexNormals.size();
    unsigned int vertexLayout = (unsigned int)(mesh.m_vertexLayout.type);
    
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
	LOG("Imported to custom mesh file: " + name);
}