#include "FrustrumCulling.h"

#include "../../Editor/App.h"
#include "../Modules/Scene.h"
#include "../Octree.h"
#include "../Components/CameraComponent.h"

bool FrustrumCulling::ContainsAABB(const AABB& aabb)
{
	App::GetInstance().scene->GetCurrentCamera();
	return true;
}
