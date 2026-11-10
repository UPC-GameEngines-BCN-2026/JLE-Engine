#include "Importer.h"
#include "../Log.h"
#include <iostream>
#include <fstream>
#include <Windows.h>

#include "../../Engine/Mesh.h"

#define TAB '\t'
Importer::Importer() {

}
Importer::~Importer() {

}
bool Importer::Awake() {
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
void Importer::ImportMeshToCustomFile(const Mesh& mesh, const std::string name) {
	std::string path = "Library/" + name + ".jleMesh";
	std::ofstream meshFile(path);
	meshFile << "{" << std::endl;
	meshFile << TAB << '"' << "MeshCount" << '"' << ": " << mesh.m_Meshes.size() << ", " << std::endl;
	meshFile << TAB << '"' << "VertexCount" << '"' << ": " << mesh.m_Positions.size() << ", " << std::endl;
	meshFile << TAB << '"' << "TexCount" << '"' << ": " << mesh.m_TextCoords.size() << ", " << std::endl;
	meshFile << TAB << '"' << "IndexCount" << '"' << ": " << mesh.m_Indices.size() << ", " << std::endl;
	meshFile << TAB << '"' << "TriangleNormalsCount" << '"' << ": " << mesh.m_triangleNormals.size() << ", " << std::endl;
	meshFile << TAB << '"' << "VertexNormalsCount" << '"' << ": " << mesh.m_vertexNormals.size() << ", " << std::endl;
	meshFile << TAB << '"' << "Meshes" << '"' << ": [" << std::endl;
	for (int a = 0; a < mesh.m_Meshes.size(); a++) {
		meshFile << TAB << TAB << "{" << std::endl;
		meshFile << TAB << TAB << TAB << '"' << "numIndices" << '"' << ": " << mesh.m_Meshes[a].numIndices << "," << std::endl;
		meshFile << TAB << TAB << TAB << '"' << "baseVertex" << '"' << ": " << mesh.m_Meshes[a].baseVertex << "," << std::endl;
		meshFile << TAB << TAB << TAB << '"' << "baseIndex" << '"' << ": " << mesh.m_Meshes[a].baseIndex << "," << std::endl;
		meshFile << TAB << TAB << TAB << '"' << "materialIndex" << '"' << ": " << mesh.m_Meshes[a].materialIndex << std::endl;
		meshFile << TAB << TAB << "}";
		if (a == mesh.m_Meshes.size() - 1) {
			meshFile << std::endl;
		}
		else {
			meshFile << "," << std::endl;
		}
	}
	meshFile << TAB << "]," << std::endl;
	meshFile << TAB << '"' << "VertexPosition" << '"' << ": [" << std::endl;
	for (int a = 0; a < mesh.m_Positions.size(); a++) {
		meshFile << TAB << TAB << "{";
		meshFile << "[" << mesh.m_Positions[a].x << "," << mesh.m_Positions[a].y << "," << mesh.m_Positions[a].z << "]";
		meshFile << "}";
		if (a == mesh.m_Positions.size() - 1) {
			meshFile << std::endl;
		}
		else {
			meshFile << "," << std::endl;
		}
	}
	meshFile << TAB << "]," << std::endl;
	meshFile << TAB << '"' << "TextureCoordinates" << '"' << ": [" << std::endl;
	for (int a = 0; a < mesh.m_TextCoords.size(); a++) {
		meshFile << TAB << TAB << "{";
		meshFile << "[" << mesh.m_TextCoords[a].x << "," << mesh.m_TextCoords[a].y << "]";
		meshFile << "}";
		if (a == mesh.m_TextCoords.size() - 1) {
			meshFile << std::endl;
		}
		else {
			meshFile << "," << std::endl;
		}
	}
	meshFile << TAB << "]," << std::endl;
	meshFile << TAB << '"' << "Indices" << '"' << ": [";
	for (int a = 0; a < mesh.m_Indices.size(); a++) {
		meshFile << mesh.m_Indices[a];
		if (a == mesh.m_Indices.size() - 1) {

		}
		else {
			meshFile << ",";
		}
	}
	meshFile << "]," << std::endl;
	meshFile << TAB << '"' << "TriangleNormals" << '"' << ": [" << std::endl;
	for (int a = 0; a < mesh.m_triangleNormals.size(); a++) {
		meshFile << TAB << TAB << "{" << std::endl;
		meshFile << TAB << TAB << TAB << '"' << "normal" << '"' << ": [" << mesh.m_triangleNormals[a].normal.x << "," << mesh.m_triangleNormals[a].normal.y << "," << mesh.m_triangleNormals[a].normal.z << "]," << std::endl;
		meshFile << TAB << TAB << TAB << '"' << "position" << '"' << ": [" << mesh.m_triangleNormals[a].position.x << "," << mesh.m_triangleNormals[a].position.y << "," << mesh.m_triangleNormals[a].position.z << "]," << std::endl;
		meshFile << TAB << TAB << TAB << '"' << "length" << '"' << ": " << mesh.m_triangleNormals[a].length << std::endl;
		meshFile << TAB << TAB << "}";
		if (a == mesh.m_triangleNormals.size() - 1) {
			meshFile << std::endl;
		}
		else {
			meshFile << "," << std::endl;
		}
	}
	meshFile << TAB << "]," << std::endl;
	meshFile << TAB << '"' << "VertexNormals" << '"' << ": [" << std::endl;
	for (int a = 0; a < mesh.m_vertexNormals.size(); a++) {
		meshFile << TAB << TAB << "{";
		meshFile << "[" << mesh.m_vertexNormals[a].x << "," << mesh.m_vertexNormals[a].y << "," << mesh.m_vertexNormals[a].z << "]";
		meshFile << "}";
		if (a == mesh.m_vertexNormals.size() - 1) {
			meshFile << std::endl;
		}
		else {
			meshFile << "," << std::endl;
		}
	}
	meshFile << TAB << "]" << std::endl;
	meshFile << "}" << std::endl;
	meshFile.close();
	LOG("Imported to custom mesh file: " + name);
}