#include "SceneDocument.h"

#include <imgui_internal.h>
#include <AssetManagement/AssetRegistry.h>
#include <IconFontHeaders/IconsLucide.h>
#include <ID/IdFunctions.h>
#include <Util/ImGuiUtil.h>

#include "EditorGlobals.h"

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
}

void Wonder::SceneDocument::Update([[maybe_unused]] float aDeltaTime)
{
    BaseUpdate();
    
    if (myWasVisibleLastFrame == false)
    {
        return;
    }
    
    ImGui::Begin(myPanelNames[static_cast<uint32_t>(PanelNames::Viewport)].c_str(),nullptr,myWindowFlags);
    ImGui::Text("aa");
    ImGui::End();
    
    ImGui::Begin(myPanelNames[static_cast<uint32_t>(PanelNames::Hierarchy)].c_str(),nullptr,myWindowFlags);
    DisplayHierarchy();
    ImGui::End();
    
    ImGui::Begin(myPanelNames[static_cast<uint32_t>(PanelNames::Properties)].c_str(),nullptr,myWindowFlags);
    ImGui::Text("aa");
    ImGui::End();
}

void Wonder::SceneDocument::Close()
{
}

void Wonder::SceneDocument::Save()
{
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

void Wonder::SceneDocument::DisplayHierarchy()
{
    DisplayHierarchyGroup(myEditScene.AccessRootSceneGroup().id);
}

void Wonder::SceneDocument::DisplayHierarchyGroup(SceneGroupId aGroupId)
{
    auto& sceneGroups = myEditScene.AccessSceneGroups();
    SceneGroup& sceneGroup = sceneGroups.at(aGroupId);
    
    ImGuiUtil::IdScope idScope{aGroupId.id};
    
    char stringBuffer[256];
	
    sprintf_s(stringBuffer, ICON_LC_FOLDER " %s", sceneGroup.name.c_str());
	
    int treeNodeFlags = ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
    
    bool open = ImGui::TreeNodeEx(stringBuffer, treeNodeFlags);
	
    bool hovered = ImGui::IsItemHovered();
    myAnyHierarchyElementHovered |= hovered;
    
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
            newObject.name = nameInput;
            newObject.prefabId = prefabToAdd;
            
            sceneGroup.attachedObjects.insert(newObject.id);
            myEditScene.AccessSceneObjects().emplace(newObject.id,newObject);
            
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::EndDisabled();
        
        ImGui::EndPopup();
    }
}

void Wonder::SceneDocument::DisplayHierarchyObject(SceneObjectId aObjectId)
{
    SceneObject& sceneObject = myEditScene.AccessSceneObjects().at(aObjectId);
    
    char stringBuffer[256];
	
    sprintf_s(stringBuffer, ICON_LC_BOX " %s", sceneObject.name.c_str());
	
    int treeNodeFlags = ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth
    | ImGuiTreeNodeFlags_Leaf;
    
    bool open = ImGui::TreeNodeEx(stringBuffer, treeNodeFlags);
	
    bool hovered = ImGui::IsItemHovered();
    myAnyHierarchyElementHovered |= hovered;
    
    if (open)
    {
        ImGui::TreePop();
    }
}
