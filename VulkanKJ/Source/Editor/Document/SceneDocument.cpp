#include "SceneDocument.h"

#include <Engine.h>
#include <imgui_internal.h>
#include <ProjectRunControls.h>
#include <AssetManagement/AssetRegistry.h>
#include <Command/GenericCommands/IdCommand.h>
#include <Command/GenericCommands/MultiCommand.h>
#include <Command/GenericCommands/UpdateCommand.hpp>
#include <ECS/ECSLoading.h>
#include <ECS/Entity.h>
#include <IconFontHeaders/IconsLucide.h>
#include <ID/IdFunctions.h>
#include <Input/KeyboardInput.h>
#include <Input/MouseInput.h>
#include <Math/Conversions.h>
#include <Math/MathConstants.h>
#include <Math/VectorUtil.h>
#include <Util/ImGuiUtil.h>

#include "EditorGlobals.h"
#include "Util/DocumentCommon.h"

constexpr const char* SCENE_OBJECT_PAYLOAD_TYPE = "SceneObject";
constexpr const char* SCENE_GROUP_PAYLOAD_TYPE = "SceneGroup";

void Wonder::SceneDocument::Init(const Filepath& aFilePath)
{
    const std::string fileName = aFilePath.filename().replace_extension().string();
    
    myImGuiName = Tga::StringRegistry::RegisterOrGetString(fileName);
    
    myPanelNames.resize(static_cast<uint32_t>(PanelNames::Count));
    myPanelInfos.resize(myPanelNames.size());
    
    myPanelNames[static_cast<uint32_t>(PanelNames::Viewport)] = "Viewport##Document" + fileName;
    myPanelNames[static_cast<uint32_t>(PanelNames::Hierarchy)] = "Hierarchy##Document" + fileName;
    myPanelNames[static_cast<uint32_t>(PanelNames::Properties)] = "Properties##Document" + fileName;
    
    myWindowFlags = ImGuiWindowFlags_NoMove;
    
    mySceneId = GetSceneRegistry().GetIDFromName(myImGuiName.GetString());
    
    GetSceneRegistry().AccessAssetFromID(mySceneId).LoadAllGroups();
    myEditScene = GetSceneRegistry().AccessAssetFromID(mySceneId);
    myReferenceScene = myEditScene;
    
    SceneRenderer::CreateSceneObjectInfo(mySceneObjectInfo);
    mySceneObjectInfo.lightSettings.skyboxMaterial = TEST_CUBEMAP_MATERIAL;
    
    myCameraController.SetPosition(glm::vec3(0.0f, 1.0f, -5.0f));
    
    ECS::ECSScope ecsScope{&myEcs};
    ECS::LoadSceneToECS(myEditScene);

    auto& groups = myEditScene.GetSceneGroups();
    for (uint32_t i = 0; i < groups.size(); ++i)
    {
        auto& group = groups.data()[i];
        for (uint32_t j = 0; j < group.attachedObjects.size(); ++j)
        {
            myObjectToGroup.insert({group.attachedObjects[j],group.id});
        }
    }
}

void Wonder::SceneDocument::Update([[maybe_unused]] float aDeltaTime)
{
    BaseUpdate();
    
    if (myWasVisibleLastFrame == false)
    {
        return;
    }
    
    ECS::ECSScope ecsScope{&myEcs};
    
    myClearSelectionOnClick = (ImGui::GetIO().KeyCtrl || ImGui::GetIO().KeyShift) == false;
    myDeselectIfSelected = ImGui::GetIO().KeyCtrl;
    PickingCheck();
    
    myCameraController.Update(myPanelInfos[static_cast<uint32_t>(PanelNames::Viewport)] & PanelFlag_Hovered);
    myLineGrid.MakeLines(glm::xyz(myCameraController.GetTransform()[3]),10);
	
    ImGui::Begin(myPanelNames[static_cast<uint32_t>(PanelNames::Viewport)].c_str(),nullptr,myWindowFlags);
    SetPanelInfo(myPanelInfos[static_cast<uint32_t>(PanelNames::Viewport)]);
    myGizmo.DisplaySettingsEdit();
	DisplayMenuBar();
        
    if (myEditorViewport.ResizeCheck())
    {
        mySceneObjectInfo.needsClusterGeneration.clear();
        mySceneObjectInfo.needsClusterGeneration.resize(Engine::GetInstance().GetSwapchainFrames().size(),true);
    }
    
    myCameraController.SetProjection(myEditorViewport.GetViewportSize().x,myEditorViewport.GetViewportSize().y);
    PrepareRenderInfo();
    myEditorViewport.RenderViewport(mySceneObjectInfo);
	DisplayGizmoEdit();
    ImGui::End();
    
    ImGui::Begin(myPanelNames[static_cast<uint32_t>(PanelNames::Hierarchy)].c_str(),nullptr,myWindowFlags);
    SetPanelInfo(myPanelInfos[static_cast<uint32_t>(PanelNames::Hierarchy)]);
    DisplayHierarchy();
    ImGui::End();
    
    ImGui::Begin(myPanelNames[static_cast<uint32_t>(PanelNames::Properties)].c_str(),nullptr,myWindowFlags);
    SetPanelInfo(myPanelInfos[static_cast<uint32_t>(PanelNames::Properties)]);
    DisplayGroupEdit();
    DisplayNameEdit();
    DisplayTRSEdit();
    ImGui::End();
	
	if (ImGui::GetIO().WantTextInput == false)
	{
		myGizmo.SettingsInputUpdate();
	}
	
	if (KeyboardInput::IsKeyPressed(KeyboardInput::Keycode::F))
	{
		myCameraController.SetFocusPoint(myObjectSelection.GetCenterPosition());
	}
    
    if (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::Control) && KeyboardInput::IsKeyPressed(KeyboardInput::Keycode::Z))
    {
        if (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::Shift))
        {
            myCommandManager.Redo();
        }
        else
        {
            myCommandManager.Undo();
        }
    }
    
    if (KeyboardInput::IsKeyPressed(KeyboardInput::Keycode::Delete))
    {
        if (myObjectSelection.IsEmpty() == false)
        {
            auto& selection = myObjectSelection.GetSelection();

            for (uint32_t i = 0; i < selection.size(); ++i)
            {
                RemoveObject(SceneObjectId{selection[i].headEntityId});
                myCommandManager.AddPendingCommand(MakeAddRemoveObjectCommand(SceneObjectId{selection[i].headEntityId},false));
            }
            
            myObjectSelection.ClearSelection();
        }
        else if (myEditScene.AccessSceneGroups().contains(mySelectedGroup) && mySelectedGroup != myEditScene.AccessRootSceneGroup().id)
        {
            RemoveGroup(mySelectedGroup);
        	mySelectedGroup = NULL_SCENE_GROUP;
        }
    }
    
    if (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::Control) && KeyboardInput::IsKeyPressed(KeyboardInput::Keycode::D))
    {
        if (myObjectSelection.IsEmpty() == false)
        {
            DuplicateSelectedObjects();
        }
        else if (mySelectedGroup != NULL_SCENE_GROUP)
        {
            const SceneGroup& groupToDuplicate = myEditScene.AccessSceneGroups().at(mySelectedGroup);
            DuplicateGroup(groupToDuplicate.id, groupToDuplicate.parentGroupId);
        }
    }
    
    myCommandManager.ResolvePendingCommands();
}

