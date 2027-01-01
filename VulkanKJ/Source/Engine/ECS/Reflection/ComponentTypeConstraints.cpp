#include "ComponentTypeConstraints.h"

#include "ComponentData.h"
#include "ComponentType.h"
#include "ECS/Components/Physics/CharacterBodyComponent.h"
#include "ECS/Components/Physics/RigidBodyComponent.h"
#include "ECS/Components/Physics/StaticBodyComponent.h"

namespace Wonder
{
    static std::vector<std::unordered_set<const ComponentTypeBase*>> localInvalidCombinations;
}

void Wonder::DefineComponentTypeConstraints()
{
    localInvalidCombinations.push_back(
    {
        GetComponentType<StaticBodyComponent>(),
        GetComponentType<RigidBodyComponent>(),
        GetComponentType<CharacterBodyComponent>()
    });
}

bool Wonder::IsAddingComponentAllowed(const std::vector<ComponentData>& aCurrentComponents, const ComponentTypeBase* aTypeToAdd)
{
    for (auto& componentData : aCurrentComponents)
    {
        if (componentData.GetType() == aTypeToAdd)
        {
            LOG_WARNING("Cant add component %s beacause it already exists",aTypeToAdd->GetName());
            return false;
        }
    }
    
    for (auto& combination : localInvalidCombinations)
    {
        if (combination.contains(aTypeToAdd))
        {
            for (auto& componentData : aCurrentComponents)
            {
                if (combination.contains(componentData.GetType()))
                {
                    LOG_WARNING("Cant add component %s because %s is already added",
                        aTypeToAdd->GetName(),
                        componentData.GetType()->GetName());
                    return false;
                }
            }
        }
    }
    
    
    return true;
}
