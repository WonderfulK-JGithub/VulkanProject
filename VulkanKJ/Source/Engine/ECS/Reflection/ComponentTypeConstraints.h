#pragma once
#include <unordered_set>
#include <vector>

namespace Wonder
{
    class ComponentData;
    class ComponentTypeBase;
    void DefineComponentTypeConstraints();
    
    bool IsAddingComponentAllowed(const std::vector<ComponentData>& aCurrentComponents,const ComponentTypeBase* aTypeToAdd);
}
