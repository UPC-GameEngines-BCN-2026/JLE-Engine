#pragma once

class AABB;

class FrustrumCulling {
public:
	FrustrumCulling() {}
	~FrustrumCulling() {}

private:
	bool ContainsAABB(const AABB& aabb);
};