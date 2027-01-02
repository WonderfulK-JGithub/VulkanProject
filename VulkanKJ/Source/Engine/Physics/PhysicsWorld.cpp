#include "PhysicsWorld.h"

#include "ECS/View.hpp"
#include "ECS/Components/Physics/SphereColliderComponent.h"
#include "ECS/Components/Physics/StaticBodyComponent.h"
#include "Jolt/Physics/Body/BodyCreationSettings.h"
#include "Jolt/Physics/Collision/Shape/SphereShape.h"
#include "PhysicsCommon.h"
#include "ECS/Components/TagComponents.h"
#include "Math/VectorUtil.h"

static void TraceImpl(const char *inFMT, ...)
{
    // Format the message
    va_list list;
    va_start(list, inFMT);
    char buffer[1024];
    vsnprintf(buffer, sizeof(buffer), inFMT, list);
    va_end(list);

    // Print to the TTY
    LOG_INFO(buffer);
}

namespace Wonder
{
    static PhysicsWorld* localPhysicsWorld = nullptr;
}

void PhysicsWorld::Initialize()
{
    Wonder::localPhysicsWorld = this;
    
    JPH::RegisterDefaultAllocator();
    JPH::Trace = TraceImpl;
    
    JPH_IF_ENABLE_ASSERTS(JPH::AssertFailed = AssertFailedImpl);
    
    JPH::Factory::sInstance = new JPH::Factory();
    
    JPH::RegisterTypes();
    
    constexpr uint32_t cMaxBodies = 1024 * 8;
    constexpr uint32_t cNumBodyMutexes = 0;
    constexpr uint32_t cMaxBodyPairs = 1024;
    constexpr uint32_t cMaxContactConstraints = 1024;
    
    JPH::PhysicsSettings settings{};
    myPhysicsSystem.Init(cMaxBodies, cNumBodyMutexes, cMaxBodyPairs, cMaxContactConstraints, myBroadPhaseLayerInterface, 
        myObjectVsBroadPhaseLayerFilter, myObjectLayerPairFilter);
    myPhysicsSystem.SetContactListener(&myCollisionEventHandler);
    myPhysicsSystem.SetPhysicsSettings(settings);
    myPhysicsSystem.SetGravity(Wonder::GlmToJolt(GRAVITY_FORCE));
        	
    myAllocatorImpl = std::make_shared<JPH::TempAllocatorImpl>(10 * 1024 * 1024);
    myJobSystem = std::make_shared<JPH::JobSystemThreadPool>(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, std::thread::hardware_concurrency() - 1);
}

void PhysicsWorld::ShutDown()
{
    //This function should not be needed
    //DeregisterAllPhysicsEntities();
   	
    JPH::UnregisterTypes();
   	
    delete JPH::Factory::sInstance;
    JPH::Factory::sInstance = nullptr;
}

PhysicsWorld& PhysicsWorld::GetInstance()
{
    return *Wonder::localPhysicsWorld;
}

void PhysicsWorld::Simulate(const float aDeltaTime)
{
    ECS::View<CharacterBodyComponent> view{};
    view.ForEach([this,aDeltaTime](CharacterBodyComponent& aCharacterBody)
    { 
        const JPH::Vec3 up = aCharacterBody.character->GetUp();

        JPH::CharacterVirtual::ExtendedUpdateSettings update_settings;

        aCharacterBody.character->SetLinearVelocity(Wonder::GlmToJolt(aCharacterBody.linearVelocity));
        aCharacterBody.character->UpdateGroundVelocity();
        
        const JPH::Vec3 gravity = -up * myPhysicsSystem.GetGravity().Length();
        aCharacterBody.character->ExtendedUpdate(aDeltaTime, gravity, update_settings, 
           myPhysicsSystem.GetDefaultBroadPhaseLayerFilter(Wonder::PhysicsLayers::DEFAULT_DYNAMIC_LAYER), 
           myPhysicsSystem.GetDefaultLayerFilter(aCharacterBody.layerProperty.layer), {}, {},
           *myAllocatorImpl);
    });
    
    constexpr int steps = 1;
    myPhysicsSystem.Update(aDeltaTime, steps, myAllocatorImpl.get(), myJobSystem.get());
}

