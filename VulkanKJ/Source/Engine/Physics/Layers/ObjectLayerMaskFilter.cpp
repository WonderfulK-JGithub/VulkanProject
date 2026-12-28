#include "ObjectLayerMaskFilter.h"

Wonder::ObjectLayerMaskFilter::ObjectLayerMaskFilter(uint32_t aLayerMask) 
	: myLayerMask(aLayerMask)
{
}

bool Wonder::ObjectLayerMaskFilter::ShouldCollide([[maybe_unused]]const JPH::ObjectLayer inObject1) const
{
	return ((1u << inObject1) & myLayerMask) != 0u;
}

Wonder::EntityFiler::EntityFiler(ECS::EntityID aIgnoredEntity)
	: myIgnoredEntity(aIgnoredEntity)
{
}

bool Wonder::EntityFiler::ShouldCollide([[maybe_unused]] const JPH::BodyID& inBodyID) const
{
	// if (!myIgnoredEntity.IsValid())
	// {
	// 	return true;
	// }
	
	return true;
	//return myPhysicsWorld->BodyToEntityID(inBodyID) != myIgnoredEntity.GetID();
}
