#include "PhysicsLayers.h"

#include <array>
#include <nlohmann/json.hpp>

#include "Util/ImGuiUtil.h"
#include "Util/StringRegistry.h"
#include "Util/FileManagement/FileFunctions.h"
#include "Util/FileManagement/Settings.h"
#include "Util/Serialization/BinaryBuffer.h"
#include "Util/Serialization/SerializationFunctions.h"

namespace Wonder::PhysicsLayers
{
    constexpr const char* LAYERS_FILE_NAME = "PhysicsLayers.txt";
    constexpr const char* MATRIX_FILE_NAME = "PhysicsMatrix.txt";
    
    static std::vector<Tga::StringId> localLayerNames;
    static LayerCollisionMatrix localCollisionMatrix;
    static LayerIsStaticInfos localIsStaticInfos;
}

std::vector<Tga::StringId>& Wonder::PhysicsLayers::AccessLayerNames()
{
    return localLayerNames;
}

Wonder::PhysicsLayers::LayerCollisionMatrix& Wonder::PhysicsLayers::AccessCollisionMatrix()
{
    return localCollisionMatrix;
}

Wonder::PhysicsLayers::LayerIsStaticInfos& Wonder::PhysicsLayers::AccessIsStaticInfos()
{
    return localIsStaticInfos;
}

void Wonder::PhysicsLayers::LoadLayers()
{
    localLayerNames.resize(MAX_NUMBER_OF_PHYSICS_LAYERS);

    const FilePath layerFilePath = GetEngineAssetPath() / LAYERS_FILE_NAME;

    if (std::filesystem::exists(layerFilePath))
    {
        nlohmann::json layerListJson;
        FileFunctions::LoadFileToJson(layerFilePath, layerListJson);

        int layerIndex = 0;
        for (auto& layerJson : layerListJson)
        {
            localLayerNames[layerIndex] = Tga::StringRegistry::RegisterOrGetString(layerJson["name"]);
            localIsStaticInfos[layerIndex] = layerJson["isStatic"];

            layerIndex++;
        }
    }
    
    //Assigning default
    
    localLayerNames[DEFAULT_DYNAMIC_LAYER] = Tga::StringRegistry::RegisterOrGetString(DEFAULT_DYNAMIC_LAYER_NAME);
    localLayerNames[DEFAULT_STATIC_LAYER] = Tga::StringRegistry::RegisterOrGetString(DEFAULT_STATIC_LAYER_NAME);
    
    localIsStaticInfos[DEFAULT_DYNAMIC_LAYER] = false;
    localIsStaticInfos[DEFAULT_STATIC_LAYER] = true;
    
    const FilePath collisionMatrixPath = GetEngineAssetPath() / MATRIX_FILE_NAME;

    localCollisionMatrix.set(); // This sets all combinations to true by default
    if (exists(collisionMatrixPath))
    {
        BinaryBuffer collisionMaskBuffer;
        std::ifstream input(collisionMatrixPath);
        collisionMaskBuffer.InputFromStream(input);
        Serialization::Base::ReadData(collisionMaskBuffer, localCollisionMatrix);
        input.close();
    }
}

void Wonder::PhysicsLayers::SaveLayers()
{
    nlohmann::json layerListJson;

    const FilePath layerFilePath = GetEngineAssetPath() / LAYERS_FILE_NAME;

    for (uint64_t i = 0; i < 32; ++i)
    {
        layerListJson.push_back({{"name",localLayerNames[i].GetString()},{"isStatic",localIsStaticInfos[i]}});
    }

    FileFunctions::SaveFileFromJson(layerFilePath, layerListJson);

    const FilePath collisionMatrixPath = GetEngineAssetPath() / MATRIX_FILE_NAME;
    BinaryBuffer collisionMaskBuffer;
    Serialization::Base::WriteData(collisionMaskBuffer, localCollisionMatrix);
    std::ofstream outPut(collisionMatrixPath, 
        std::ios::out | std::ios::trunc | std::ios::binary);
    collisionMaskBuffer.OutputToStream(outPut);
    outPut.close();
}

bool Wonder::PhysicsLayers::DoLayersCollide(PhysicsLayer aLayerA, PhysicsLayer aLayerB)
{
    return localCollisionMatrix[aLayerA * MAX_NUMBER_OF_PHYSICS_LAYERS + aLayerB];
}

void Wonder::PhysicsLayers::SetLayerCollision(PhysicsLayer aLayerA, PhysicsLayer aLayerB, bool aShouldCollide)
{
    localCollisionMatrix[aLayerA * MAX_NUMBER_OF_PHYSICS_LAYERS + aLayerB] = aShouldCollide;
    localCollisionMatrix[aLayerB * MAX_NUMBER_OF_PHYSICS_LAYERS + aLayerA] = aShouldCollide;
}

bool Wonder::PhysicsLayers::IsLayerStatic(JPH::ObjectLayer aLayer)
{
    return IsLayerStatic(static_cast<PhysicsLayer>(aLayer));
}

bool Wonder::PhysicsLayers::IsLayerStatic(PhysicsLayer aLayer)
{
    return localIsStaticInfos[aLayer];
}

Wonder::PhysicsLayers::PhysicsLayer Wonder::PhysicsLayers::GetLayerFromName(const Tga::StringId& aStringId)
{
    for (PhysicsLayer i = 0; i < localLayerNames.size(); ++i)
    {
        if (localLayerNames[i] == aStringId)
        {
            return i;
        }
    }
    
    return INVALID_PHYSICS_LAYER;
}

Wonder::PhysicsLayers::PhysicsLayer Wonder::PhysicsLayers::GetLastLayer()
{
    PhysicsLayer lastLayer = 0;
    for (PhysicsLayer i = 0; i < localLayerNames.size(); ++i)
    {
        if (localLayerNames[i].IsEmpty() == false)
        {
            lastLayer = i;
        }
    }

    return lastLayer;
}
