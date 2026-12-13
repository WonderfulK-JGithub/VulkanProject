#pragma once
#include <vector>
#include "Shaders/ShaderReflection.h"
#include "Util/Container/FixedString.h"

namespace Wonder
{
    struct PushConstantProperty
    {
        PushConstantProperty() = default;
        
        template<typename T>
        PushConstantProperty(Goose::String32 aName,ShaderReflection::PushConstantType aType,const T& aData)
        {
            name = aName;
            info.type = aType;
            SetData(aData);
        }
        
        template<typename T>
        void SetData(const T& aData)
        {
            std::copy_n(reinterpret_cast<const char*>(&aData),sizeof(aData),info.data.data());
        }
        
        template<typename T>
        T& AccessData()
        {
            return *reinterpret_cast<T*>(info.data.data());
        }
        
        template<typename T>
        const T& GetData() const
        {
            return *reinterpret_cast<const T*>(info.data.data());
        }
        
        
        
        ShaderReflection::PushConstantInfo info;
        Goose::String32 name;
    };
    
    void AssignPushConstantData(const std::vector<PushConstantProperty>& aPushConstantProperties,std::vector<char>& aOutPushConstantData);
    
    void AdjustPushConstantsToReflection(Goose::MappedVector<std::string,ShaderReflection::PushConstantInfo>& aReflection,
        std::vector<PushConstantProperty>& aOutPushConstants);
}
