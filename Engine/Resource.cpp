#include "Resource.h"

Resource::Resource(std::string uuid, ResourceType type) {
	m_uuid = uuid;
	m_type = type;
}
Resource::~Resource() {

}
ResourceType Resource::GetType() const {
	return m_type;
}

void Resource::SetType(const ResourceType type) {
	m_type = type;
}

std::string Resource::GetUUID() const {
	return m_uuid;
}

void Resource::SetUUID(const std::string uuid) {
	m_uuid = uuid;
}
uint32_t Resource::GetReferenceCount() const {
	return m_referenceCount;
}
void Resource::IncrementReferenceCount() {
	m_referenceCount++;
}
void Resource::DecrementReferenceCount() {
	m_referenceCount--;
	if (m_referenceCount < 0) {
		m_referenceCount = 0;
	}
}
bool Resource::IsLoadedToMemory() const {
	return (m_referenceCount > 0) ? true : false;
}