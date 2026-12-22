#include "SceneDocument.h"

#include <Engine.h>
#include <imgui_internal.h>
#include <AssetManagement/AssetRegistry.h>
#include <Command/GenericCommands/IdCommand.h>
#include <Command/GenericCommands/MultiCommand.h>
#include <Command/GenericCommands/UpdateCommand.hpp>
#include <ECS/ECSLoading.h>
#include <ECS/Entity.h>
#include <IconFontHeaders/IconsLucide.h>
#include <ID/IdFunctions.h>
#include <Input/KeyboardInput.h>
#include <Math/MathConstants.h>
#include <Util/ImGuiUtil.h>

#include "EditorGlobals.h"
#include "Util/DocumentCommon.h"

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
    ECS::LoadScene(myEditScene);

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
    
    myCameraController.Update(myPanelInfos[static_cast<uint32_t>(PanelNames::Viewport)] & PanelFlag_Hovered);
    myLineGrid.MakeLines(glm::xyz(myCameraController.GetTransform()[3]),10);
	
    ImGui::Begin(myPanelNames[static_cast<uint32_t>(PanelNames::Viewport)].c_str(),nullptr,myWindowFlags);
    SetPanelInfo(myPanelInfos[static_cast<uint32_t>(PanelNames::Viewport)]);
    myGizmo.DisplaySettingsEdit();
        
    if (myEditorViewport.ResizeCheck())
    {
        mySceneObjectInfo.needsClusterGeneration.clear();
        mySceneObjectInfo.needsClusterGeneration.resize(Engine::GetInstance().GetSwapchainFrames().size(),true);
    }
    myCameraController.SetProjection(myEditorViewport.GetViewportSize().x,myEditorViewport.GetViewportSize().y);
    PrepareRenderInfo();
    myEditorViewport.RenderViewport(mySceneObjectInfo);
	
    ImGui::End();
    
    ImGui::Begin(myPanelNames[static_cast<uint32_t>(PanelNames::Hierarchy)].c_str(),nullptr,myWindowFlags);
    SetPanelInfo(myPanelInfos[static_cast<uint32_t>(PanelNames::Hierarchy)]);
    DisplayHierarchy();
    ImGui::End();
    
    ImGui::Begin(myPanelNames[static_cast<uint32_t>(PanelNames::Properties)].c_str(),nullptr,myWindowFlags);
    SetPanelInfo(myPanelInfos[static_cast<uint32_t>(PanelNames::Properties)]);
    DisplayNameEdit();
    DisplayTRSEdit();
    ImGui::End();
    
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
    for (uint32_t i = 0; i < myEditScene.AccessSceneGroups().size(); ++i)
    {
        myEditScene.SaveGroup(myEditScene.AccessSceneGroups().dataKeys()[i]);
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
    auto it = myRemovedObjects.find(aSceneObjectId);
    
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

std::shared_ptr<Command> Wonder::SceneDocument::MakeAddRemoveObjectCommand(SceneObjectId aSceneObjectId,bool wasAdded)
{
    auto removeCommand = [](void* aSceneDocument,IdType aSceneObjectId)
    {
        static_cast<SceneDocument*>(aSceneDocument)->CommandRemoveSceneObject(SceneObjectId{aSceneObjectId});
    };
    auto reAddCommand = [](void* aSceneDocument,IdType aSceneObjectId)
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

void Wonder::SceneDocument::AddObject(SceneObject aSceneObject, SceneGroupId aGroupId)
{
    myEditScene.AccessSceneGroups().at(aGroupId).attachedObjects.insert(aSceneObject.id);
    myEditScene.AccessSceneObjects().emplace(aSceneObject.id,aSceneObject);
    myObjectToGroup.insert({aSceneObject.id,aGroupId});
    
    SetOrAddObjectEntity(aSceneObject);
    myReferenceScene = myEditScene;
}

void Wonder::SceneDocument::RemoveObject(SceneObjectId aSceneObjectId)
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
    myEditScene.AccessSceneGroups().at(myObjectToGroup.at(aSceneObjectId)).attachedObjects.erase(aSceneObjectId);
    
    ECS::DeleteEntity(aSceneObjectId.id);
}

void Wonder::SceneDocument::SetOrAddObjectEntity(const SceneObject& aSceneObject)
{
    ECS::Entity entity{aSceneObject.id.id};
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

void Wonder::SceneDocument::DisplayNameEdit()
{
    if (myObjectSelection.IsEmpty())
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
	
    SceneObjectId id = SceneObjectId{selectionList[0].headEntityId};
    auto& selectedObject = myEditScene.AccessSceneObjects().at(id);
	
    ImGui::TextUnformatted("Name");
    ImGui::SameLine();
    uint8_t info = ImGuiUtil::DisplayTextInput("##name",selectedObject.name);
    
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
		Goose::TransformTRS startTrs = trs;
		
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

void Wonder::SceneDocument::DisplayHierarchy()
{
    myAnyHierarchyGroupHovered = false;
    myAnyHierarchyObjectHovered = false;
    
    DisplayHierarchyGroup(myEditScene.AccessRootSceneGroup().id);
    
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

void Wonder::SceneDocument::DisplayHierarchyGroup(SceneGroupId aGroupId)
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
    
    bool open = ImGui::TreeNodeEx(stringBuffer, treeNodeFlags);
	
    bool hovered = ImGui::IsItemHovered();
    myAnyHierarchyGroupHovered |= hovered;
    
    if (ImGui::IsItemClicked())
    {
        mySelectedGroup = aGroupId;
        myObjectSelection.ClearSelection();
    }
    
    if (open)
    {
        for (uint32_t i = 0; i < sceneGroup.attachedGroups.size(); ++i)
        {
            DisplayHierarchyGroup(sceneGroup.attachedGroups[i]);
        }
        
        if ((sceneGroup.attachedGroups.empty() || sceneGroup.attachedObjects.empty()) == false)
        {
            ImGuiUtil::ThickSeparator(2.f);
        }
        
        for (uint32_t i = 0; i < sceneGroup.attachedObjects.size(); ++i)
        {
            DisplayHierarchyObject(sceneGroup.attachedObjects[i]);
        }
        
        ImGui::TreePop();
    }
    
    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right))
    {
        ImGui::OpenPopup("HierarchyGroupPopup");
    }
	
    bool openAddObjectPopup{};
    
    if (ImGui::BeginPopup("HierarchyGroupPopup"))
    {
        if (ImGui::Button("Add Group" ICON_LC_FOLDER))
        {
            SceneGroup newGroup;
            newGroup.id = GenerateSceneGroupId();
            newGroup.name = "Group " + std::to_string(sceneGroups.size());
            newGroup.parentGroupId = aGroupId;
            
            sceneGroup.attachedGroups.insert(newGroup.id);
            sceneGroups.emplace(newGroup.id,newGroup);
            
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

void Wonder::SceneDocument::DisplayHierarchyObject(SceneObjectId aObjectId)
{
    SceneObject& sceneObject = myEditScene.AccessSceneObjects().at(aObjectId);
    const ECS::EntityReference reference = ECS::EntityReference{.headEntityId = aObjectId.id,.prefabObjectId = NULL_PREFAB_OBJECT};
    
    char stringBuffer[256];
	
    sprintf_s(stringBuffer, ICON_LC_BOX " %s", sceneObject.name.c_str());
	
    int treeNodeFlags = ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth
    | ImGuiTreeNodeFlags_Leaf;
    
    bool selected = myObjectSelection.Contains(reference);
    
    if (selected)
    {
        treeNodeFlags |= ImGuiTreeNodeFlags_Selected;
    }
    
    bool open = ImGui::TreeNodeEx(stringBuffer, treeNodeFlags);
	
    bool hovered = ImGui::IsItemHovered();
    myAnyHierarchyObjectHovered |= hovered;
    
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
        }
    }
    
    if (open)
    {
        ImGui::TreePop();
    }
}

void Wonder::SceneDocument::PrepareRenderInfo()
{
    myCameraController.SetSceneCameraInfo(mySceneObjectInfo);
    mySceneObjectInfo.linePoints = myLineGrid.GetLinePoints();
	
    mySceneObjectInfo.instances.ClearInstances();
    mySceneObjectInfo.pointLights.clear();

    AddECSObjectInfo(mySceneObjectInfo,myObjectSelection);
}
