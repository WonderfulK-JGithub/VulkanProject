#pragma once
#include <ECS/Defines.h>

namespace SceneRenderer
{
    struct LightSettings;
    struct SceneObjectInfo;
}

namespace Wonder
{
    class ObjectSelection;
    void DisplayLightSettingsEdit(SceneRenderer::LightSettings& aLightSettings);
    
    void AddECSObjectInfo(SceneRenderer::SceneObjectInfo& aObjectInfo,const ObjectSelection& aObjectSelection,bool aIsSceneDocument);

    namespace Internal
    {
        void AddECSModels();
        void AddECSPointLights();
        void AddECSColliders();
    }
}
