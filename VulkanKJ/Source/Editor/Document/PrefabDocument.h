#pragma once
#include <AssetManagement/PrefabAsset.h>
#include <ECS/ECSInstance.h>
#include <ECS/Entity.h>
#include <Input/CameraController.h>
#include <Rendering/SceneRenderer.h>

#include "DocumentBase.h"
#include "Util/EditorViewport.h"
#include "Util/LineGrid.h"
#include "Util/ObjectSelection.h"
#include "Util/TransformGizmo.h"

namespace Wonder
{
    struct PrefabAssetUpdateEvent;

    class PrefabDocument final : public DocumentBase
    {
        enum class PanelNames
        {
            Hierarchy,
            Viewport,
            Properties,
            LightSettings,
            Count,
        };
        
    public:
        void Init(const Filepath& aFilePath) override;
        void Update(float aDeltaTime) override;
        void Close() override;
        void Save() override;

        void CommandUpdatePrefab(const PrefabAsset& aPrefabAsset);
        
        void OnPrefabAssetUpdate(PrefabAssetUpdateEvent aEvent);
    private:
        void MakeUpdateCommand();
        
        void GenerateSubDocks() override;
        
        void DisplayHierarchy();
        bool DisplayHierarchyObject(PrefabObjectId aPrefabObjectId);
        void HierarchyDropTarget(PrefabObjectId aPrefabObjectId);
        
        void DisplayNameEdit();
        void DisplayTRSEdit();
        void DisplayComponents();
        void DisplayAddComponent();
        
        void DisplayGizmoEdit();
        
        void RecreatePrefab() const;
        void PrepareRenderInfo();
        
        void PickingCheck();
        
        bool SelectionContainsHeadObject() const;
        
        void DuplicateSelectedObjects();
        
        SceneRenderer::SceneObjectInfo mySceneObjectInfo;
        EditorViewport myEditorViewport;
        
        CameraController myCameraController;
        Wonder::TransformGizmo myGizmo;
        LineGrid myLineGrid;
        
        ECS::ECSInstance myEcs;
        PrefabAsset myReferencePrefab;
        PrefabAsset myEditPrefab;
        
        std::vector<ComponentData> myDisplayedComponents;
        
        ObjectSelection myObjectSelection;
        PrefabId myId;
        
        glm::ivec2 myDragSelectStart;
        ImVec2 myDragSelectScreenStart;
        bool myIsDragSelecting{};
        bool myPickedObjectThisFrame{};
        
        bool myAnyHierarchyObjectHovered{};
        bool myClearSelectionOnClick{};
        bool myRemoveOnSelectIfSelected{};
        
        ECS::EntityID myPrefabHeadEntityId{123};
        
        ImGuiWindowFlags myWindowFlags{};
    
    };
}


