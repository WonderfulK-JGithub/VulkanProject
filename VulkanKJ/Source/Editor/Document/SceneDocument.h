#pragma once
#include <AssetManagement/SceneAsset.h>

#include "DocumentBase.h"

namespace Wonder
{
    class SceneDocument final : public DocumentBase
    {
        enum class PanelNames
        {
            Viewport,
            Hierarchy,
            Properties,
            Count,
        };
        
    public:
        void Init(const Filepath& aFilePath) override;
        void Update(float aDeltaTime) override;
        void Close() override;
        void Save() override;

    protected:
        void GenerateSubDocks() override;
        
        void DisplayHierarchy();
        void DisplayHierarchyGroup(SceneGroupId aGroupId);
        void DisplayHierarchyObject(SceneObjectId aObjectId);

        SceneAsset myEditScene;
        SceneAsset myReferenceScene;
        
        ImGuiWindowFlags myWindowFlags{};
        SceneId mySceneId{};
        
        bool myAnyHierarchyElementHovered{};
    };
}