void PhysicsWorld::PostSimulate()
{
    JPH::BodyInterface& bodyInterface = myPhysicsSystem.GetBodyInterface();
    {
        ECS::View<RigidBodyComponent> view{};
        view.ForEach([&](RigidBodyComponent& aRigidBody)
        { 
            JPH::Vec3 pos{};
            JPH::Quat rot{};
            bodyInterface.GetPositionAndRotation(aRigidBody.bodyID, pos, rot);

            const glm::quat rotation = Wonder::JoltToGlm(rot);
            const glm::vec3 position = Wonder::JoltToGlm(pos);
        
            aRigidBody.previousPhysicsPosition = aRigidBody.currentPhysicsPosition;
            aRigidBody.previousPhysicsRotation = aRigidBody.currentPhysicsRotation;
        
            aRigidBody.currentPhysicsPosition = position;
            aRigidBody.currentPhysicsRotation = rotation;
        
            if (aRigidBody.isKinematic == false)
            {
                JPH::Vec3 linVel{};
                JPH::Vec3 angVel{};
                bodyInterface.GetLinearAndAngularVelocity(aRigidBody.bodyID, linVel, angVel);
            
                aRigidBody.linearVelocity = Wonder::JoltToGlm(linVel);
                aRigidBody.angularVelocity = Wonder::JoltToGlm(angVel);
            }
        });
    }
    
    {
        ECS::View<CharacterBodyComponent> view{};
        view.ForEach([&](CharacterBodyComponent& aCharacterBody)
        { 
            JPH::Vec3 pos{};
            JPH::Quat rot{};
            bodyInterface.GetPositionAndRotation(aCharacterBody.bodyID, pos, rot);

            const glm::quat rotation = Wonder::JoltToGlm(rot);
            const glm::vec3 position = Wonder::JoltToGlm(pos);
        
            aCharacterBody.previousPhysicsPosition = aCharacterBody.currentPhysicsPosition;
            aCharacterBody.previousPhysicsRotation = aCharacterBody.currentPhysicsRotation;
        
            aCharacterBody.currentPhysicsPosition = position;
            aCharacterBody.currentPhysicsRotation = rotation;
        });
    }
    
    myCollisionEventHandler.FlushEvents();
    myCharacterCollisionEventHandler.FlushEvents();
}

void PhysicsWorld::Interpolate(const float aAlpha)
{
    {
        ECS::View<Goose::TransformComponent, RigidBodyComponent> view{};
        view.ForEach([&](Goose::TransformComponent& aTransform, const RigidBodyComponent& aRigidBody)
        { 
            aTransform.position = Wonder::Lerp(aRigidBody.previousPhysicsPosition,aRigidBody.currentPhysicsPosition,aAlpha);
            aTransform.rotation = glm::slerp(aRigidBody.previousPhysicsRotation, aRigidBody.currentPhysicsRotation,aAlpha);
        });
    }
    {
        ECS::View<Goose::TransformComponent, CharacterBodyComponent> view{};
        view.ForEach([&](Goose::TransformComponent& aTransform, const CharacterBodyComponent& aRigidBody)
        { 
            aTransform.position = Wonder::Lerp(aRigidBody.previousPhysicsPosition,aRigidBody.currentPhysicsPosition,aAlpha);
            aTransform.rotation = glm::slerp(aRigidBody.previousPhysicsRotation, aRigidBody.currentPhysicsRotation,aAlpha);
        });
    }
}

