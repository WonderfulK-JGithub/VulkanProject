// #include "CharacterCollisionEventHandler.h"
//
// #include "ECS/Entity.h"
// #include "Physics/PhysicsCommon.h"
//
// void Wonder::CharacterCollisionEventHandler::OnCharacterContactAdded(const JPH::CharacterVirtual* inCharacter, const JPH::CharacterVirtual* inOtherCharacter, 
//     [[maybe_unused]] const JPH::SubShapeID& inSubShapeID2, [[maybe_unused]] JPH::RVec3Arg inContactPosition, JPH::Vec3Arg inContactNormal, [[maybe_unused]] JPH::CharacterContactSettings& ioSettings)
// {
//     const ECS::Entity entity1 = myWorld->BodyToEntityID(inCharacter->GetInnerBodyID());
//     const ECS::Entity entity2 = myWorld->BodyToEntityID(inOtherCharacter->GetInnerBodyID());
//     
//     std::scoped_lock lock{ myMutex };
//     
//     for (const auto& callback : myWorld->GetGlobalCollisionCallbacks())
//     {
//         CollisionCallbackContext context;
//         context.self      = entity1.GetID();
//         context.other     = entity2.GetID();
//         context.normal    = Tga::Vector3f{ inContactNormal.GetX(), inContactNormal.GetY(), inContactNormal.GetZ() };
//         context.stage     = ContactStage::Start;
//         context.isTrigger = false;
// 					
//         myEvents.emplace_back([callback, context]
//         {
//             callback(context);
//         });
//     }
//     
//     const auto& callbacks = myWorld->GetCollisionCallbacks();
//     
//     if (callbacks.contains(entity1.GetID()))
//     {
//         for (const auto& collisionCallback : callbacks.at(entity1.GetID()))
//         {
//             CollisionCallbackContext context;
//             context.self      = entity1.GetID();
//             context.other     = entity2.GetID();
//             context.normal	  = Tga::Vector3f{ inContactNormal.GetX(), inContactNormal.GetY(), inContactNormal.GetZ() };
//             context.stage	  = ContactStage::Start;
//             context.isTrigger = false;
// 					
//             myEvents.emplace_back([collisionCallback, context]
//             {
//                 collisionCallback(context);
//             });
//         }
//     }
// 	        
//     if (callbacks.contains(entity2.GetID()))
//     {
//         for (const auto& collisionCallback : callbacks.at(entity2.GetID()))
//         {
//             CollisionCallbackContext context;
//             context.self      = entity2.GetID();
//             context.other     = entity1.GetID();
//             context.normal	  = Tga::Vector3f{ inContactNormal.GetX(), inContactNormal.GetY(), inContactNormal.GetZ() } * -1.0f;
//             context.stage	  = ContactStage::Start;
//             context.isTrigger = false;
// 					
//             myEvents.emplace_back([collisionCallback, context]
//             {
//                 collisionCallback(context);
//             });
//         }
//     }
// }
//
// void Wonder::CharacterCollisionEventHandler::OnCharacterContactPersisted(const JPH::CharacterVirtual* inCharacter, const JPH::CharacterVirtual* inOtherCharacter, 
//     [[maybe_unused]] const JPH::SubShapeID& inSubShapeID2, [[maybe_unused]] JPH::RVec3Arg inContactPosition, [[maybe_unused]] JPH::Vec3Arg inContactNormal, [[maybe_unused]] JPH::CharacterContactSettings& ioSettings)
// {
//     const ECS::Entity entity1 = myWorld->BodyToEntityID(inCharacter->GetInnerBodyID());
//     const ECS::Entity entity2 = myWorld->BodyToEntityID(inOtherCharacter->GetInnerBodyID());
//     
//     std::scoped_lock lock{ myMutex };
//     
//     for (const auto& callback : myWorld->GetGlobalCollisionCallbacks())
//     {
//         CollisionCallbackContext context;
//         context.self      = entity1.GetID();
//         context.other     = entity2.GetID();
//         context.normal    = Tga::Vector3f{ inContactNormal.GetX(), inContactNormal.GetY(), inContactNormal.GetZ() };
//         context.stage     = ContactStage::Persist;
//         context.isTrigger = false;
// 					
//         myEvents.emplace_back([callback, context]
//         {
//             callback(context);
//         });
//     }
//     
//     const auto& callbacks = myWorld->GetCollisionCallbacks();
//     
//     if (callbacks.contains(entity1.GetID()))
//     {
//         for (const auto& collisionCallback : callbacks.at(entity1.GetID()))
//         {
//             CollisionCallbackContext context;
//             context.self      = entity1.GetID();
//             context.other     = entity2.GetID();
//             context.normal	  = Tga::Vector3f{ inContactNormal.GetX(), inContactNormal.GetY(), inContactNormal.GetZ() };
//             context.stage	  = ContactStage::Persist;
//             context.isTrigger = false;
// 					
//             myEvents.emplace_back([collisionCallback, context]
//             {
//                 collisionCallback(context);
//             });
//         }
//     }
// 	        
//     if (callbacks.contains(entity2.GetID()))
//     {
//         for (const auto& collisionCallback : callbacks.at(entity2.GetID()))
//         {
//             CollisionCallbackContext context;
//             context.self      = entity2.GetID();
//             context.other     = entity1.GetID();
//             context.normal	  = Tga::Vector3f{ inContactNormal.GetX(), inContactNormal.GetY(), inContactNormal.GetZ() } * -1.0f;
//             context.stage	  = ContactStage::Persist;
//             context.isTrigger = false;
// 					
//             myEvents.emplace_back([collisionCallback, context]
//             {
//                 collisionCallback(context);
//             });
//         }
//     }
// }
//
// void Wonder::CharacterCollisionEventHandler::OnCharacterContactRemoved(const JPH::CharacterVirtual* inCharacter, [[maybe_unused]] const JPH::CharacterID& inOtherCharacterID, 
//     [[maybe_unused]] const JPH::SubShapeID& inSubShapeID2)
// {
//     const ECS::Entity entity1 = myWorld->BodyToEntityID(inCharacter->GetInnerBodyID());
//     
//     std::scoped_lock lock{ myMutex };
//     
//     for (const auto& callback : myWorld->GetGlobalCollisionCallbacks())
//     {
//         CollisionCallbackContext context;
//         context.self      = entity1.GetID();
//         context.other     = entity1.GetID();
//         context.stage     = ContactStage::End;
//         context.isTrigger = false;
// 					
//         myEvents.emplace_back([callback, context]
//         {
//             callback(context);
//         });
//     }
//     
//     const auto& callbacks = myWorld->GetCollisionCallbacks();
//     
//     if (callbacks.contains(entity1.GetID()))
//     {
//         for (const auto& collisionCallback : callbacks.at(entity1.GetID()))
//         {
//             CollisionCallbackContext context;
//             context.self      = entity1.GetID();
//             context.other     = entity1.GetID();
//             context.stage	  = ContactStage::End;
//             context.isTrigger = false;
// 					
//             myEvents.emplace_back([collisionCallback, context]
//             {
//                 collisionCallback(context);
//             });
//         }
//     }
// }
//
// void Wonder::CharacterCollisionEventHandler::FlushEvents()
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
