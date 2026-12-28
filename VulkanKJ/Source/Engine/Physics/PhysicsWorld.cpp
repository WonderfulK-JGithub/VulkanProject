#include "PhysicsWorld.h"

#include "ECS/View.hpp"
#include "ECS/Components/Physics/SphereColliderComponent.h"
#include "ECS/Components/Physics/StaticBodyComponent.h"
#include "Layers/BroadPhaseLayerInterface.h"
#include "Layers/ObjectLayerPairFilter.h"
#include "Layers/ObjectVsBroadPhaseFilter.h"
#include "Jolt/Physics/PhysicsSystem.h"
#include "Jolt/Core/Factory.h"
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Math/Vec3.h>

#include "PhysicsCommon.h"
#include "Jolt/Physics/Body/BodyCreationSettings.h"
#include "Jolt/Physics/Collision/Shape/SphereShape.h"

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

namespace PhysicsWorld
{
    struct PhysicsWorldInfo
    {
        Wonder::BroadPhaseLayerInterface broadPhaseLayerInterface;
        Wonder::ObjectVsBroadPhaseFilter objectVsBroadPhaseLayerFilter;
        Wonder::ObjectLayerPairFilter objectLayerPairFilter;

        JPH::PhysicsSystem physicsSystem;
        
        std::shared_ptr<JPH::TempAllocatorImpl> allocatorImpl;
        std::shared_ptr<JPH::JobSystemThreadPool> jobSystem;
        
        std::unordered_map<JPH::BodyID,ECS::Entity> bodyIdToEntity;
    };
    
    static std::unique_ptr<PhysicsWorldInfo> localInfo{};
}

void PhysicsWorld::Initialize()
{
    localInfo = std::make_unique<PhysicsWorldInfo>();
    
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
    localInfo->physicsSystem.Init(cMaxBodies, cNumBodyMutexes, cMaxBodyPairs, cMaxContactConstraints, localInfo->broadPhaseLayerInterface, 
        localInfo->objectVsBroadPhaseLayerFilter, localInfo->objectLayerPairFilter);
    //localPhysicsSystem.SetContactListener(&myCollisionEventHandler);
    localInfo->physicsSystem.SetPhysicsSettings(settings);
    localInfo->physicsSystem.SetGravity(JPH::Vec3(0.0f, -9.81f, 0.0f));
        	
    localInfo->allocatorImpl = std::make_shared<JPH::TempAllocatorImpl>(10 * 1024 * 1024);
    localInfo->jobSystem = std::make_shared<JPH::JobSystemThreadPool>(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, std::thread::hardware_concurrency() - 1);
}

void PhysicsWorld::RegisterNewPhysicsEntities()
{
    ECS::View<Goose::TransformComponent, StaticBodyComponent, SphereColliderComponent> view{};
    view.ForEach([](ECS::Entity aEntity, const Goose::TransformComponent& aTransform, 
        StaticBodyComponent& aStaticBody, const SphereColliderComponent& aCollider)
    { 
        JPH::ShapeRefC shape = Internal::CreateShapeOfCollider(aCollider);
        JPH::Body* body = Internal::CreateStaticBody(aTransform,shape);
        aStaticBody.bodyID = body->GetID();
        
        localInfo->bodyIdToEntity.insert({body->GetID(),aEntity});
    });

    
}

JPH::ShapeRefC PhysicsWorld::Internal::CreateShapeOfCollider(const SphereColliderComponent& aSphereCollider)
{
    const JPH::SphereShapeSettings settings{ aSphereCollider.radius };
    settings.SetEmbedded();
        
    const JPH::ShapeSettings::ShapeResult result = settings.Create();
        
    if (result.HasError())
    {
        LOG_ERROR("%s","Failed to create sphere collider for static entity");
        return nullptr;
    }
        	
    return result.Get();
}

JPH::Body* PhysicsWorld::Internal::CreateStaticBody(const Goose::TransformComponent& aTransform,const JPH::ShapeRefC& aShape)
{
    const glm::vec3 position = aTransform.position;

    JPH::BodyInterface& bodyInterface = localInfo->physicsSystem.GetBodyInterface();

    JPH::BodyCreationSettings bodySettings{
        aShape, Wonder::GlmToJolt(position), 
        Wonder::GlmToJolt(aTransform.rotation),
        JPH::EMotionType::Static,
        //static_cast<JPH::ObjectLayer>(aEntity.GetLayer()),
        Wonder::Layers::NON_MOVING
    };
      		
    bodySettings.mIsSensor = false;//aInfo.isTrigger;
    bodySettings.mCollideKinematicVsNonDynamic = true;
   	
    return bodyInterface.CreateBody(bodySettings);
}
