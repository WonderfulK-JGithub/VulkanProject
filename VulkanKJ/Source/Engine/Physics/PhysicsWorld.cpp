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
    physicsSystem.Init(cMaxBodies, cNumBodyMutexes, cMaxBodyPairs, cMaxContactConstraints, broadPhaseLayerInterface, 
        objectVsBroadPhaseLayerFilter, objectLayerPairFilter);
    //localPhysicsSystem.SetContactListener(&myCollisionEventHandler);
    physicsSystem.SetPhysicsSettings(settings);
    physicsSystem.SetGravity(JPH::Vec3(0.0f, -9.81f, 0.0f));
        	
    allocatorImpl = std::make_shared<JPH::TempAllocatorImpl>(10 * 1024 * 1024);
    jobSystem = std::make_shared<JPH::JobSystemThreadPool>(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, std::thread::hardware_concurrency() - 1);
}

void PhysicsWorld::ShutDown()
{
    DeregisterAllPhysicsEntities();
   	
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
    constexpr int steps = 1;
    physicsSystem.Update(aDeltaTime, steps, allocatorImpl.get(), jobSystem.get());
}

void PhysicsWorld::PostSimulate()
{
    JPH::BodyInterface& bodyInterface = physicsSystem.GetBodyInterface();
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

void PhysicsWorld::Interpolate(const float aAlpha)
{
    ECS::View<Goose::TransformComponent, RigidBodyComponent> view{};
    view.ForEach([&](Goose::TransformComponent& aTransform, const RigidBodyComponent& aRigidBody)
    { 
        
        aTransform.position = Wonder::Lerp(aRigidBody.previousPhysicsPosition,aRigidBody.currentPhysicsPosition,aAlpha);
        aTransform.rotation = glm::slerp(aRigidBody.previousPhysicsRotation, aRigidBody.currentPhysicsRotation,aAlpha);
    });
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
        
            bodyIdToEntity.insert({body->GetID(),aEntity});
            bodiesToAdd.push_back(body->GetID());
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
        
            bodyIdToEntity.insert({body->GetID(),aEntity});
            bodiesToAdd.push_back(body->GetID());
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
        
            bodyIdToEntity.insert({body->GetID(),aEntity});
            bodiesToAdd.push_back(body->GetID());
        });
    }
    
    JPH::BodyInterface& bodyInterface = physicsSystem.GetBodyInterface();
    const auto addState = bodyInterface.AddBodiesPrepare(bodiesToAdd.data(),static_cast<int>(bodiesToAdd.size()));
    bodyInterface.AddBodiesFinalize(bodiesToAdd.data(),static_cast<int>(bodiesToAdd.size()),
        addState,JPH::EActivation::Activate);
    bodiesToAdd.clear();
}

void PhysicsWorld::DeregisterDestroyedEntities()
{
    ECS::ViewWithAny<ECS::Destroyed> destroyFilter;
    {
        ECS::View<RigidBodyComponent> view{destroyFilter};
        view.ForEach([this](RigidBodyComponent& aRigidBody)
        { 
             bodiesToRemove.push_back({aRigidBody.bodyID});
        });
    }
    {
        ECS::View<StaticBodyComponent> view{destroyFilter};
        view.ForEach([this](StaticBodyComponent& aStaticBody)
        { 
            bodiesToRemove.push_back({aStaticBody.bodyID});
        });
    }
    JPH::BodyInterface& bodyInterface = physicsSystem.GetBodyInterface();
    bodyInterface.RemoveBodies(bodiesToRemove.data(),static_cast<int>(bodiesToRemove.size()));
    bodyInterface.DestroyBodies(bodiesToRemove.data(),static_cast<int>(bodiesToRemove.size()));
    
    bodiesToRemove.clear();
    bodyIdToEntity.clear();
}

void PhysicsWorld::DeregisterAllPhysicsEntities()
{
    {
        ECS::View<RigidBodyComponent> view{};
        view.ForEach([this](RigidBodyComponent& aRigidBody)
        { 
             bodiesToRemove.push_back({aRigidBody.bodyID});
        });
    }
    {
        ECS::View<StaticBodyComponent> view{};
        view.ForEach([this](StaticBodyComponent& aStaticBody)
        { 
            bodiesToRemove.push_back({aStaticBody.bodyID});
        });
    }
    JPH::BodyInterface& bodyInterface = physicsSystem.GetBodyInterface();
    bodyInterface.RemoveBodies(bodiesToRemove.data(),static_cast<int>(bodiesToRemove.size()));
    bodyInterface.DestroyBodies(bodiesToRemove.data(),static_cast<int>(bodiesToRemove.size()));
    
    bodiesToRemove.clear();
    bodyIdToEntity.clear();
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
   	
    JPH::BodyInterface& bodyInterface = physicsSystem.GetBodyInterface();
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
        //static_cast<JPH::ObjectLayer>(aEntity.GetLayer()),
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
   	
    JPH::BodyInterface& bodyInterface = physicsSystem.GetBodyInterface();
    return bodyInterface.CreateBody(bodySettings);
}