void PhysicsWorld::RegisterNewPhysicsEntities()
{
    constexpr ECS::ViewWithAny<ECS::Awoken> awakeFilter;
    {
        ECS::View<Goose::TransformComponent, StaticBodyComponent, SphereColliderComponent> view{awakeFilter};
        view.ForEach([this](ECS::Entity aEntity, const Goose::TransformComponent& aTransform, 
            StaticBodyComponent& aStaticBody, const SphereColliderComponent& aCollider)
        { 
            JPH::ShapeRefC shape = CreateShapeOfCollider(aCollider,aTransform);
            JPH::Body* body = CreateStaticBody(aTransform,aStaticBody,shape);
            aStaticBody.bodyID = body->GetID();
        
            myBodyIdToEntity.insert({body->GetID(),aEntity});
            myBodiesToAdd.push_back(body->GetID());
        });
    }

    {
        ECS::View<Goose::TransformComponent, StaticBodyComponent, BoxColliderComponent> view{awakeFilter};
        view.ForEach([this](ECS::Entity aEntity, const Goose::TransformComponent& aTransform, 
            StaticBodyComponent& aStaticBody, const BoxColliderComponent& aCollider)
        { 
            JPH::ShapeRefC shape = CreateShapeOfCollider(aCollider,aTransform);
            JPH::Body* body = CreateStaticBody(aTransform,aStaticBody,shape);
            aStaticBody.bodyID = body->GetID();
            
            body->SetUserData(Wonder::BodyUserData{aStaticBody.contactCallbackFlags});
        
            myBodyIdToEntity.insert({body->GetID(),aEntity});
            myBodiesToAdd.push_back(body->GetID());
        });
    }
    
    {
        ECS::View<Goose::TransformComponent, RigidBodyComponent, SphereColliderComponent> view{awakeFilter};
        view.ForEach([this](ECS::Entity aEntity, const Goose::TransformComponent& aTransform, 
            RigidBodyComponent& aRigidBody, const SphereColliderComponent& aCollider)
        { 
            JPH::ShapeRefC shape = CreateShapeOfCollider(aCollider,aTransform);
            JPH::Body* body = CreateRigidBody(aTransform,aRigidBody,shape);
            aRigidBody.bodyID = body->GetID();
            aRigidBody.currentPhysicsPosition = aTransform.position;
            aRigidBody.currentPhysicsRotation = aTransform.rotation;
            
            body->SetUserData(Wonder::BodyUserData{aRigidBody.contactCallbackFlags});
        
            myBodyIdToEntity.insert({body->GetID(),aEntity});
            myBodiesToAdd.push_back(body->GetID());
        });
    }
    
    JPH::BodyInterface& bodyInterface = myPhysicsSystem.GetBodyInterface();
    
    {
        ECS::View<Goose::TransformComponent, CharacterBodyComponent, SphereColliderComponent> view{awakeFilter};
        view.ForEach([&](ECS::Entity aEntity, const Goose::TransformComponent& aTransform, 
            CharacterBodyComponent& aCharacterBody, const SphereColliderComponent& aCollider)
        { 
            JPH::ShapeRefC shape = CreateShapeOfCollider(aCollider,aTransform);
            CreateAndAssignCharacterController(aTransform,aCharacterBody,shape);
            aCharacterBody.currentPhysicsPosition = aTransform.position;
            aCharacterBody.currentPhysicsRotation = aTransform.rotation;
            bodyInterface.SetUserData(aCharacterBody.bodyID,Wonder::BodyUserData{aCharacterBody.contactCallbackFlags});
        
            myBodyIdToEntity.insert({aCharacterBody.bodyID,aEntity});
        });
    }
    
    
    const auto addState = bodyInterface.AddBodiesPrepare(myBodiesToAdd.data(),static_cast<int>(myBodiesToAdd.size()));
    bodyInterface.AddBodiesFinalize(myBodiesToAdd.data(),static_cast<int>(myBodiesToAdd.size()),
        addState,JPH::EActivation::Activate);
    myBodiesToAdd.clear();
}

void PhysicsWorld::DeregisterDestroyedEntities()
{
    ECS::ViewWithAny<ECS::Destroyed> destroyFilter;
    {
        ECS::View<RigidBodyComponent> view{destroyFilter};
        view.ForEach([this](RigidBodyComponent& aRigidBody)
        { 
            myBodiesToRemove.push_back({aRigidBody.bodyID});
        });
    }
    {
        ECS::View<StaticBodyComponent> view{destroyFilter};
        view.ForEach([this](StaticBodyComponent& aStaticBody)
        { 
            myBodiesToRemove.push_back({aStaticBody.bodyID});
        });
    }
    
    {
        ECS::View<CharacterBodyComponent> view{destroyFilter};
        view.ForEach([this](CharacterBodyComponent& aCharacterBody)
        { 
            myCharacterCollisionSimple.Remove(aCharacterBody.character.get());
            aCharacterBody.character = nullptr;
        });
    }
    
    JPH::BodyInterface& bodyInterface = myPhysicsSystem.GetBodyInterface();
    bodyInterface.RemoveBodies(myBodiesToRemove.data(),static_cast<int>(myBodiesToRemove.size()));
    bodyInterface.DestroyBodies(myBodiesToRemove.data(),static_cast<int>(myBodiesToRemove.size()));
    
    myBodiesToRemove.clear();
}

CallbackFunctionsMap& PhysicsWorld::AccessCallbackFunctions()
{
    return myCallbackFunctions;
}

void PhysicsWorld::AddCallbackFunction(ECS::EntityID aEntityID, Wonder::CollisionCallbackFn aCallback)
{
    auto it = myCallbackFunctions.insert({aEntityID,std::vector{aCallback}});
    
    if (it.second == false)
    {
        it.first->second.push_back(aCallback);
    }
}

void PhysicsWorld::RemoveCallbackFunction(ECS::EntityID aEntityID, Wonder::CollisionCallbackFn aCallback)
{
    auto it = myCallbackFunctions.find(aEntityID);
    
    if (it != myCallbackFunctions.end())
    {
        auto& callbacks = it->second;

        for (uint32_t i = 0; i < callbacks.size(); ++i)
        {
            if (callbacks[i] == aCallback)
            {
                callbacks.erase(callbacks.begin() + i);
            }
        }
    }
}

ECS::EntityID PhysicsWorld::GetEntityIDFromBodyID(const JPH::BodyID aBodyID) const
{
    return myBodyIdToEntity.at(aBodyID).GetID();
}

