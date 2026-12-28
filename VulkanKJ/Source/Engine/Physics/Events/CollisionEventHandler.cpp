#include "CollisionEventHandler.h"

#include "ECS/Defines.h"
#include "Physics/PhysicsCommon.h"

// JPH::ValidateResult Wonder::CollisionEventHandler::OnContactValidate(const JPH::Body&, const JPH::Body&,
//     JPH::RVec3Arg, const JPH::CollideShapeResult&)
// {
//     return JPH::ValidateResult::AcceptAllContactsForThisBodyPair;
// }
//
// void Wonder::CollisionEventHandler::OnContactAdded(const JPH::Body& inBody1, const JPH::Body& inBody2,
//     const JPH::ContactManifold& inManifold, JPH::ContactSettings& ioSettings)
// {
//     const ECS::EntityID entity1 = myWorld->BodyToEntityID(inBody1.GetID());
//     const ECS::EntityID entity2 = myWorld->BodyToEntityID(inBody2.GetID());
//     
//     std::scoped_lock lock{ myMutex };
//     
//     for (const auto& callback : myWorld->GetGlobalCollisionCallbacks())
//     {
//         Wonder::CollisionCallbackContext context;
//         context.self      = entity1;
//         context.other     = entity2;
//         context.stage     = ContactStage::Start;
//         context.isTrigger = ioSettings.mIsSensor;
// 					
//         myEvents.emplace_back([callback, context]
//         {
//             callback(context);
//         });
//     }
//
//     const auto& callbacks = myWorld->GetCollisionCallbacks();
// 	        
//     if (callbacks.contains(entity1))
//     {
//         for (const auto& collisionCallback : callbacks.at(entity1))
//         {
//             CollisionCallbackContext context;
//             context.self = entity1;
//             context.other = entity2;
//             context.normal	= { inManifold.mWorldSpaceNormal.GetX(), inManifold.mWorldSpaceNormal.GetY(), inManifold.mWorldSpaceNormal.GetZ() };
//             context.stage	= ContactStage::Start;
//             context.isTrigger = ioSettings.mIsSensor;
// 					
//             myEvents.emplace_back([collisionCallback, context]
//             {
//                 collisionCallback(context);
//             });
//         }
//     }
// 	        
//     if (callbacks.contains(entity2))
//     {
//         for (const auto& collisionCallback : callbacks.at(entity2))
//         {
//             CollisionCallbackContext context;
//             context.self = entity2;
//             context.other = entity1;
//             context.normal	= Tga::Vector3f{ inManifold.mWorldSpaceNormal.GetX(), inManifold.mWorldSpaceNormal.GetY(), inManifold.mWorldSpaceNormal.GetZ() } * -1.0f;
//             context.stage	= ContactStage::Start;
//             context.isTrigger = ioSettings.mIsSensor;
// 					
//             myEvents.emplace_back([collisionCallback, context]
//             {
//                 collisionCallback(context);
//             });
//         }
//     }
// }
//
// void Wonder::CollisionEventHandler::OnContactPersisted(const JPH::Body& inBody1, const JPH::Body& inBody2,
//     const JPH::ContactManifold& inManifold, JPH::ContactSettings& ioSettings)
// {
//     const ECS::EntityID entity1 = myWorld->BodyToEntityID(inBody1.GetID());
//     const ECS::EntityID entity2 = myWorld->BodyToEntityID(inBody2.GetID());
//     
//     std::scoped_lock lock{ myMutex };
//     
//     for (const auto& callback : myWorld->GetGlobalCollisionCallbacks())
//     {
//         CollisionCallbackContext context;
//         context.self      = entity1;
//         context.other     = entity2;
//         context.stage     = ContactStage::Persist;
//         context.isTrigger = ioSettings.mIsSensor;
// 					
//         myEvents.emplace_back([callback, context]
//         {
//             callback(context);
//         });
//     }
// 	        
//     const auto& callbacks = myWorld->GetCollisionCallbacks();
//     
//     if (callbacks.contains(entity1))
//     {
//         for (const auto& collisionCallback : callbacks.at(entity1))
//         {
//             CollisionCallbackContext context;
//             context.self = entity1;
//             context.other = entity2;
//             context.normal	= { inManifold.mWorldSpaceNormal.GetX(), inManifold.mWorldSpaceNormal.GetY(), inManifold.mWorldSpaceNormal.GetZ() };
//             context.stage	= ContactStage::Persist;
//             context.isTrigger = ioSettings.mIsSensor;
// 					
//             myEvents.emplace_back([collisionCallback, context]
//             {
//                 collisionCallback(context);
//             });
//         }
//     }
// 	        
//     if (callbacks.contains(entity2))
//     {
//         for (const auto& collisionCallback : callbacks.at(entity2))
//         {
//             CollisionCallbackContext context;
//             context.self = entity2;
//             context.other = entity1;
//             context.normal	= Tga::Vector3f{ inManifold.mWorldSpaceNormal.GetX(), inManifold.mWorldSpaceNormal.GetY(), inManifold.mWorldSpaceNormal.GetZ() } * -1.0f;
//             context.stage	= ContactStage::Persist;
//             context.isTrigger = ioSettings.mIsSensor;
// 					
//             myEvents.emplace_back([collisionCallback, context]
//             {
//                 collisionCallback(context);
//             });
//         }
//     }
// }
//
// void Wonder::CollisionEventHandler::OnContactRemoved(const JPH::SubShapeIDPair& inSubShapePair)
// {
//     const ECS::EntityID entity1 = myWorld->BodyToEntityID(inSubShapePair.GetBody1ID());
//     const ECS::EntityID entity2 = myWorld->BodyToEntityID(inSubShapePair.GetBody2ID());
// 	        
//     std::scoped_lock lock{ myMutex };
//     
//     for (const CollisionCallbackFn& callback : myWorld->GetGlobalCollisionCallbacks())
//     {
//         CollisionCallbackContext context;
//         context.self      = entity1;
//         context.other     = entity2;
//         context.stage     = ContactStage::End;
//         context.isTrigger = myWorld->IsSensor(inSubShapePair.GetBody1ID()) || myWorld->IsSensor(inSubShapePair.GetBody2ID());
// 					
//         myEvents.emplace_back([callback, context]
//         {
//             callback(context);
//         });
//     }
// 	        
//     const auto& callbacks = myWorld->GetCollisionCallbacks();
//     
//     if (callbacks.contains(entity1))
//     {
//         for (const auto& collisionCallback : callbacks.at(entity1))
//         {
//             CollisionCallbackContext context;
//             context.self      = entity1;
//             context.other     = entity2;
//             context.stage     = ContactStage::End;
//             context.isTrigger = myWorld->IsSensor(inSubShapePair.GetBody1ID()) || myWorld->IsSensor(inSubShapePair.GetBody2ID());
//             
//             myEvents.emplace_back([collisionCallback, context]
//             {
//                 collisionCallback(context);
//             });
//         }
//     }
// 	        
//     if (callbacks.contains(entity2))
//     {
//         for (const auto& collisionCallback : callbacks.at(entity2))
//         {
//             CollisionCallbackContext context;
//             context.self      = entity2;
//             context.other     = entity1;
//             context.stage     = ContactStage::End;
//             context.isTrigger = myWorld->IsSensor(inSubShapePair.GetBody1ID()) || myWorld->IsSensor(inSubShapePair.GetBody2ID());
// 					
//             myEvents.emplace_back([collisionCallback, context]
//             {
//                 collisionCallback(context);
//             });
//         }
//     }
// }
//
// void Wonder::CollisionEventHandler::FlushEvents()
// {
//     for (const auto& event : myEvents)
//     {
//         if (event != nullptr)
//         {
//             event();
//         }
//     }
//     
//     myEvents.clear();
// }