void Wonder::SceneDocument::Close()
{
    Engine::GetInstance().WaitForIdle();
    
    myEditorViewport.Destroy();
    SceneRenderer::DestroySceneObjectInfo(mySceneObjectInfo);
}

void Wonder::SceneDocument::Save()
{
    for (const auto& deletedGroupId : myRemovedGroups | std::views::keys)
    {
        myEditScene.DeleteGroupFile(deletedGroupId);
    }
    
    for (uint32_t i = 0; i < myEditScene.AccessSceneGroups().size(); ++i)
    {
        myEditScene.SaveGroupFile(myEditScene.AccessSceneGroups().dataKeys()[i]);
    }
    
    GetSceneRegistry().AccessAssetFromID(mySceneId) = myEditScene;
    
    myCommandManager.SetSaveCommandCount();
}

void Wonder::SceneDocument::CommandRemoveSceneObject(SceneObjectId aSceneObjectId)
{
    auto& sceneObjects = myEditScene.AccessSceneObjects();
    auto it = sceneObjects.find(aSceneObjectId);
    
    if (it == nullptr)
    {
        LOG_WARNING("Command RemoveSceneObject (SceneDocument) could not find %u in sceneObjects",aSceneObjectId.id);
        return;
    }
    
    myRemovedObjects.insert({aSceneObjectId,*it});
    sceneObjects.erase(aSceneObjectId);
    myEditScene.AccessSceneGroups().at(myObjectToGroup.at(aSceneObjectId)).attachedObjects.erase(aSceneObjectId);
    
    myReferenceScene = myEditScene;
    
    ECS::DeleteEntity(aSceneObjectId.id);
    
    myObjectSelection.RemoveFromSelection(ECS::EntityReference{.headEntityId = aSceneObjectId.id,.prefabObjectId = NULL_PREFAB_OBJECT});
}

void Wonder::SceneDocument::CommandReAddSceneObject(SceneObjectId aSceneObjectId)
{
    const auto it = myRemovedObjects.find(aSceneObjectId);
    
    if (it == myRemovedObjects.end())
    {
        LOG_WARNING("Command ReAddSceneObject (SceneDocument) could not find %u in myRemovedObjects",aSceneObjectId.id);
        return;
    }
    
    myEditScene.AccessSceneObjects().emplace(aSceneObjectId,it->second);
    myEditScene.AccessSceneGroups().at(myObjectToGroup.at(aSceneObjectId)).attachedObjects.insert(aSceneObjectId);
    
    myReferenceScene = myEditScene;
    
    SetOrAddObjectEntity(it->second);
    myRemovedObjects.erase(aSceneObjectId);
}

void Wonder::SceneDocument::CommandUpdateSceneObject(const SceneObject& aSceneObject)
{
    myEditScene.AccessSceneObjects().at(aSceneObject.id) = aSceneObject;
    SetOrAddObjectEntity(aSceneObject);
    myReferenceScene = myEditScene;
}

void Wonder::SceneDocument::CommandObjectSwapGroup(const SceneGroupId aNewGroupId, const SceneObjectId aObjectId)
{
    auto& oldGroup = myEditScene.AccessSceneGroups().at(myObjectToGroup.at(aObjectId));
    oldGroup.attachedObjects.erase(aObjectId);
    
    auto& newGroup = myEditScene.AccessSceneGroups().at(aNewGroupId);
    newGroup.attachedObjects.insert(aObjectId);
    
    myObjectToGroup[aObjectId] = aNewGroupId;
    myReferenceScene = myEditScene;
}

void Wonder::SceneDocument::CommandRemoveSceneGroup(SceneGroupId aSceneGroupId)
{
    auto& sceneGroups = myEditScene.AccessSceneGroups();
    auto it = sceneGroups.find(aSceneGroupId);
    
    if (it == nullptr)
    {
        LOG_WARNING("Command RemoveSceneGroup (SceneDocument) could not find %u in sceneGroups",aSceneGroupId);
        return;
    }
    
    sceneGroups.at(it->parentGroupId).attachedGroups.erase(aSceneGroupId);
    myRemovedGroups.insert({aSceneGroupId,*it});
    sceneGroups.erase(aSceneGroupId);
    
    myReferenceScene = myEditScene;
}

void Wonder::SceneDocument::CommandReAddSceneGroup(SceneGroupId aSceneGroupId)
{
    const auto it = myRemovedGroups.find(aSceneGroupId);
    
    if (it == myRemovedGroups.end())
    {
        LOG_WARNING("Command ReAddSceneGroup (SceneDocument) could not find %u in myRemovedGroups",aSceneGroupId.id);
        return;
    }
    
    myEditScene.AccessSceneGroups().at(it->second.parentGroupId).attachedGroups.insert(aSceneGroupId);
    myEditScene.AccessSceneGroups().emplace(aSceneGroupId,it->second);
    myRemovedGroups.erase(aSceneGroupId);
    
    myReferenceScene = myEditScene;
}

void Wonder::SceneDocument::CommandUpdateSceneGroup(const SceneGroup& aSceneGroup)
{
    myEditScene.AccessSceneGroups().at(aSceneGroup.id) = aSceneGroup;
    myReferenceScene = myEditScene;
}

void Wonder::SceneDocument::CommandGroupSwapGroup(SceneGroupId aNewParentGroupId, SceneGroupId aGroupId)
{
	SceneGroup& groupToMove = myEditScene.AccessSceneGroups().at(aGroupId);
	SceneGroup& oldGroup = myEditScene.AccessSceneGroups().at(groupToMove.parentGroupId);
	oldGroup.attachedGroups.erase(aGroupId);
    
	SceneGroup& newGroup = myEditScene.AccessSceneGroups().at(aNewParentGroupId);
	newGroup.attachedGroups.insert(aGroupId);
    
	groupToMove.parentGroupId = aNewParentGroupId;
	myReferenceScene = myEditScene;
}

