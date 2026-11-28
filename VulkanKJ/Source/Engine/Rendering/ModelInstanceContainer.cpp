#include "ModelInstanceContainer.h"

void Wonder::ModelInstanceContainer::AddInstance(const MaterialId aMaterialId, const uint16_t aMeshIndex, 
    const VkInit::ModelInstance& aInstance,ECS::EntityID aEntityID)
{
    BatchId batchId = {GetMaterialRegistry().GetIndexFromID(aMaterialId),aMeshIndex};
    
    auto* instanceVector = myInstances.find(batchId);
    
    if (instanceVector == nullptr)
    {
        myInstances.insert_or_assign(batchId,{.instances = std::vector<VkInit::ModelInstance>{aInstance},
            .entities = std::vector<ECS::EntityID>{aEntityID}});
    }
    else
    {
        instanceVector->instances.push_back(aInstance);
        instanceVector->entities.push_back(aEntityID);
    }
}

void Wonder::ModelInstanceContainer::ClearInstances()
{
    for (uint32_t i = 0; i < myInstances.size(); ++i)
    {
        myInstances.data()[i].instances.clear();
        myInstances.data()[i].entities.clear();
    }
}

const Goose::MappedVector<Wonder::BatchId, Wonder::BatchGroup>& Wonder::ModelInstanceContainer::GetInstances() const
{
    return myInstances;
}

void Wonder::ModelInstanceContainer::Reset()
{
    myInstances.clear();
}
