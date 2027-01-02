#pragma once

#include <mutex>
#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/ContactListener.h>

#include "Physics/PhysicsCommon.h"

namespace Wonder
{
	class CollisionEventHandler : public JPH::ContactListener
	{
	public:
	    // See: ContactListener
	    virtual JPH::ValidateResult OnContactValidate(const JPH::Body &inBody1, const JPH::Body &inBody2, JPH::RVec3Arg inBaseOffset, const JPH::CollideShapeResult &inCollisionResult) override;

		virtual void OnContactAdded(const JPH::Body &inBody1, const JPH::Body &inBody2, const JPH::ContactManifold &inManifold, JPH::ContactSettings &ioSettings) override;

		virtual void OnContactPersisted(const JPH::Body &inBody1, const JPH::Body &inBody2, const JPH::ContactManifold &inManifold, JPH::ContactSettings &ioSettings) override;

		virtual void OnContactRemoved(const JPH::SubShapeIDPair &inSubShapePair) override;
		
		void FlushEvents();
		
	private:
		std::mutex myMutex;
		
		std::vector<std::pair<CollisionCallbackFn,CollisionCallbackContext>> myEvents;
	};
}