std::shared_ptr<Command> Wonder::SceneDocument::MakeAddRemoveObjectCommand(SceneObjectId aSceneObjectId, const bool wasAdded)
{
    auto removeCommand = [](void* aSceneDocument, const IdType aSceneObjectId)
    {
        static_cast<SceneDocument*>(aSceneDocument)->CommandRemoveSceneObject(SceneObjectId{aSceneObjectId});
    };
    auto reAddCommand = [](void* aSceneDocument, const IdType aSceneObjectId)
    {
        static_cast<SceneDocument*>(aSceneDocument)->CommandReAddSceneObject(SceneObjectId{aSceneObjectId});
    };
    
    auto undoCommand = wasAdded ? removeCommand : reAddCommand;
    auto redoCommand = wasAdded ? reAddCommand : removeCommand;
    
    return std::make_shared<IdCommand>(this,aSceneObjectId.id,undoCommand,redoCommand);
}

std::shared_ptr<Command> Wonder::SceneDocument::MakeUpdateObjectCommand(const SceneObject& aBefore,const SceneObject& aAfter)
{
    auto updateCommand = [](void* aSceneDocument,IdType,const SceneObject& aSceneObject)
    {
        static_cast<SceneDocument*>(aSceneDocument)->CommandUpdateSceneObject(aSceneObject);
    };
    
    return std::make_shared<UpdateCommand<SceneObject>>(this,FUNNY_NUMBER_UINT,aBefore,aAfter,updateCommand);
}

std::shared_ptr<Command> Wonder::SceneDocument::MakeObjectSwapGroupCommand(SceneGroupId aBefore, SceneGroupId aAfter,
    SceneObjectId aSceneObjectId)
{
    auto updateCommand = [](void* aSceneDocument, const IdType aSceneObjectId,const SceneGroupId& aGroupId)
    {
        static_cast<SceneDocument*>(aSceneDocument)->CommandObjectSwapGroup(aGroupId,SceneObjectId{aSceneObjectId});
    };
    
    return std::make_shared<UpdateCommand<SceneGroupId>>(this,aSceneObjectId.id,aBefore,aAfter,updateCommand);
}

std::shared_ptr<Command> Wonder::SceneDocument::MakeAddRemoveGroupCommand(SceneGroupId aSceneGroupId, const bool wasAdded)
{
    auto removeCommand = [](void* aSceneDocument, const IdType aSceneGroupId)
    {
        static_cast<SceneDocument*>(aSceneDocument)->CommandRemoveSceneGroup(SceneGroupId{aSceneGroupId});
    };
    auto reAddCommand = [](void* aSceneDocument, const IdType aSceneGroupId)
    {
        static_cast<SceneDocument*>(aSceneDocument)->CommandReAddSceneGroup(SceneGroupId{aSceneGroupId});
    };
    
    auto undoCommand = wasAdded ? removeCommand : reAddCommand;
    auto redoCommand = wasAdded ? reAddCommand : removeCommand;
    
    return std::make_shared<IdCommand>(this,aSceneGroupId.id,undoCommand,redoCommand);
}

std::shared_ptr<Command> Wonder::SceneDocument::MakeUpdateGroupCommand(const SceneGroup& aBefore, const SceneGroup& aAfter)
{
    auto updateCommand = [](void* aSceneDocument,IdType,const SceneGroup& aSceneGroup)
    {
        static_cast<SceneDocument*>(aSceneDocument)->CommandUpdateSceneGroup(aSceneGroup);
    };
    
    return std::make_shared<UpdateCommand<SceneGroup>>(this,FUNNY_NUMBER_UINT,aBefore,aAfter,updateCommand);
}

std::shared_ptr<Command> Wonder::SceneDocument::MakeGroupSwapGroupCommand(SceneGroupId aBefore, SceneGroupId aAfter,
	SceneGroupId aSceneGroupId)
{
	auto updateCommand = [](void* aSceneDocument, const IdType aSceneObjectId,const SceneGroupId& aGroupId)
	{
		static_cast<SceneDocument*>(aSceneDocument)->CommandGroupSwapGroup(aGroupId,SceneGroupId{aSceneObjectId});
	};
    
	return std::make_shared<UpdateCommand<SceneGroupId>>(this,aSceneGroupId.id,aBefore,aAfter,updateCommand);
}

void Wonder::SceneDocument::AddObject(SceneObject aSceneObject, SceneGroupId aGroupId)
{
    myEditScene.AccessSceneGroups().at(aGroupId).attachedObjects.insert(aSceneObject.id);
    myEditScene.AccessSceneObjects().emplace(aSceneObject.id,aSceneObject);
    myObjectToGroup.insert({aSceneObject.id,aGroupId});
    
    SetOrAddObjectEntity(aSceneObject);
    myReferenceScene = myEditScene;
}

void Wonder::SceneDocument::RemoveObject(SceneObjectId aSceneObjectId, const bool aParentGroupIsBeingDeleted)
{
    auto& sceneObjects = myEditScene.AccessSceneObjects();
    auto it = sceneObjects.find(aSceneObjectId);
    
    if (it == nullptr)
    {
        LOG_WARNING("RemoveObject (SceneDocument) could not find %u in sceneObjects",aSceneObjectId.id);
        return;
    }
    
    myRemovedObjects.insert({aSceneObjectId,*it});
    sceneObjects.erase(aSceneObjectId);
    
    if (aParentGroupIsBeingDeleted == false)
    {
        myEditScene.AccessSceneGroups().at(myObjectToGroup.at(aSceneObjectId)).attachedObjects.erase(aSceneObjectId);
    }
    
    ECS::DeleteEntity(aSceneObjectId.id);
}

void Wonder::SceneDocument::SetOrAddObjectEntity(const SceneObject& aSceneObject)
{
    const ECS::Entity entity{aSceneObject.id.id};
    if (entity.IsValid())
    {
        *entity.GetTransform() = aSceneObject.transform;
        ECS::Entity::ParentUpdate(entity.GetID());
    }
    else
    {
        ECS::Instantiate(GetPrefabRegistry().AccessAssetFromID(aSceneObject.prefabId),aSceneObject.transform,aSceneObject.id.id);
    }
}

