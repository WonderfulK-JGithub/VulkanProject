#include "CollisionEventHandler.h"

#include <Jolt/Physics/Body/Body.h>

#include "ECS/Defines.h"
#include "Physics/PhysicsCommon.h"
#include "Physics/PhysicsWorld.h"

JPH::ValidateResult Wonder::CollisionEventHandler::OnContactValidate(const JPH::Body&, const JPH::Body&,
    JPH::RVec3Arg, const JPH::CollideShapeResult&)
{
    return JPH::ValidateResult::AcceptAllContactsForThisBodyPair;
}

void Wonder::CollisionEventHandler::OnContactAdded(const JPH::Body& inBody1, const JPH::Body& inBody2,
    const JPH::ContactManifold& inManifold, JPH::ContactSettings& ioSettings)
{
    BodyUserData userData1 = static_cast<BodyUserData>(inBody1.GetUserData());
    BodyUserData userData2 = static_cast<BodyUserData>(inBody2.GetUserData());
    
    if (((userData1.contactFlags & ContactStage::Start) || (userData2.contactFlags & ContactStage::Start)) == false)
    {
        return;
    }
    
    auto& physicsWorld = PhysicsWorld::GetInstance();
    
    const ECS::EntityID entity1 = physicsWorld.GetEntityIDFromBodyID(inBody1.GetID());
    const ECS::EntityID entity2 = physicsWorld.GetEntityIDFromBodyID(inBody2.GetID());
    
    std::scoped_lock lock{ myMutex };
    
    CallbackFunctionsMap& callbackFunctions = physicsWorld.AccessCallbackFunctions();
    
    if (userData1.contactFlags & ContactStage::Start)
    {
        auto it = callbackFunctions.find(entity1);
        
        if (it != callbackFunctions.end())
        {
            CollisionCallbackContext context;
            context.self = entity1;
            context.other = entity2;
            context.normal	= { inManifold.mWorldSpaceNormal.GetX(), inManifold.mWorldSpaceNormal.GetY(), inManifold.mWorldSpaceNormal.GetZ() };
            context.stage	= ContactStage::Start;
            context.isTrigger = ioSettings.mIsSensor;

            for (auto& function : it->second)
            {
                myEvents.emplace_back(function,context);
            }
        }
    }

	        
    if (userData2.contactFlags & ContactStage::Start)
    {
        auto it = callbackFunctions.find(entity2);
        
        if (it != callbackFunctions.end())
        {
            CollisionCallbackContext context;
            context.self = entity2;
            context.other = entity1;
            context.normal	= { inManifold.mWorldSpaceNormal.GetX(), inManifold.mWorldSpaceNormal.GetY(), inManifold.mWorldSpaceNormal.GetZ() };
            context.stage	= ContactStage::Start;
            context.isTrigger = ioSettings.mIsSensor;
            
            for (auto& function : it->second)
            {
                myEvents.emplace_back(function,context);
            }
        }
    }
}

void Wonder::CollisionEventHandler::OnContactPersisted(const JPH::Body& inBody1, const JPH::Body& inBody2,
    const JPH::ContactManifold& inManifold, JPH::ContactSettings& ioSettings)
{
    BodyUserData userData1 = static_cast<BodyUserData>(inBody1.GetUserData());
    BodyUserData userData2 = static_cast<BodyUserData>(inBody2.GetUserData());
    
    if (((userData1.contactFlags & ContactStage::Persist) || (userData2.contactFlags & ContactStage::Persist)) == false)
    {
        return;
    }
    
    auto& physicsWorld = PhysicsWorld::GetInstance();
    
    const ECS::EntityID entity1 = physicsWorld.GetEntityIDFromBodyID(inBody1.GetID());
    const ECS::EntityID entity2 = physicsWorld.GetEntityIDFromBodyID(inBody2.GetID());
    
    std::scoped_lock lock{ myMutex };
    
    CallbackFunctionsMap& callbackFunctions = physicsWorld.AccessCallbackFunctions();
    
    if (userData1.contactFlags & ContactStage::Persist)
    {
        auto it = callbackFunctions.find(entity1);
        
        if (it != callbackFunctions.end())
        {
            CollisionCallbackContext context;
            context.self = entity1;
            context.other = entity2;
            context.normal	= { inManifold.mWorldSpaceNormal.GetX(), inManifold.mWorldSpaceNormal.GetY(), inManifold.mWorldSpaceNormal.GetZ() };
            context.stage	= ContactStage::Persist;
            context.isTrigger = ioSettings.mIsSensor;

            for (auto& function : it->second)
            {
                myEvents.emplace_back(function,context);
            }
        }
    }

	        
    if (userData2.contactFlags & ContactStage::Persist)
    {
        auto it = callbackFunctions.find(entity2);
        
        if (it != callbackFunctions.end())
        {
            CollisionCallbackContext context;
            context.self = entity2;
            context.other = entity1;
            context.normal	= { inManifold.mWorldSpaceNormal.GetX(), inManifold.mWorldSpaceNormal.GetY(), inManifold.mWorldSpaceNormal.GetZ() };
            context.stage	= ContactStage::Persist;
            context.isTrigger = ioSettings.mIsSensor;
            
            for (auto& function : it->second)
            {
                myEvents.emplace_back(function,context);
            }
        }
    }
}

void Wonder::CollisionEventHandler::OnContactRemoved(const JPH::SubShapeIDPair& inSubShapePair)
{
    auto& physicsWorld = PhysicsWorld::GetInstance();
    
    const ECS::EntityID entity1 = physicsWorld.GetEntityIDFromBodyID(inSubShapePair.GetBody1ID());
    const ECS::EntityID entity2 = physicsWorld.GetEntityIDFromBodyID(inSubShapePair.GetBody2ID());
    
    std::scoped_lock lock{ myMutex };
    
    CallbackFunctionsMap& callbackFunctions = physicsWorld.AccessCallbackFunctions();
    
    if (ECS::EntityExists(entity1))
    {
        auto it = callbackFunctions.find(entity1);
        
        if (it != callbackFunctions.end())
        {
            CollisionCallbackContext context;
            context.self = entity1;
            context.other = entity2;
            context.normal	= {};
            context.stage	= ContactStage::End;
            context.isTrigger = {};

            for (auto& function : it->second)
            {
                myEvents.emplace_back(function,context);
            }
        }
    }
    
    if (ECS::EntityExists(entity2))
    {
        auto it = callbackFunctions.find(entity2);
        
        if (it != callbackFunctions.end())
        {
            CollisionCallbackContext context;
            context.self = entity2;
            context.other = entity1;
            context.normal	= {};
            context.stage	= ContactStage::End;
            context.isTrigger = {};
            
            for (auto& function : it->second)
            {
                myEvents.emplace_back(function,context);
            }
        }
    }
}

void Wonder::CollisionEventHandler::FlushEvents()
{
    for (const auto& event : myEvents)
    {
        event.first(event.second);
    }
    
    myEvents.clear();
}
