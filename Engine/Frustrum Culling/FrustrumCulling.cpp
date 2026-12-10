#include "FrustrumCulling.h"

#include "../../Editor/App.h"
#include "../Modules/Camera.h"
#include "../Octree.h"
#include "../Components/CameraComponent.h"

bool FrustrumCulling::ContainsAABB(const AABB& aabb)
{
	CameraComponent* activeCamera = App::GetInstance().camera->GetActiveCamera();
	float n = activeCamera->nearPlane;
	float f = activeCamera->farPlane;
	glm::vec3 position = activeCamera->GetTransform()->position;



	return true;
}