void Wonder::SceneDocument::DuplicateSelectedObjects()
{
    auto oldSelection = myObjectSelection.GetSelection();
    myObjectSelection.ClearSelection();
            
    for (uint32_t i = 0; i < oldSelection.size(); ++i)
    {
        SceneObjectId idToDuplicate = SceneObjectId{oldSelection[i].headEntityId};
        SceneObject duplicatedObject = myEditScene.AccessSceneObjects().at(idToDuplicate);
        duplicatedObject.id = GenerateSceneObjectId();
                
        AddObject(duplicatedObject,myObjectToGroup.at(idToDuplicate));
        myCommandManager.AddPendingCommand(MakeAddRemoveObjectCommand(duplicatedObject.id,true));
        myObjectSelection.AddToSelection(ECS::EntityReference{.headEntityId = idToDuplicate.id,.prefabObjectId = NULL_PREFAB_OBJECT});
    }
}

void Wonder::SceneDocument::AddGroup(const SceneGroup& aSceneGroup, const SceneGroupId aParentGroupId)
{
    auto& sceneGroups = myEditScene.AccessSceneGroups();
    sceneGroups.at(aParentGroupId).attachedGroups.insert(aSceneGroup.id);
    sceneGroups.emplace(aSceneGroup.id,aSceneGroup);
    myReferenceScene = myEditScene;
}

void Wonder::SceneDocument::RemoveGroup(SceneGroupId aGroupId)
{
    SceneGroup& groupToDelete = myEditScene.AccessSceneGroups().at(aGroupId);
    
    for (uint32_t i = 0; i < groupToDelete.attachedGroups.size(); ++i)
    {
        RemoveGroup(groupToDelete.attachedGroups.at(i));
    }

    for (uint32_t i = 0; i < groupToDelete.attachedObjects.size(); ++i)
    {
        SceneObjectId objectId = groupToDelete.attachedObjects[i];
        RemoveObject(objectId,true);
        
        myCommandManager.AddPendingCommand(MakeAddRemoveObjectCommand(objectId,false));
    }
    
    myEditScene.AccessSceneGroups().at(groupToDelete.parentGroupId).attachedGroups.erase(groupToDelete.id);
    
    myRemovedGroups.insert({aGroupId,groupToDelete});
    myEditScene.AccessSceneGroups().erase(aGroupId);
    
    myCommandManager.AddPendingCommand(MakeAddRemoveGroupCommand(aGroupId,false));
    
}

void Wonder::SceneDocument::DuplicateGroup(const SceneGroupId aGroupIdToDuplicate, const SceneGroupId aParentGroupId)
{
    const SceneGroup& groupToDuplicate = myEditScene.AccessSceneGroups().at(aGroupIdToDuplicate);
    SceneGroup newGroup = groupToDuplicate;
    newGroup.id = GenerateSceneGroupId();
    newGroup.parentGroupId = aParentGroupId;
    newGroup.attachedGroups.clear();
    newGroup.attachedObjects.clear();
    
    AddGroup(newGroup,aParentGroupId);
    myCommandManager.AddPendingCommand(MakeAddRemoveGroupCommand(newGroup.id,true));
    
    for (uint32_t i = 0; i < groupToDuplicate.attachedGroups.size(); ++i)
    {
        DuplicateGroup(groupToDuplicate.attachedGroups[i],newGroup.id);
    }

    for (uint32_t i = 0; i < groupToDuplicate.attachedObjects.size(); ++i)
    {
        SceneObjectId idToDuplicate = groupToDuplicate.attachedObjects[i];
        SceneObject duplicatedObject = myEditScene.AccessSceneObjects().at(idToDuplicate);
        duplicatedObject.id = GenerateSceneObjectId();
        AddObject(duplicatedObject,newGroup.id);
        myCommandManager.AddPendingCommand(MakeAddRemoveObjectCommand(duplicatedObject.id,true));
    }
}

