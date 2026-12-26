#include "SceneAsset.h"

#include "AssetRegistry.h"
#include "ID/IdFunctions.h"
#include "Property/PropertySaveAndLoadFunctions.h"

void Wonder::SceneAsset::Init(const nlohmann::json& aJson)
{
    myId = SceneId(aJson[ID_JSON_KEY]);
    mySceneDataDirectory = GetLevelDataPath() / aJson[NAME_JSON_KEY];
    myRootSceneGroupId.id = aJson["myRootSceneGroupId"];
    
    if (std::filesystem::exists(mySceneDataDirectory) == false)
    {
        std::filesystem::create_directory(mySceneDataDirectory);
    }
}

void Wonder::SceneAsset::SaveToJson(nlohmann::json& aJson, const char* aName)
{
    aJson[ID_JSON_KEY] = myId.id;
    aJson[NAME_JSON_KEY] = aName == nullptr ? GetSceneRegistry().GetNameFromID(myId) : aName;
    aJson["myRootSceneGroupId"] = myRootSceneGroupId.id;
}

Wonder::SceneAsset Wonder::SceneAsset::MakeDefault([[maybe_unused]] const char* aName)
{
    SceneAsset asset;
    
    asset.myId = GenerateSceneId();
    
    asset.myRootSceneGroupId = GenerateSceneGroupId();
    
    asset.CreateRootIfMissing();
    
    asset.mySceneDataDirectory = GetLevelDataPath() / aName;
    
    if (exists(asset.mySceneDataDirectory) == false)
    {
        std::filesystem::create_directory(asset.mySceneDataDirectory);
    }
    
    return asset;
}

void Wonder::SceneAsset::CreateRootIfMissing()
{
    if (mySceneGroups.contains(myRootSceneGroupId))
    {
        return;
    }
    
    SceneGroup rootGroup;
    rootGroup.id = myRootSceneGroupId;
    rootGroup.name = "Root";
    mySceneGroups.emplace(rootGroup.id,rootGroup);
}

void Wonder::SceneAsset::LoadAllGroups()
{
    if (exists(mySceneDataDirectory) == false)
    {
        std::filesystem::create_directory(mySceneDataDirectory);
    }
    
    for (auto& file : std::filesystem::recursive_directory_iterator(mySceneDataDirectory))
    {
        nlohmann::json groupJson;
        FileFunctions::LoadFileToJson(file.path(),groupJson);
        
        SceneGroup group;
        group.name = groupJson["name"].get<std::string>();
        group.parentGroupId.id = groupJson["parentGroupId"];
        group.id.id = groupJson["id"];

        for (auto& objectJson : groupJson["attachedObjects"])
        {
            SceneObject object;
            
            object.name = objectJson["name"].get<std::string>();
            object.id.id = objectJson["id"];
            object.prefabId.id = objectJson["prefabId"];
            LoadProperty(object.transform.translation, objectJson, "translation");
            LoadProperty(object.transform.rotation, objectJson, "rotation");
            LoadProperty(object.transform.scale, objectJson, "scale");
            
            if (mySceneObjects.try_emplace(object.id,object) == false)
            {
                LOG_WARNING("Object %s (id %u) exists in more than 1 group",object.name.c_str(),object.id.id);
                continue;
            }
            
            group.attachedObjects.push_back(object.id);
        }
        
        mySceneGroups.emplace(group.id,group);
    }
    
    CreateRootIfMissing();

    for (uint32_t i = 0; i < mySceneGroups.size(); ++i)
    {
        SceneGroup group = mySceneGroups.data()[i];
        
        if (group.id == myRootSceneGroupId)
        {
            continue;
        }
        
        auto parentGroupIt = mySceneGroups.find(group.parentGroupId);
        
        if (parentGroupIt != nullptr)
        {
            parentGroupIt->attachedGroups.push_back(group.id);
        }
        else
        {
            group.parentGroupId = myRootSceneGroupId;
            mySceneGroups.at(myRootSceneGroupId).attachedGroups.push_back(group.id);
        }
    }
    
    myIsLoaded = true;
}