JPH::ShapeRefC PhysicsWorld::CreateShapeOfCollider(const SphereColliderComponent& aSphereCollider,const Goose::TransformComponent&)
{
    const JPH::SphereShapeSettings settings{ aSphereCollider.radius };
    settings.SetEmbedded();
        
    const JPH::ShapeSettings::ShapeResult result = settings.Create();
        
    if (result.HasError())
    {
        LOG_ERROR("%s","Failed to create sphere collider, reason: %s",result.GetError().c_str());
        return nullptr;
    }
        	
    return result.Get();
}

JPH::ShapeRefC PhysicsWorld::CreateShapeOfCollider(const BoxColliderComponent& aSphereCollider,const Goose::TransformComponent& aTransform)
{
    const JPH::BoxShapeSettings settings(Wonder::GlmToJolt(aSphereCollider.scale * aTransform.scale) * 0.5f);
    settings.SetEmbedded();
        
    const JPH::ShapeSettings::ShapeResult result = settings.Create();
    
    if (result.HasError())
    {
        LOG_ERROR("%s","Failed to create box collider, reason: %s",result.GetError().c_str());
        return nullptr;
    }
        	
    return result.Get();
}

JPH::Body* PhysicsWorld::CreateStaticBody(const Goose::TransformComponent& aTransform,const StaticBodyComponent& aStaticBody,const JPH::ShapeRefC& aShape)
{
    const glm::vec3 position = aTransform.position;

    

    JPH::BodyCreationSettings bodySettings{
        aShape, Wonder::GlmToJolt(position), 
        Wonder::GlmToJolt(aTransform.rotation),
        JPH::EMotionType::Static,
        static_cast<JPH::ObjectLayer>(aStaticBody.layerProperty.layer)
    };
      		
    bodySettings.mIsSensor = false;//aInfo.isTrigger;
    bodySettings.mCollideKinematicVsNonDynamic = true;
   	
    JPH::BodyInterface& bodyInterface = myPhysicsSystem.GetBodyInterface();
    return bodyInterface.CreateBody(bodySettings);
}

JPH::Body* PhysicsWorld::CreateRigidBody(const Goose::TransformComponent& aTransform,const RigidBodyComponent& aRigidBody,
    const JPH::ShapeRefC& aShape)
{
    const glm::vec3 position = aTransform.position;
    
    JPH::BodyCreationSettings bodySettings{
        aShape, Wonder::GlmToJolt(position), 
        Wonder::GlmToJolt(aTransform.rotation),
        aRigidBody.isKinematic ? JPH::EMotionType::Kinematic : JPH::EMotionType::Dynamic,
        static_cast<JPH::ObjectLayer>(aRigidBody.layerProperty.layer)
    };
    
    bodySettings.mOverrideMassProperties = JPH::EOverrideMassProperties::MassAndInertiaProvided;
    bodySettings.mMassPropertiesOverride = JPH::MassProperties{ .mMass = std::max(aRigidBody.mass, 0.01f) };
    bodySettings.mGravityFactor = aRigidBody.hasGravity ? 0.1f : 0.0f;
    bodySettings.mCollideKinematicVsNonDynamic = true;
    bodySettings.mFriction = 5.0f;
    bodySettings.mRestitution = 0.001f;
    //bodySettings.mLinearDamping = 1.0f;
    bodySettings.mAngularDamping = 5.0f;
    
    bodySettings.mIsSensor = false;//aInfo.isTrigger;
    bodySettings.mCollideKinematicVsNonDynamic = true;
   	
    JPH::BodyInterface& bodyInterface = myPhysicsSystem.GetBodyInterface();
    return bodyInterface.CreateBody(bodySettings);
}

void PhysicsWorld::CreateAndAssignCharacterController(const Goose::TransformComponent& aTransform,
    CharacterBodyComponent& aCharacterBody, const JPH::ShapeRefC& aShape)
{
    JPH::CharacterVirtualSettings settings;
    settings.mMaxSlopeAngle  = JPH::DegreesToRadians(45.0f);
    settings.mShape          = aShape;
    settings.mInnerBodyShape = aShape;
    settings.mInnerBodyLayer = static_cast<JPH::ObjectLayer>(aCharacterBody.layerProperty.layer);
    settings.mBackFaceMode   = JPH::EBackFaceMode::CollideWithBackFaces;
    //settings.mShapeOffset    = ToJoltVec3(Tga::Quaternionf::RotateVectorByQuaternion(transform.rotation, info.offset));
    settings.mShapeOffset = {};
    
    aCharacterBody.character = std::make_shared<JPH::CharacterVirtual>(&settings,Wonder::GlmToJolt(aTransform.position),
        Wonder::GlmToJolt(aTransform.rotation),0,&myPhysicsSystem);
    
    aCharacterBody.character->SetCharacterVsCharacterCollision(&myCharacterCollisionSimple);
    aCharacterBody.character->SetListener(&myCharacterCollisionEventHandler);
    
    
    aCharacterBody.bodyID = aCharacterBody.character->GetInnerBodyID();
}

