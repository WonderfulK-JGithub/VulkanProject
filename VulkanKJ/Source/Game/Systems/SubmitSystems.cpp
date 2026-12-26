#include "SubmitSystems.h"

#include <AssetManagement/AssetRegistry.h>
#include <ECS/Entity.h>
#include <ECS/View.hpp>
#include <ECS/Components/Rendering/ModelComponent.h>
#include <Rendering/RenderSubmit.h>
#include <Vulkan/RenderStructs.h>

struct ModelComponent;

void Wonder::SubmitECSModels()
{
    auto& modelRegistry = GetModelRegistry(); 
    auto& materialRegistry = GetMaterialRegistry();
    
    ECS::View<Goose::TransformComponent, ModelComponent> view;
    view.ForEachRegistry([&](const size_t aCount,const ECS::Entity* aEntities, const Goose::TransformComponent* aTransforms, 
        const ModelComponent* aModels)
    {
        for (uint32_t i = 0; i < aCount; ++i)
        {
            const ModelComponent& modelComponent = aModels[i];
            const Goose::TransformComponent& transform = aTransforms[i];
			
            Vulkan::ModelInstance modelInstance;
            modelInstance.transform = transform;
            modelInstance.selected = 0;
			
            if (modelRegistry.AssetExists(modelComponent.modelId) && materialRegistry.AssetExists(modelComponent.materialId))
            {
                const ModelAsset& modelAsset = modelRegistry.AccessAssetFromID(modelComponent.modelId);

                for (uint32_t meshIndex = 0; meshIndex < modelAsset.GetMeshes().size(); ++meshIndex)
                {
                    RenderSubmit::SubmitMesh(modelComponent.materialId,modelAsset.GetMeshes()[meshIndex].id,modelInstance,
                        aEntities[i].GetID());
                }
            }
        }
    });
}