void Wonder::SceneDocument::GenerateSubDocks()
{
    const ImGuiID imGuiID     = ImGui::GetID(myImGuiName.GetString());
    const ImVec2 docSpaceSize = ImGui::GetContentRegionAvail();
    ImGui::DockSpace(imGuiID, docSpaceSize, ImGuiDockNodeFlags_None, &globalDocumentLevelWindowClass);

    const ImGuiID dockSpaceId = imGuiID;

    ImGui::DockBuilderRemoveNode(dockSpaceId);
    ImGui::DockBuilderAddNode(dockSpaceId, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(dockSpaceId, docSpaceSize);

    ImGuiID center = dockSpaceId,right = 0,left = 0;
    
    ImGui::DockBuilderSplitNode(center,ImGuiDir_Right,0.3f, &right,&center);
    ImGui::DockBuilderSplitNode(center,ImGuiDir_Left,0.3f, &left,&center);

    ImGui::DockBuilderDockWindow(myPanelNames[static_cast<uint32_t>(PanelNames::Hierarchy)].c_str(), left);
    ImGui::DockBuilderDockWindow(myPanelNames[static_cast<uint32_t>(PanelNames::Viewport)].c_str(), center);
    ImGui::DockBuilderDockWindow(myPanelNames[static_cast<uint32_t>(PanelNames::Properties)].c_str(), right);

    ImGui::DockBuilderFinish(dockSpaceId);
}

void Wonder::SceneDocument::DisplayGroupEdit()
{
    if (myObjectSelection.IsEmpty() == false || mySelectedGroup == NULL_SCENE_GROUP)
    {
        return;
    }
    
    auto& selectedGroup = myEditScene.AccessSceneGroups().at(mySelectedGroup);
    
    ImGui::Text("%s [id: %llu]",selectedGroup.name.c_str(),selectedGroup.id.id);
    
    ImGui::TextUnformatted("Name");
    ImGui::SameLine();
    const uint8_t info = ImGuiUtil::DisplayTextInput("##name",selectedGroup.name);
    
    if ((info & InfoFlag_EditEnded) != 0u)
    {
        myCommandManager.AddPendingCommand(
                    MakeUpdateGroupCommand(myReferenceScene.AccessSceneGroups().at(mySelectedGroup),
                        myEditScene.AccessSceneGroups().at(mySelectedGroup)));
        myReferenceScene = myEditScene;
    }
}

void Wonder::SceneDocument::DisplayNameEdit()
{
    if (myObjectSelection.IsEmpty() || mySelectedGroup != NULL_SCENE_GROUP)
    {
        return;
    }
	
    auto& selectionList = myObjectSelection.GetSelection();
    if (selectionList.size() > 1)
    {
        ImGuiUtil::ThickSeparator(3.f);
        ImGui::TextUnformatted("[Multi Select]");
        ImGuiUtil::ThickSeparator(3.f);
        return;
    }

    const SceneObjectId id = SceneObjectId{selectionList[0].headEntityId};
    auto& selectedObject = myEditScene.AccessSceneObjects().at(id);
	
    ImGui::TextUnformatted("Name");
    ImGui::SameLine();
    const uint8_t info = ImGuiUtil::DisplayTextInput("##name",selectedObject.name);
    
    if ((info & InfoFlag_EditEnded) != 0u)
    {
        myCommandManager.AddPendingCommand(
                    MakeUpdateObjectCommand(myReferenceScene.AccessSceneObjects().at(id),myEditScene.AccessSceneObjects().at(id)));
        myReferenceScene = myEditScene;
    }
}

void Wonder::SceneDocument::DisplayTRSEdit()
{
    if (myObjectSelection.IsEmpty())
	{
		return;
	}
	
	auto& selectionList = myObjectSelection.GetSelection();
    auto& sceneObjects = myEditScene.AccessSceneObjects();
	SceneObject& firstSelectedSceneObject = sceneObjects.at(SceneObjectId{selectionList[0].headEntityId});
	
	auto& trs = firstSelectedSceneObject.transform;
	
	uint8_t info = 0;
	if (ImGuiUtil::PropertyTable::PropertyHeader("Transform"))
	{
		ImGui::TextUnformatted("Position");
		ImGui::SameLine();
		info |= ImGuiUtil::DisplayDragFloat3("##pos",&trs.translation.x,0.05f);

		for (uint32_t i = 0; i < 3; ++i)
		{
			if (ImGuiUtil::globalVectorEditFlags & Flags<ImGuiUtil::VectorEditFlags>{BIT(i)})
			{
				for (uint32_t j = 0; j < selectionList.size(); ++j)
				{
					SceneObject& sceneObject = sceneObjects.at(SceneObjectId{selectionList[j].headEntityId});
					(&sceneObject.transform.translation.x)[i] = (&trs.translation.x)[i];
				}
				
				break;
			}
		}
		
		ImGui::TextUnformatted("Rotation");
		ImGui::SameLine();
		info |= ImGuiUtil::DisplayDragFloat3("##rot",&trs.rotation.x);
		
		for (uint32_t i = 0; i < 3; ++i)
		{
			if (ImGuiUtil::globalVectorEditFlags & Flags<ImGuiUtil::VectorEditFlags>{BIT(i)})
			{
				for (uint32_t j = 0; j < selectionList.size(); ++j)
				{
				    SceneObject& sceneObject = sceneObjects.at(SceneObjectId{selectionList[j].headEntityId});
					(&sceneObject.transform.rotation.x)[i] = (&trs.rotation.x)[i];
				}
				
				break;
			}
		}
		
		ImGui::TextUnformatted("Scale");
		ImGui::SameLine();
		info |= ImGuiUtil::DisplayDragFloat3("##scale",&trs.scale.x,0.01f,0.001f,69420.f);
		
		for (uint32_t i = 0; i < 3; ++i)
		{
			if (ImGuiUtil::globalVectorEditFlags & Flags<ImGuiUtil::VectorEditFlags>{BIT(i)})
			{
				for (uint32_t j = 0; j < selectionList.size(); ++j)
				{
				    SceneObject& sceneObject = sceneObjects.at(SceneObjectId{selectionList[j].headEntityId});
					(&sceneObject.transform.scale.x)[i] = (&trs.scale.x)[i];
				}
				
				break;
			}
		}
		
		if ((info & InfoFlag_ChangedValue) != 0u)
		{
			for (uint32_t i = 0; i < selectionList.size(); ++i)
			{
				ECS::Entity entity = ECS::GetEntityFromReference(selectionList[i]);
				Goose::TransformComponent& transform = *entity.GetTransform();
			
				transform = sceneObjects.at(SceneObjectId{selectionList[i].headEntityId}).transform;
			
				ECS::Entity::ParentUpdate(entity.GetID());
			}
		}
		
		if ((info & InfoFlag_EditEnded) != 0u)
		{
		    for (uint32_t i = 0; i < selectionList.size(); ++i)
		    {
		        SceneObjectId id = SceneObjectId{selectionList[i].headEntityId};
		        
		        myCommandManager.AddPendingCommand(
		            MakeUpdateObjectCommand(myReferenceScene.AccessSceneObjects().at(id),myEditScene.AccessSceneObjects().at(id)));
		    }
		    
		    myReferenceScene = myEditScene;
		}
	}
}

void Wonder::SceneDocument::DisplayGizmoEdit()
{
    if (myObjectSelection.IsEmpty() || myPickedObjectThisFrame)
	{
    	myGizmo.SetIsVisible(false);
		return;
	}
	
	glm::mat4x4 gizmoTransform = glm::identity<glm::mat4x4>();
	
	const Goose::TransformComponent& frontTransform = *ECS::GetEntityFromReference(myObjectSelection.GetSelection()[0]).GetTransform();
	
	if (myGizmo.AccessCurrentOperation() == ImGuizmo::OPERATION::SCALE)
	{
		gizmoTransform = glm::scale(glm::identity<glm::mat4x4>(),frontTransform.scale);
	}
	else if (myGizmo.AccessCurrentOperation() == ImGuizmo::OPERATION::ROTATE)
	{
		if (myGizmo.AccessCurrentMode() == ImGuizmo::MODE::LOCAL)
		{
			gizmoTransform = glm::toMat4(frontTransform.rotation);
		}
		else
		{
			gizmoTransform = glm::identity<glm::mat4x4>();
		}
	}
	else
	{
		gizmoTransform = frontTransform;
	}
	
	glm::vec3 centerPos = myObjectSelection.GetCenterPosition();
	
	if (myGizmo.AccessCurrentMode() == ImGuizmo::MODE::LOCAL)
	{
		centerPos = frontTransform.position;
	}
	
	AccessPosition(gizmoTransform) = centerPos;
	
	glm::mat4x4 output;
	
	auto& topSelection = myObjectSelection.GetTopObjects();
	auto& sceneObjects = myEditScene.AccessSceneObjects();
	
	if (myGizmo.DrawAndApply(myCameraController.GetCameraData(),gizmoTransform,output,ToGlm(myEditorViewport.GetViewportPosition()),
		ToGlm(myEditorViewport.GetViewportSize())))
	{
		if (myGizmo.StartIfNotStarted() && KeyboardInput::IsKeyDown(KeyboardInput::Keycode::Alt))
		{
			DuplicateSelectedObjects();
			myReferenceScene = myEditScene;
		}

		for (uint32_t i = 0; i < topSelection.size(); ++i)
		{
			auto& selection = topSelection[i];
			SceneObject& sceneObject = sceneObjects.at(SceneObjectId{selection.headEntityId});
			ECS::Entity selectedEntity = ECS::GetEntityFromReference(myObjectSelection.GetSelection()[i]);
			glm::mat4x4 objectTransform = *selectedEntity.GetTransform();

			if (myGizmo.AccessCurrentOperation() == ImGuizmo::SCALE)
			{
				glm::vec3 position = objectTransform[3];
				AccessPosition(objectTransform) = glm::vec3{};
				objectTransform *= glm::scale(glm::identity<glm::mat4x4>(),GetScale(output)); //.ApplyTransform(Tga::Matrix4x4f::CreateFromScale(.GetScale()));
				AccessPosition(objectTransform) = position;
				*selectedEntity.GetTransform() = objectTransform;
			}
			else
			{
				AccessPosition(objectTransform) -= centerPos;
				glm::mat4x4 t = output * objectTransform;
				AccessPosition(t) += centerPos;
				*selectedEntity.GetTransform() = t;
			}

			const ECS::EntityID parentId = selectedEntity.GetParentId();
			Goose::ReCalculateTRS(sceneObject.transform,*selectedEntity.GetTransform(),
				parentId == ECS::INVALID_ENTITY ? Goose::TransformComponent(glm::identity<glm::mat4x4>()) : *ECS::Entity(parentId).GetTransform());

			ECS::Entity::ParentUpdate(selectedEntity.GetID());
		}
		
		
	}
	
	if (myGizmo.IsDone())
	{
		myGizmo.StopAndGetReference();
		
		for (uint32_t i = 0; i < topSelection.size(); ++i)
		{
			auto& selection = topSelection[i];
			SceneObjectId id{selection.headEntityId};
			
			myCommandManager.AddPendingCommand(MakeUpdateObjectCommand(myReferenceScene.AccessSceneObjects().at(id),
				myEditScene.AccessSceneObjects().at(id)));
		}
		
		myReferenceScene = myEditScene;
	}
}

void Wonder::SceneDocument::DisplayMenuBar()
{
	if (ImGui::Button(ICON_LC_PLAY))
	{
		ProjectRunControls::StartGame(myImGuiName.GetString());
	}
}

void Wonder::SceneDocument::DisplayHierarchy()
{
    myAnyHierarchyGroupHovered = false;
    myAnyHierarchyObjectHovered = false;
    
	ImGui::LabelText("","%s",ICON_LC_FOLDER"Root");
	SceneGroup& rootSceneGroup = myEditScene.AccessRootSceneGroup();
	ImGuiUtil::IdScope idScope{"Root"};
	HierarchyDropTarget(rootSceneGroup);
	
	DisplayGroupAttachments(rootSceneGroup);
    
    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && myAnyHierarchyObjectHovered == false &&
        (myPanelInfos[static_cast<int>(PanelNames::Hierarchy)] & PanelFlag_Hovered))
    {
        if (myAnyHierarchyGroupHovered == false)
        {
            mySelectedGroup = NULL_SCENE_GROUP;
        }
        
        if (myAnyHierarchyObjectHovered == false)
        {
            myObjectSelection.ClearSelection();
        }
    }
}

