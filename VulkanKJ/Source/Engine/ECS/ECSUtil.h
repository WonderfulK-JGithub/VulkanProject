#pragma once
#include "View.hpp"

template<typename T>
void RemoveAllComponents()
{
    ECS::View<T> view;
    view.ForEachRegistry([&](size_t aCount,ECS::Entity* aEntities,T*)
    {
        for (uint32_t i = 0; i < aCount; ++i)
        {
            aEntities[i].RemoveComponentFast<T>();
        } 
    });
}
