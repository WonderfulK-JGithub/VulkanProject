#pragma once
#include <nlohmann/json.hpp>

#include "ECS/Components/TransformComponent.h"
#include "ID/IdTypes.h"
#include "Util/Container/FixedString.h"
#include "Util/Container/MappedVector.hpp"
#include "Util/Container/VectorSet.h"
#include "Util/FileManagement/FileTypes.h"

namespace Wonder
{
    struct SceneObject
    {
        Goose::TransformTRS transform;
        Goose::String32 name;
        SceneObjectId id;
        PrefabId prefabId;
    };
    
    struct SceneGroup
    {
        Goose::VectorSet<SceneObjectId> attachedObjects;
        Goose::VectorSet<SceneGroupId> attachedGroups;
        
        Goose::String32 name;
        SceneGroupId id;
        SceneGroupId parentGroupId;
    };
    
    class SceneAsset
    {
    public:
        void Init(const nlohmann::json& aJson);
        void SaveToJson(nlohmann::json& aJson, const char* aName);
        
        static SceneAsset MakeDefault(const char* aName);
        void CreateRootIfMissing();
        
        void LoadAllGroups();
        void SaveGroupFile(SceneGroupId aGroupId);
        void DeleteGroupFile(SceneGroupId aGroupId) const;
        
        Goose::VectorSet<SceneGroupId> GetChangedGroups(const SceneAsset& aOther);
        
        Goose::MappedVector<SceneObjectId,SceneObject>& AccessSceneObjects();
        Goose::MappedVector<SceneGroupId,SceneGroup>& AccessSceneGroups();
        
        const Goose::MappedVector<SceneObjectId,SceneObject>& GetSceneObjects() const;
        const Goose::MappedVector<SceneGroupId,SceneGroup>& GetSceneGroups() const;
        
        SceneGroup& AccessRootSceneGroup();
        
        bool IsLoaded() const;
    private:
        Goose::MappedVector<SceneObjectId,SceneObject> mySceneObjects;
        Goose::MappedVector<SceneGroupId,SceneGroup> mySceneGroups;
        
        SceneGroupId myRootSceneGroupId;
        
        Filepath mySceneDataDirectory;
        SceneId myId;
        
        bool myIsLoaded{};
    };
}

