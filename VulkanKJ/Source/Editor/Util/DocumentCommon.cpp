#include "DocumentCommon.h"

#include <ECS/View.hpp>
#include <ECS/Components/Physics/BoxColliderComponent.h>
#include <ECS/Components/Physics/SphereColliderComponent.h>
#include <ECS/Components/Rendering/ModelComponent.h>
#include <ECS/Components/Rendering/PointLightComponent.h>
#include <Math/Conversions.h>
#include <Rendering/SceneRenderer.h>
#include <Util/DebugUtilities.h>
#include <Util/ImGuiUtil.h>

#include "ObjectSelection.h"

namespace Wonder
{
    static const ObjectSelection* localCurrentObjectSelection;
    static SceneRenderer::SceneObjectInfo* localCurrentSceneObjectInfo;
    static bool localIsSceneDocument{};
}

void Wonder::DisplayLightSettingsEdit(SceneRenderer::LightSettings& aLightSettings)
{
    constexpr float offset = 120.f;
    
    ImGui::TextUnformatted("Directional Light");
    ImGui::Indent(20.f);
    ImGui::TextUnformatted("Direction");
    ImGui::SameLine(offset);
    ImGuiUtil::DisplayDragFloat3("##DirectionalDirection",&aLightSettings.directionalLightDirection.x);
    ImGui::TextUnformatted("Color");
    ImGui::SameLine(offset);
    ImGuiUtil::DisplayColor3("##DirectionalColor",&aLightSettings.directionalLightColor.r);
    ImGui::Unindent(20.f);
    
    ImGui::TextUnformatted("Skybox");
    ImGuiUtil::DisplayMaterialReferenceEdit(aLightSettings.skyboxMaterial);
}

void Wonder::AddECSObjectInfo(SceneRenderer::SceneObjectInfo& aObjectInfo,const ObjectSelection& aObjectSelection,bool aIsSceneDocument)
{
    localCurrentObjectSelection = &aObjectSelection;
    localCurrentSceneObjectInfo = &aObjectInfo;
    localIsSceneDocument = aIsSceneDocument;
    
    Internal::AddECSModels();
    Internal::AddECSPointLights();
    Internal::AddECSColliders();
}

void Wonder::Internal::AddECSModels()
{
    ECS::View<Goose::TransformComponent, ModelComponent> view;
    view.ForEachRegistry([&](const size_t aCount,const ECS::Entity* aEntities, const Goose::TransformComponent* aTransforms, 
        const ModelComponent* aModels)
    {
        for (uint32_t i = 0; i < aCount; ++i)
        {
            ECS::Entity entity = aEntities[i];
            const ECS::EntityRecord& entityRecord = ECS::GetEntityRecord(entity.GetID());
            
            const ModelComponent& modelComponent = aModels[i];
            const Goose::TransformComponent& transform = aTransforms[i];
			
            Vulkan::ModelInstance modelInstance;
            modelInstance.transform = transform;
            modelInstance.selected = 0;
            
            if (localIsSceneDocument)
            {
                if (localCurrentObjectSelection->Contains({.headEntityId = entityRecord.rootEntity,.prefabObjectId = NULL_PREFAB_OBJECT}))
                {
                    modelInstance.selected = 1;
                }
            }
            else
            {
                if (localCurrentObjectSelection->Contains({.headEntityId = entityRecord.headEntity,.prefabObjectId = aEntities[i].GetPrefabObjectId()}))
                {
                    modelInstance.selected = 1;
                }
            }
            
            ECS::Entity selectableEntity = localIsSceneDocument ? entityRecord.rootEntity: aEntities[i].GetID();
			
            if (GetModelRegistry().AssetExists(modelComponent.modelId) && GetMaterialRegistry().AssetExists(modelComponent.materialId))
            {
                const ModelAsset& modelAsset = GetModelRegistry().AccessAssetFromID(modelComponent.modelId);

                for (uint32_t meshIndex = 0; meshIndex < modelAsset.GetMeshes().size(); ++meshIndex)
                {
                    localCurrentSceneObjectInfo->instances.AddInstance(modelComponent.materialId,modelAsset.GetMeshes()[meshIndex].id,modelInstance,
                        selectableEntity.GetID());
                }
            }
        }
    });
}

void Wonder::Internal::AddECSPointLights()
{
    ECS::View<Goose::TransformComponent, PointLightComponent> view;
    view.ForEachRegistry([&](const size_t aCount, [[maybe_unused]] const ECS::Entity* aEntities, const Goose::TransformComponent* aTransforms, 
        const PointLightComponent* aPointLights)
    {
        for (uint32_t i = 0; i < aCount; ++i)
        {
            const PointLightComponent& pointLightComponent = aPointLights[i];
            const Goose::TransformComponent& transform = aTransforms[i];
			
            Vulkan::PointLightInstance pointLightInstance{};
            pointLightInstance.pointLightColor = pointLightComponent.lightColor.color;
            pointLightInstance.pointLightPosition = transform.position;
            pointLightInstance.pointLightRange = pointLightComponent.range;
            pointLightInstance.pointLightIntensity = pointLightComponent.intensity;
            
            localCurrentSceneObjectInfo->pointLights.push_back(pointLightInstance);
            
            DebugUtilities::AddSphereLines(localCurrentSceneObjectInfo->linePoints,transform.position,
                pointLightComponent.range,pointLightComponent.lightColor.GetWithAlpha());
        }
    });
}

void Wonder::Internal::AddECSColliders()
{
    {
        ECS::View<Goose::TransformComponent, SphereColliderComponent> view;
        view.ForEachRegistry([&](const size_t aCount, [[maybe_unused]] const ECS::Entity* aEntities, const Goose::TransformComponent* aTransforms, 
            const SphereColliderComponent* aSphereColliders)
        {
            for (uint32_t i = 0; i < aCount; ++i)
            {
                const SphereColliderComponent& sphereCollider = aSphereColliders[i];
                const Goose::TransformComponent& transform = aTransforms[i];
            
                DebugUtilities::AddSphereLines(localCurrentSceneObjectInfo->linePoints,transform.position + transform.rotation * sphereCollider.offset,
                    sphereCollider.radius,glm::vec4{1.f,1.f,1.f,1.f});
            }
        });
    }
    
    {
        ECS::View<Goose::TransformComponent, BoxColliderComponent> view;
        view.ForEachRegistry([&](const size_t aCount, [[maybe_unused]] const ECS::Entity* aEntities, const Goose::TransformComponent* aTransforms, 
            const BoxColliderComponent* aBoxColliders)
        {
            for (uint32_t i = 0; i < aCount; ++i)
            {
                const BoxColliderComponent& boxCollider = aBoxColliders[i];
                const Goose::TransformComponent& transform = aTransforms[i];
            
                DebugUtilities::AddBoxLines(localCurrentSceneObjectInfo->linePoints,transform.position + transform.rotation * boxCollider.offset,
                    transform.rotation,boxCollider.scale * transform.scale,glm::vec4{1.f,1.f,1.f,1.f});
            }
        });
    }
}
