#pragma once
#include <Jolt/Jolt.h>

#include "ECS/Components/Physics/SphereColliderComponent.h"
#include "Jolt/Physics/Collision/Shape/Shape.h"

#include "Jolt/Physics/PhysicsSystem.h"
#include "Jolt/Core/Factory.h"
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Math/Vec3.h>
#include <Jolt/Physics/Character/CharacterVirtual.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>

#include "Layers/BroadPhaseLayerInterface.h"
#include "Layers/ObjectLayerPairFilter.h"
#include "Layers/ObjectVsBroadPhaseFilter.h"

#include "ECS/Components/Physics/BoxColliderComponent.h"
#include "ECS/Components/Physics/CharacterBodyComponent.h"
#include "ECS/Components/Physics/RigidBodyComponent.h"

struct StaticBodyComponent;
struct RigidBodyComponent;
struct BoxColliderComponent;

class PhysicsWorld
{
public:
    void Initialize();
    void ShutDown();
    
    static PhysicsWorld& GetInstance();
    
    void Simulate(float aDeltaTime);
    void PostSimulate();
    void Interpolate(float aAlpha);
    
    void RegisterNewPhysicsEntities();
    void DeregisterDestroyedEntities();
    
    static constexpr glm::vec3 GRAVITY_FORCE = glm::vec3(0.0f, -9.81f, 0.0f);
    
private:
    JPH::ShapeRefC CreateShapeOfCollider(const SphereColliderComponent& aSphereCollider,const Goose::TransformComponent& aTransform);
    JPH::ShapeRefC CreateShapeOfCollider(const BoxColliderComponent& aSphereCollider,const Goose::TransformComponent& aTransform);
    JPH::Body* CreateStaticBody(const Goose::TransformComponent& aTransform,const StaticBodyComponent& aStaticBody,const JPH::ShapeRefC& aShape);
    JPH::Body* CreateRigidBody(const Goose::TransformComponent& aTransform,const RigidBodyComponent& aRigidBody,const JPH::ShapeRefC& aShape);
    
    void CreateAndAssignCharacterController(const Goose::TransformComponent& aTransform,
        CharacterBodyComponent& aCharacterBody,const JPH::ShapeRefC& aShape);
    
    Wonder::BroadPhaseLayerInterface myBroadPhaseLayerInterface;
    Wonder::ObjectVsBroadPhaseFilter myObjectVsBroadPhaseLayerFilter;
    Wonder::ObjectLayerPairFilter myObjectLayerPairFilter;
    JPH::CharacterVsCharacterCollisionSimple myCharacterCollisionSimple;

    JPH::PhysicsSystem myPhysicsSystem;
        
    std::shared_ptr<JPH::TempAllocatorImpl> myAllocatorImpl;
    std::shared_ptr<JPH::JobSystemThreadPool> myJobSystem;
        
    std::unordered_map<JPH::BodyID,ECS::Entity> myBodyIdToEntity;
        
    std::vector<JPH::BodyID> myBodiesToAdd;
    std::vector<JPH::BodyID> myBodiesToRemove;
    
    
};
