#include "CharacterCollisionEventHandler.h"

#include "ECS/Entity.h"
#include "Physics/PhysicsCommon.h"
#include "Physics/PhysicsWorld.h"

void Wonder::CharacterCollisionEventHandler::OnCharacterContactAdded(const JPH::CharacterVirtual *inCharacter, 
    const JPH::CharacterContact &inContact, [[maybe_unused]] JPH::CharacterContactSettings &ioSettings)
{
    auto& physicsWorld = PhysicsWorld::GetInstance();
    
    const ECS::EntityID entity1 = physicsWorld.GetEntityIDFromBodyID(inCharacter->GetInnerBodyID());
    const ECS::EntityID entity2 = physicsWorld.GetEntityIDFromBodyID(inContact.mCharacterB->GetInnerBodyID());
    
    std::scoped_lock lock{ myMutex };
    
    CallbackFunctionsMap& callbackFunctions = physicsWorld.AccessCallbackFunctions();
    
    auto it = callbackFunctions.find(entity1);
        
    if (it != callbackFunctions.end())
    {
        CollisionCallbackContext context;
        context.self = entity1;
        context.other = entity2;
        context.normal	= JoltToGlm(inContact.mContactNormal);
        context.stage	= ContactStage::Start;
        context.isTrigger = false;

        for (auto& function : it->second)
        {
            myEvents.emplace_back(function,context);
        }
    }

	        
    it = callbackFunctions.find(entity2);
        
    if (it != callbackFunctions.end())
    {
        CollisionCallbackContext context;
        context.self = entity2;
        context.other = entity1;
        context.normal	= JoltToGlm(inContact.mContactNormal);
        context.stage	= ContactStage::Start;
        context.isTrigger = false;
            
        for (auto& function : it->second)
        {
            myEvents.emplace_back(function,context);
        }
    }
}

void Wonder::CharacterCollisionEventHandler::OnCharacterContactPersisted(const JPH::CharacterVirtual *inCharacter, 
    const JPH::CharacterContact &inContact, [[maybe_unused]] JPH::CharacterContactSettings &ioSettings)
{
    auto& physicsWorld = PhysicsWorld::GetInstance();
    
    const ECS::EntityID entity1 = physicsWorld.GetEntityIDFromBodyID(inCharacter->GetInnerBodyID());
    const ECS::EntityID entity2 = physicsWorld.GetEntityIDFromBodyID(inContact.mCharacterB->GetInnerBodyID());
    
    std::scoped_lock lock{ myMutex };
    
    CallbackFunctionsMap& callbackFunctions = physicsWorld.AccessCallbackFunctions();
    
    auto it = callbackFunctions.find(entity1);
        
    if (it != callbackFunctions.end())
    {
        CollisionCallbackContext context;
        context.self = entity1;
        context.other = entity2;
        context.normal	= JoltToGlm(inContact.mContactNormal);
        context.stage	= ContactStage::Persist;
        context.isTrigger = false;

        for (auto& function : it->second)
        {
            myEvents.emplace_back(function,context);
        }
    }

	        
    it = callbackFunctions.find(entity2);
        
    if (it != callbackFunctions.end())
    {
        CollisionCallbackContext context;
        context.self = entity2;
        context.other = entity1;
        context.normal	= JoltToGlm(inContact.mContactNormal);
        context.stage	= ContactStage::Persist;
        context.isTrigger = false;
            
        for (auto& function : it->second)
        {
            myEvents.emplace_back(function,context);
        }
    }
}

void Wonder::CharacterCollisionEventHandler::OnCharacterContactRemoved([[maybe_unused]] const JPH::CharacterVirtual* inCharacter, 
    [[maybe_unused]] const JPH::CharacterID& inOtherCharacterID, 
    [[maybe_unused]] const JPH::SubShapeID& inSubShapeID2)
{
    // Empty for now, probably will never be needed anyways
}

void Wonder::CharacterCollisionEventHandler::FlushEvents()
{
    for (const auto& event : myEvents)
    {
        event.first(event.second);
    }
    
    myEvents.clear();
}