void Wonder::SceneDocument::DisplayGroupAttachments(const SceneGroup& aSceneGroup)
{
	for (uint32_t i = 0; i < aSceneGroup.attachedGroups.size(); ++i)
        {
            DisplayHierarchyGroup(aSceneGroup.attachedGroups[i]);
        }
        
        if ((aSceneGroup.attachedGroups.empty() || aSceneGroup.attachedObjects.empty()) == false)
        {
            ImGuiUtil::ThickSeparator(2.f);
        }
        
        int multiSelectIndex  = 0;
        bool isMultiSelecting = false;
        for (uint32_t i = 0; i < aSceneGroup.attachedObjects.size(); ++i)
        {
            bool objectWasSelected = DisplayHierarchyObject(aSceneGroup.attachedObjects[i]);
            
            if (objectWasSelected && ImGui::GetIO().KeyShift)
            {
                isMultiSelecting = true;
            }
				
            if (isMultiSelecting == false)
            {
                multiSelectIndex++;
            }
        }
        
        if (isMultiSelecting)
        {
            bool addAbove                   = false;
            bool addBelow                   = false;
            ECS::EntityReference secondLastAdded = myObjectSelection.GetSecondLastAdded();
            for (int i = multiSelectIndex - 1; i >= 0; --i)
            {
                if (aSceneGroup.attachedObjects[i].id == secondLastAdded.headEntityId)
                {
                    addAbove = true;
                    break;
                }
            }
            for (int i = multiSelectIndex + 1; i < static_cast<int>(aSceneGroup.attachedObjects.size()); ++i)
            {
                if (aSceneGroup.attachedObjects[i].id == secondLastAdded.headEntityId)
                {
                    addBelow = true;
                    break;
                }
            }

            if (addAbove)
            {
                for (int i = multiSelectIndex - 1; i >= 0; --i)
                {
                    if (aSceneGroup.attachedObjects[i].id == secondLastAdded.headEntityId)
                    {
                        break;
                    }
                    myObjectSelection.AddToSelection({.headEntityId = aSceneGroup.attachedObjects[i].id,.prefabObjectId = NULL_PREFAB_OBJECT});
                }
            }
            else if (addBelow)
            {
                for (int i = multiSelectIndex + 1; i < static_cast<int>(aSceneGroup.attachedObjects.size()); ++i)
                {
                    if (aSceneGroup.attachedObjects[i].id == secondLastAdded.headEntityId)
                    {
                        break;
                    }
                    myObjectSelection.AddToSelection({.headEntityId = aSceneGroup.attachedObjects[i].id,.prefabObjectId = NULL_PREFAB_OBJECT});
                }
            }
        }
}

