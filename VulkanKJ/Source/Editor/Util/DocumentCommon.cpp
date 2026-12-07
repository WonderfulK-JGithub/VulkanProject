#include "DocumentCommon.h"

#include <ECS/View.hpp>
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

void Wonder::AddECSObjectInfo(SceneRenderer::SceneObjectInfo& aObjectInfo,const ObjectSelection& aObjectSelection)
{
    localCurrentObjectSelection = &aObjectSelection;
    localCurrentSceneObjectInfo = &aObjectInfo;
    
    Internal::AddECSModels();
    Internal::AddECSPointLights();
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
            
            if (localCurrentObjectSelection->Contains({.headEntityId = entityRecord.headEntity,.prefabObjectId = aEntities[i].GetPrefabObjectId()}))
            {
                modelInstance.selected = 1;
            }
            else
            {
                modelInstance.selected = 0;
            }
			
            if (GetModelRegistry().AssetExists(modelComponent.modelId) && GetMaterialRegistry().AssetExists(modelComponent.materialId))
            {
                const ModelAsset& modelAsset = GetModelRegistry().AccessAssetFromID(modelComponent.modelId);

                for (uint32_t meshIndex = 0; meshIndex < modelAsset.GetMeshes().size(); ++meshIndex)
                {
                    localCurrentSceneObjectInfo->instances.AddInstance(modelComponent.materialId,modelAsset.GetMeshes()[meshIndex].id,modelInstance,
                        aEntities[i].GetID());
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
