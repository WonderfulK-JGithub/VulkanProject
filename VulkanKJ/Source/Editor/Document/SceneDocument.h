#pragma once
#include <AssetManagement/SceneAsset.h>
#include <ECS/ECSInstance.h>
#include <Input/CameraController.h>
#include <Rendering/SceneRenderer.h>

#include "DocumentBase.h"
#include "Util/EditorViewport.h"
#include "Util/LineGrid.h"
#include "Util/ObjectSelection.h"
#include "Util/TransformGizmo.h"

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
        
        void CommandRemoveSceneObject(SceneObjectId aSceneObjectId);
        void CommandReAddSceneObject(SceneObjectId aSceneObjectId);
        void CommandUpdateSceneObject(const SceneObject& aSceneObject);
        void CommandObjectSwapGroup(SceneGroupId aNewGroupId,SceneObjectId aObjectId);
        
        void CommandRemoveSceneGroup(SceneGroupId aSceneGroupId);
        void CommandReAddSceneGroup(SceneGroupId aSceneGroupId);

    protected:
        std::shared_ptr<Command> MakeAddRemoveObjectCommand(SceneObjectId aSceneObjectId,bool wasAdded);
        std::shared_ptr<Command> MakeUpdateObjectCommand(const SceneObject& aBefore,const SceneObject& aAfter);
        std::shared_ptr<Command> MakeObjectSwapGroupCommand(SceneGroupId aBefore,SceneGroupId aAfter,SceneObjectId aSceneObjectId);
        std::shared_ptr<Command> MakeAddRemoveGroupCommand(SceneGroupId aSceneGroupId,bool wasAdded);
        
        void AddObject(SceneObject aSceneObject,SceneGroupId aGroupId);
        void RemoveObject(SceneObjectId aSceneObjectId,bool aParentGroupIsBeingDeleted = false);
        void SetOrAddObjectEntity(const SceneObject& aSceneObject);
        
        void RemoveGroup(SceneGroupId aGroupId);
        
        void GenerateSubDocks() override;
        
        void DisplayNameEdit();
        void DisplayTRSEdit();
        
        void DisplayHierarchy();
        void DisplayHierarchyGroup(SceneGroupId aGroupId);
        bool DisplayHierarchyObject(SceneObjectId aObjectId);
        
        void HierarchyDropTarget(SceneGroup& aGroup);
        void DisplayGroupClickPopup(SceneGroupId aGroupId);
        
        void PickingCheck();
        
        void PrepareRenderInfo();

        SceneRenderer::SceneObjectInfo mySceneObjectInfo;
        EditorViewport myEditorViewport;
        
        CameraController myCameraController;
        Wonder::TransformGizmo myGizmo;
        LineGrid myLineGrid;
        
        ObjectSelection myObjectSelection;
        SceneGroupId mySelectedGroup;
        
        ECS::ECSInstance myEcs;
        SceneAsset myEditScene;
        SceneAsset myReferenceScene;
        std::unordered_map<SceneObjectId,SceneObject> myRemovedObjects;
        std::unordered_map<SceneGroupId,SceneGroup> myRemovedGroups;
        std::unordered_map<SceneObjectId,SceneGroupId> myObjectToGroup;
        
        ImGuiWindowFlags myWindowFlags{};
        SceneId mySceneId{};
        
        glm::ivec2 myDragSelectStart;
        ImVec2 myDragSelectScreenStart;
        bool myIsDragSelecting{};
        bool myPickedObjectThisFrame{};
        bool myAnyHierarchyGroupHovered{};
        bool myAnyHierarchyObjectHovered{};
        bool myClearSelectionOnClick{};
        bool myDeselectIfSelected{};
    };
}