void Wonder::SceneAsset::SaveGroupFile(SceneGroupId aGroupId)
{
    const SceneGroup& group = mySceneGroups.at(aGroupId);
    
    nlohmann::json groupJson;
    groupJson["id"] = group.id.id;
    groupJson["parentGroupId"] = group.parentGroupId.id;
    groupJson["name"] = group.name.c_str();
    {
        groupJson["attachedObjects"] = nlohmann::json::array();
        nlohmann::json& attachedObjectsJson = groupJson["attachedObjects"];

        for (uint32_t i = 0; i < group.attachedObjects.size(); ++i)
        {
            SceneObject& object = mySceneObjects.at(group.attachedObjects[i]);
            
            nlohmann::json objectJson;
            objectJson["name"] = object.name.c_str();
            objectJson["id"] = object.id.id;
            objectJson["prefabId"] = object.prefabId.id;
            SaveProperty(object.transform.translation, objectJson, "translation");
            SaveProperty(object.transform.rotation, objectJson, "rotation");
            SaveProperty(object.transform.scale, objectJson, "scale");
            
            attachedObjectsJson.push_back(objectJson);
        }
    }
    
    Filepath groupPath = mySceneDataDirectory / (std::to_string(aGroupId.id) + SCENE_GROUP_FILE_EXTENSION);
    FileFunctions::SaveFileFromJson(groupPath, groupJson);
}

void Wonder::SceneAsset::DeleteGroupFile(const SceneGroupId aGroupId) const
{
    Filepath groupPath = mySceneDataDirectory / (std::to_string(aGroupId.id) + SCENE_GROUP_FILE_EXTENSION);
    
    if (exists(groupPath))
    {
        std::filesystem::remove(groupPath);
    }
}

Goose::VectorSet<Wonder::SceneGroupId> Wonder::SceneAsset::GetChangedGroups(const SceneAsset& aOther)
{
    Goose::VectorSet<Wonder::SceneGroupId> changedGroups;

    auto areGroupsEqual = [&](const SceneGroup& aGroupSelf,const SceneGroup& aGroupOther)
    {
        if (aGroupSelf.attachedObjects.size() != aGroupOther.attachedObjects.size())
        {
            return false;
        }

        for (uint32_t i = 0; i < aGroupOther.attachedObjects.size(); ++i)
        {
            SceneObjectId objectId = aGroupOther.attachedObjects[i];
            
            if (objectId != aGroupSelf.attachedObjects[i])
            {
                return false;
            }
            
            // Todo: finish the function
        }
        
        return true;
    };
    
    for (uint32_t groupIndex = 0; groupIndex < aOther.mySceneGroups.size(); ++groupIndex)
    {
        Wonder::SceneGroupId groupId = aOther.mySceneGroups.dataKeys()[groupIndex];
        if (mySceneGroups.contains(groupId) == false)
        {
            changedGroups.insert(groupId);
            continue;
        }
        
        auto& groupOther = aOther.mySceneGroups.data()[groupIndex];
        auto& groupSelf = mySceneGroups.data()[groupIndex];
        
        if (groupOther.parentGroupId != groupSelf.parentGroupId)
        {
            changedGroups.insert(groupId);
            changedGroups.insert(groupOther.parentGroupId);
            changedGroups.insert(groupSelf.parentGroupId);
        }

        if (areGroupsEqual(groupOther,groupSelf) == false)
        {
            changedGroups.insert(groupId);
            continue;
        }
    }
    
    return changedGroups;
}

Goose::MappedVector<Wonder::SceneObjectId, Wonder::SceneObject>& Wonder::SceneAsset::AccessSceneObjects()
{
    return mySceneObjects;
}

Goose::MappedVector<Wonder::SceneGroupId, Wonder::SceneGroup>& Wonder::SceneAsset::AccessSceneGroups()
{
    return mySceneGroups;
}

const Goose::MappedVector<Wonder::SceneObjectId, Wonder::SceneObject>& Wonder::SceneAsset::GetSceneObjects() const
{
    return mySceneObjects;
}

const Goose::MappedVector<Wonder::SceneGroupId, Wonder::SceneGroup>& Wonder::SceneAsset::GetSceneGroups() const
{
    return mySceneGroups;
}

Wonder::SceneGroup& Wonder::SceneAsset::AccessRootSceneGroup()
{
    return mySceneGroups.at(myRootSceneGroupId);
}

bool Wonder::SceneAsset::IsLoaded() const
{
    return myIsLoaded;
}
