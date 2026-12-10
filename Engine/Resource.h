#pragma once
#include <string>
#include "uuid.h"
enum ResourceType {
	TEXTURE,
	MESH,
	MODEL,
	AUDIO,
	SCENE,
	BONE,
	ANIMATION,

	UNKNOWN
};

class Resource {
public:
	Resource() {};
	Resource(std::string uuid, ResourceType type);
	virtual ~Resource();
	ResourceType GetType() const;
	void SetType(const ResourceType type);
	std::string GetUUID() const;
	void SetUUID(const std::string uuid);
	uint32_t GetReferenceCount() const;
	void IncrementReferenceCount();
	void DecrementReferenceCount();
	bool IsLoadedToMemory() const;

protected:
	std::string m_uuid = "";
	ResourceType m_type = UNKNOWN;
	uint32_t m_referenceCount = 0;
};