#include "FrustrumCulling.h"

#include "../../Editor/App.h"
#include "../Modules/Camera.h"
#include "../Octree.h"
#include "../Components/CameraComponent.h"

bool FrustrumCulling::ContainsAABB(const AABB& aabb)
{
	App::GetInstance().camera->GetActiveCamera();

	return true;
}