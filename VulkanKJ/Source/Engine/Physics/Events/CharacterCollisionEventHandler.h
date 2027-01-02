#pragma once
#include <mutex>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Character/CharacterVirtual.h>

#include "Physics/PhysicsCommon.h"

namespace Wonder
{
    class CharacterCollisionEventHandler : public JPH::CharacterContactListener
    {
    public:
        CharacterCollisionEventHandler() = default;
        ~CharacterCollisionEventHandler() override = default;
        
        virtual void OnCharacterContactAdded(const JPH::CharacterVirtual *inCharacter, const JPH::CharacterContact &inContact, 
            JPH::CharacterContactSettings &ioSettings) override;
        virtual void OnCharacterContactPersisted(const JPH::CharacterVirtual *inCharacter, const JPH::CharacterContact &inContact, 
            JPH::CharacterContactSettings &ioSettings) override;
        virtual void OnCharacterContactRemoved(const JPH::CharacterVirtual* inCharacter, const JPH::CharacterID& inOtherCharacterID, const JPH::SubShapeID& inSubShapeID2) override;
        
        void FlushEvents();
        
    private:
        std::mutex myMutex;
		
        std::vector<std::pair<CollisionCallbackFn,CollisionCallbackContext>> myEvents;
    };
}
