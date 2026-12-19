#pragma once
#include <iostream>

class GameObject;

enum class ComponentType{
	NONE = 0,
	MESH,
	TRANSFORM,
	MATERIAL,
	CAMERA,
};

class Component {
public:
	Component() {  }
	Component(GameObject* owner) { this->m_owner = owner; }
	virtual ~Component() {}

	virtual void Enable() = 0;
	virtual void Update() = 0;
	virtual void Disable() = 0;

	virtual void CleanUp() = 0;

	ComponentType m_type = ComponentType::NONE;
	bool m_active = true;
	GameObject* m_owner = nullptr;
};