void Wonder::SceneDocument::DisplayHierarchyGroup(const SceneGroupId aGroupId)
{
    auto& sceneGroups = myEditScene.AccessSceneGroups();
    SceneGroup& sceneGroup = sceneGroups.at(aGroupId);
    
    ImGuiUtil::IdScope idScope{aGroupId.id};
    
    char stringBuffer[256];
	
    sprintf_s(stringBuffer, ICON_LC_FOLDER " %s", sceneGroup.name.c_str());
	
    int treeNodeFlags = ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
	
    if (mySelectedGroup == aGroupId)
    {
        treeNodeFlags |= ImGuiTreeNodeFlags_Selected;
    }
    
    if (sceneGroup.attachedObjects.empty() && sceneGroup.attachedGroups.empty())
    {
        treeNodeFlags |= ImGuiTreeNodeFlags_Leaf;
    }

    const bool open = ImGui::TreeNodeEx(stringBuffer, treeNodeFlags);

    const bool hovered = ImGui::IsItemHovered();
    myAnyHierarchyGroupHovered |= hovered;
    
    if (ImGui::IsItemClicked())
    {
        mySelectedGroup = aGroupId;
        myObjectSelection.ClearSelection();
    }
	
	if (ImGui::BeginDragDropSource())
	{
		ImGui::SetDragDropPayload(SCENE_GROUP_PAYLOAD_TYPE,&mySelectedGroup, sizeof(mySelectedGroup));
		ImGui::TextUnformatted(sceneGroup.name.c_str());
		ImGui::EndDragDropSource();
	}
    
    HierarchyDropTarget(sceneGroup);
    
    if (open)
    {
    	DisplayGroupAttachments(sceneGroup);
        
        ImGui::TreePop();
    }
    
    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right))
    {
        ImGui::OpenPopup("HierarchyGroupPopup");
    }
	
    DisplayGroupClickPopup(aGroupId);
}

bool Wonder::SceneDocument::DisplayHierarchyObject(const SceneObjectId aObjectId)
{
    const SceneObject& sceneObject = myEditScene.AccessSceneObjects().at(aObjectId);
    const ECS::EntityReference reference = ECS::EntityReference{.headEntityId = aObjectId.id,.prefabObjectId = NULL_PREFAB_OBJECT};
    
    ImGuiUtil::IdScope idScope{sceneObject.id};
    char stringBuffer[256];
	
    sprintf_s(stringBuffer, ICON_LC_BOX " %s", sceneObject.name.c_str());
	
    int treeNodeFlags = ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth
    | ImGuiTreeNodeFlags_Leaf;

    const bool selected = myObjectSelection.Contains(reference);
    
    if (selected)
    {
        treeNodeFlags |= ImGuiTreeNodeFlags_Selected;
    }

    const bool open = ImGui::TreeNodeEx(stringBuffer, treeNodeFlags);

    const bool hovered = ImGui::IsItemHovered();
    myAnyHierarchyObjectHovered |= hovered;
    
    bool becameSelected = false;
    if (ImGui::IsItemClicked())
    {
        if (myClearSelectionOnClick)
        {
            myObjectSelection.ClearSelection();
        }
        
        if (myDeselectIfSelected && selected)
        {
            myObjectSelection.RemoveFromSelection(reference);
        }
        else
        {
            myObjectSelection.AddToSelection(reference);
            becameSelected = true;
        }
    }
    
    if (ImGui::BeginDragDropSource())
    {
        ImGui::SetDragDropPayload(SCENE_OBJECT_PAYLOAD_TYPE,&aObjectId,sizeof(SceneObjectId),ImGuiDragDropFlags_None);
        ImGui::TextUnformatted(sceneObject.name.c_str());
        
        ImGui::EndDragDropSource();
    }
    
    if (open)
    {
        ImGui::TreePop();
    }
    
    return becameSelected;
}

void Wonder::SceneDocument::HierarchyDropTarget(SceneGroup& aGroup)
{
    const ImGuiPayload* payload = ImGui::GetDragDropPayload();
    
    if (payload != nullptr)
    {
        if (payload->IsDataType(PREFAB_FILE_EXTENSION))
        {
            if (ImGui::BeginDragDropTarget())
            {
                if (ImGui::AcceptDragDropPayload(PREFAB_FILE_EXTENSION) != nullptr)
                {
                    const FilePath filePath = static_cast<char*>(payload->Data);
                    const std::string prefabName = filePath.filename().replace_extension().string();
                    const PrefabId prefabId = GetPrefabRegistry().GetIDFromName(prefabName.c_str());
                
                    SceneObject newObject;
                    newObject.id = GenerateSceneObjectId();
                    newObject.name = prefabName;
                    newObject.prefabId = prefabId;
            
                    AddObject(newObject,aGroup.id);
            
                    myCommandManager.Add(MakeAddRemoveObjectCommand(newObject.id,true));
                }
            
            
                ImGui::EndDragDropTarget();
            }
        }
        else if (payload->IsDataType(SCENE_OBJECT_PAYLOAD_TYPE))
        {
            if (ImGui::BeginDragDropTarget())
            {
                if (ImGui::AcceptDragDropPayload(SCENE_OBJECT_PAYLOAD_TYPE) != nullptr)
                {
                    auto& selection = myObjectSelection.GetSelection();
                    for (uint32_t i = 0; i < selection.size(); ++i)
                    {
                        SceneObjectId objectId = SceneObjectId{selection[i].headEntityId};
                        
                        SceneGroupId oldGroupId = myObjectToGroup.at(objectId);
                        
                        if (oldGroupId == aGroup.id)
                        {
                            LOG_DEBUG("Dragged %u into the same group", objectId.id);
                            continue;
                        }
                        
                        auto& oldGroup = myEditScene.AccessSceneGroups().at(oldGroupId);
                        oldGroup.attachedObjects.erase(objectId);
                        aGroup.attachedObjects.insert(objectId);
    
                        myObjectToGroup[objectId] = aGroup.id;
            
                        myCommandManager.AddPendingCommand(MakeObjectSwapGroupCommand(oldGroupId,aGroup.id,objectId));
                    	myReferenceScene = myEditScene;
                    }
                }
            
            
                ImGui::EndDragDropTarget();
            }
        }
    	else if (payload->IsDataType(SCENE_GROUP_PAYLOAD_TYPE))
    	{
    		if (ImGui::BeginDragDropTarget())
    		{
    			if (ImGui::AcceptDragDropPayload(SCENE_GROUP_PAYLOAD_TYPE) != nullptr)
    			{
    				if (aGroup.attachedGroups.contains(mySelectedGroup))
    				{
    					LOG_DEBUG("Selected group %llu already attached", mySelectedGroup.id);
    					return;
    				}
    				
    				auto& sceneGroups = myEditScene.AccessSceneGroups();
    				
    				SceneGroupId idToCheck = aGroup.id;
    				SceneGroupId rootId = myEditScene.AccessRootSceneGroup().id;
				    while (idToCheck != rootId)
				    {
					    SceneGroup& groupToCheck = sceneGroups.at(idToCheck);
				    	
				    	if (groupToCheck.parentGroupId == mySelectedGroup)
				    	{
				    		LOG_WARNING("Tried to make parent group a child of its child, Parent %s, Child %s", groupToCheck.name.c_str(), 
				    			aGroup.name.c_str());
				    		return;
				    	}
				    	
				    	idToCheck = groupToCheck.parentGroupId;
				    }
    				
    				SceneGroup& groupToReparent = sceneGroups.at(mySelectedGroup);
    				SceneGroupId oldGroupId = groupToReparent.parentGroupId;
    				
    				sceneGroups.at(oldGroupId).attachedGroups.erase(mySelectedGroup);
    				aGroup.attachedGroups.insert(mySelectedGroup);
    				groupToReparent.parentGroupId = aGroup.id;
    				
    				myCommandManager.AddPendingCommand(MakeGroupSwapGroupCommand(oldGroupId,aGroup.id,mySelectedGroup));
    				myReferenceScene = myEditScene;
    			}
            
            
    			ImGui::EndDragDropTarget();
    		}
    	}
    }
}

