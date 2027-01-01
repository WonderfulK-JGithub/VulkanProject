#include "SceneManager.h"

#include <imgui.h>
#include <AssetManagement/AssetRegistry.h>
#include <ECS/ECSInstance.h>
#include <ECS/ECSLoading.h>
#include <ECS/ECSUtil.h>
#include <ECS/Entity.h>
#include <ECS/Components/TagComponents.h>
#include <Id/IdTypes.h>
#include <Physics/PhysicsWorld.h>
#include <StateStack/StateStack.h>
#include <Util/DebugUtilities.h>
#include <Util/ImGuiUtil.h>

namespace Wonder
{
    static SceneManager* localSceneManager;
}

Wonder::SceneManager::SceneManager()
{
    localSceneManager = this;
}

Wonder::SceneManager& Wonder::SceneManager::GetInstance()
{
    return *localSceneManager;
}

void Wonder::SceneManager::AwakeCheck()
{
    PhysicsWorld::GetInstance().RegisterNewPhysicsEntities();
    StateStack::GetInstance().PhaseUpdate(GameLoop::GameLoopPhase::AwakeCheck);
    
    RemoveAllComponents<ECS::Awoken>();
    ECS::Entity::FlushFutureRemovedComponents();
}

void Wonder::SceneManager::DestroyCheck()
{
    PhysicsWorld::GetInstance().DeregisterDestroyedEntities();
    StateStack::GetInstance().PhaseUpdate(GameLoop::GameLoopPhase::DestroyCheck);
}

void Wonder::SceneManager::ClearScene()
{
    ECS::DeleteAllEntities();
    
    ECS::Entity::FlushFuturesAdd();
    
    DestroyCheck();
    
    ECS::Entity::FlushFutureRemove();
}

void Wonder::SceneManager::LoadScene(SceneId aSceneId)
{
    ClearScene();
    
    ECS::LoadSceneToECS(GetSceneRegistry().AccessAssetFromID(aSceneId));
    
    ECS::Entity::FlushFuturesAdd();
    
    AwakeCheck();
    
    StateStack::GetInstance().PhaseUpdate(GameLoop::GameLoopPhase::SceneStart);
}

void Wonder::SceneManager::AddDebugTab()
{
    static SceneId sceneToLoad = NULL_SCENE;
    
    if (DebugUtilities::BeginDebugTabItem("Scene Manager"))
    {
        ImGui::TextUnformatted("Scene To Load");
        ImGui::SameLine(150.f);
        ImGuiUtil::DisplaySceneReferenceEdit(sceneToLoad);
    
        auto& sceneRegistry = GetSceneRegistry();
    
        ImGui::BeginDisabled(sceneRegistry.AssetExists(sceneToLoad) == false);
    
        if (ImGui::Button("Load"))
        {
            LoadScene(sceneToLoad);
        }
    
        ImGui::EndDisabled();
    }
    
    DebugUtilities::EndDebugTabItem();
}