void Wonder::SceneDocument::DisplayGroupClickPopup(const SceneGroupId aGroupId)
{
    bool openAddObjectPopup{};
    
    auto& sceneGroups = myEditScene.AccessSceneGroups();
    
    if (ImGui::BeginPopup("HierarchyGroupPopup"))
    {
        if (ImGui::Button("Add Group" ICON_LC_FOLDER))
        {
            SceneGroup newGroup;
            newGroup.id = GenerateSceneGroupId();
            newGroup.name = "Group " + std::to_string(sceneGroups.size());
            newGroup.parentGroupId = aGroupId;
            
            AddGroup(newGroup,aGroupId);
            
            myCommandManager.Add(MakeAddRemoveGroupCommand(newGroup.id,true));
            
            
            ImGui::CloseCurrentPopup();
        }
        if (ImGui::Button("Add Object" ICON_LC_BOX))
        {
            openAddObjectPopup = true;
            ImGui::CloseCurrentPopup();
        }
		
        ImGui::EndPopup();
    }
    
    if (openAddObjectPopup)
    {
        ImGui::OpenPopup("AddObjectPopup");
    }
    
    static PrefabId prefabToAdd{};
    static Goose::String32 nameInput{};
    
    if (ImGui::BeginPopupModal("AddObjectPopup"))
    {
        ImGui::TextUnformatted("Name");
        ImGui::SameLine(140.f);
        ImGuiUtil::DisplayTextInput("##name",nameInput);
        
        ImGui::TextUnformatted("Prefab");
        ImGui::SameLine(140.f);
        ImGuiUtil::DisplayPrefabReferenceEdit(prefabToAdd);
        
        if (ImGui::Button("Cancel"))
        {
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::SameLine();
        
        ImGui::BeginDisabled(GetPrefabRegistry().AssetExists(prefabToAdd) == false);
        
        if (ImGui::Button("Add"))
        {
            SceneObject newObject;
            newObject.id = GenerateSceneObjectId();
            newObject.name = nameInput;//
            newObject.prefabId = prefabToAdd;
            
            AddObject(newObject,aGroupId);
            
            myCommandManager.Add(MakeAddRemoveObjectCommand(newObject.id,true));
            
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::EndDisabled();
        
        ImGui::EndPopup();
    }
}

void Wonder::SceneDocument::PickingCheck()
{
    myPickedObjectThisFrame = false;
	
	const ImVec2 mousePosScreen = ImGui::GetMousePos();
	const glm::ivec2 mousePos(static_cast<int>(mousePosScreen.x) - myEditorViewport.GetViewportPosition().x,
								 static_cast<int>(mousePosScreen.y) - myEditorViewport.GetViewportPosition().y);
	
	if (MouseInput::IsButtonPressed(MouseInput::MouseButton::Left) && 
		myPanelInfos[static_cast<uint32_t>(PanelNames::Viewport)] & PanelFlag_Hovered && myGizmo.IsHovered() == false)
	{
		myDragSelectStart = mousePos;
		myDragSelectScreenStart = mousePosScreen;
		myIsDragSelecting = true;
	    mySelectedGroup = NULL_SCENE_GROUP;
		
		ECS::Entity clickedEntity =  myEditorViewport.GetSelectedEntity(mySceneObjectInfo,mousePos);
		
		if (myClearSelectionOnClick)
		{
			myObjectSelection.ClearSelection();
		}
		
		if (clickedEntity.IsValid())
		{
			const ECS::EntityReference reference = {.headEntityId = clickedEntity.GetID(),.prefabObjectId = NULL_PREFAB_OBJECT};
			
			if (myDeselectIfSelected && myObjectSelection.Contains(reference))
			{
				myObjectSelection.RemoveFromSelection(reference);
			}
			else
			{
				myObjectSelection.AddToSelection(reference);
			}
		}
		
		myPickedObjectThisFrame = true;
	}
	
	if (myIsDragSelecting)
	{
		ImDrawList* drawList = ImGui::GetForegroundDrawList();
		const ImVec2 start   = myDragSelectScreenStart;
		const ImVec2 end     = mousePosScreen;

		drawList->AddRect(start, end, ImGui::GetColorU32(IM_COL32(0, 130, 216, 255)));      // Border
		drawList->AddRectFilled(start, end, ImGui::GetColorU32(IM_COL32(0, 130, 216, 50))); // Background
	}
	
	if (MouseInput::IsButtonReleased(MouseInput::MouseButton::Left) && myIsDragSelecting)
	{
		if (GetManhattanDistance(
		static_cast<glm::ivec2>(myDragSelectStart),static_cast<glm::ivec2>(mousePos)) > 20)
		{
			std::vector<ECS::EntityID> selectedEntityIds = myEditorViewport.GetRectSelectedEntities(
			mySceneObjectInfo,myDragSelectStart,mousePos);

			for (auto& selectedEntityId : selectedEntityIds)
			{
				ECS::Entity entity{ selectedEntityId };
				const ECS::EntityReference reference = {.headEntityId = entity.GetID(),.prefabObjectId = NULL_PREFAB_OBJECT};
			
				if (myDeselectIfSelected && myObjectSelection.Contains(reference))
				{
					myObjectSelection.RemoveFromSelection(reference);
				}
				else
				{
					myObjectSelection.AddToSelection(reference);
				}
			}
		}
		
		myIsDragSelecting = false;
	}
}

void Wonder::SceneDocument::PrepareRenderInfo()
{
    myCameraController.SetSceneCameraInfo(mySceneObjectInfo);
    mySceneObjectInfo.linePoints = myLineGrid.GetLinePoints();
	
    mySceneObjectInfo.instances.ClearInstances();
    mySceneObjectInfo.pointLights.clear();

    AddECSObjectInfo(mySceneObjectInfo,myObjectSelection,true);
}


