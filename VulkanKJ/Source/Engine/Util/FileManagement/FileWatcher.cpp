#include "FileWatcher.h"

#include <atomic>
#include <mutex>
#include <thread>
#include <unordered_set>

#include "Engine.h"
#include "FileFunctions.h"
#include "FileTypes.h"
#include "Settings.h"
#include "AssetManagement/Loaders/MaterialBuildQueue.h"
#include "Shaders/ShaderCompilation.h"
#include "Shaders/Shaders.h"
#include "Util/Logging/Logging.h"
#include "Util/PostMaster/EventTypes.h"
#include "Util/PostMaster/PostMaster.h"

namespace Wonder::FileWatcher
{
    static std::atomic<bool> localShouldTerminate = false;
    static std::atomic<bool> localHasPendingFileUpdates = false;
    
    static std::thread localFileWatcherThread;
    
    static std::mutex localFileWatcherMutex;
    static std::condition_variable localFileWatcherWaitCondition;
    
    static std::unordered_map<Filepath,long long> localCurrentTimeStamps;
    static std::vector<Filepath> localShadersToRecompile;
    static std::unordered_set<Filepath> localShaderExtensions{".vert", ".frag",".comp"};
    
    static long long localLatestUncompiledShaderTimeStamp{};
    static bool localAllShadersNeedRecompile{};
    static bool hasCheckedAllShadersOnce{};
    
    static void CheckShaderFiles()
    {
        Filepath shaderFolderPath = Wonder::GetSourcePath() / "Engine/Shaders";
        const Filepath spvDirectory = Wonder::GetBinPath() / "Shaders";
        
        for (auto& item : std::filesystem::recursive_directory_iterator(shaderFolderPath))
        {
            Filepath extension = item.path().extension();
            
            if (extension == ".glsl")
            {
                long long fileTimeStamp = FileFunctions::GetFileTimeStamp(item.path());
                long long bruh = localLatestUncompiledShaderTimeStamp;
                if (hasCheckedAllShadersOnce && fileTimeStamp > bruh)
                {
                    localAllShadersNeedRecompile = true;
                    for (auto& timeStamp : localCurrentTimeStamps | std::views::values)
                    {
                        timeStamp = fileTimeStamp;
                    }
                    localLatestUncompiledShaderTimeStamp = fileTimeStamp;
                }
            }
            
            if (localShaderExtensions.contains(extension) == false)
            {
                continue;
            }
            
            Filepath spvFileName = Vulkan::Internal::GetSpvFilename(item.path().filename());
            Filepath spvFilePath = spvDirectory / spvFileName;
            
            long long shaderTimeStamp = FileFunctions::GetFileTimeStamp(item.path());
            
            auto it = localCurrentTimeStamps.find(spvFileName);
            
            if (it != localCurrentTimeStamps.end())
            {
                if (shaderTimeStamp > it->second)
                {
                    localShadersToRecompile.emplace_back(item.path());
                    localCurrentTimeStamps.insert_or_assign(spvFileName,shaderTimeStamp);
                }
                continue;
            }
            localCurrentTimeStamps.insert({spvFileName,shaderTimeStamp});
            
            if (exists(spvFilePath) == false)
            {
                localShadersToRecompile.emplace_back(item.path());
                continue;
            }
            
            long long spvFileStamp = FileFunctions::GetFileTimeStamp(spvFilePath);
            
            if (shaderTimeStamp > spvFileStamp)
            {
                localShadersToRecompile.emplace_back(item.path());
            }
            else
            {
                localLatestUncompiledShaderTimeStamp = std::max(localLatestUncompiledShaderTimeStamp,spvFileStamp);
            }
        }
        
        hasCheckedAllShadersOnce = true;
    }
    
    static void ThreadLoop()
    {
        while (localShouldTerminate == false)
        {
            std::unique_lock<std::mutex> fileWatcherLock(localFileWatcherMutex);
            localFileWatcherWaitCondition.wait(fileWatcherLock, [&]
            {
                return localShouldTerminate || (localHasPendingFileUpdates == false);
            });
            
            if (localShouldTerminate)
            {
                fileWatcherLock.unlock();
                return;
            }
            
            CheckShaderFiles();
            
            fileWatcherLock.unlock();
            if (localShadersToRecompile.empty() == false || localAllShadersNeedRecompile)
            {
                localHasPendingFileUpdates = true;
            }
            else
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }
    }
    
    
    
    void Init()
    {
        localFileWatcherThread = std::thread(ThreadLoop);
    }

    void CheckForUpdates()
    {
        if (localHasPendingFileUpdates == false)
        {
            return;
        }
        
        Engine::GetInstance().WaitForIdle();
        
        std::unique_lock<std::mutex> fileWatcherLock(localFileWatcherMutex);

        const Filepath spvDirectory = Wonder::GetBinPath() / "Shaders";
        
        auto& materials = GetMaterialRegistry().AccessAssetMap();
        
        for (auto& shaderPath : localShadersToRecompile)
        {
            Filepath shaderFileName = shaderPath.filename();
            LOG_INFO("Shader %s needs to be recompiled, re-compiling...", shaderFileName.string().c_str());
            
            Filepath spvFilePath = spvDirectory / Vulkan::Internal::GetSpvFilename(shaderFileName);
            
            if (Vulkan::CompileShader(shaderPath,spvFilePath,Vulkan::GetShaderKind(shaderFileName)))
            {
                ShaderReflection::GetShaderReflectionInfo(shaderPath,true);
                
                Vulkan::ReloadModule(shaderFileName,Engine::GetInstance().GetLogicalDevice(),Vulkan::GetShaderStage(shaderFileName.extension()));
                Tga::StringId shaderId = Tga::StringRegistry::RegisterOrGetString(shaderFileName.string());

                for (uint32_t i = 0; i < materials.size(); i++)
                {
                    auto& material = materials.data()[i];
                    if (material.AccessVertexShaderName() == shaderId || material.AccessFragmentShaderName() == shaderId)
                    {
                        material.AdjustMaterialPushConstantsToReflection();
                        MaterialBuildQueue::AddMaterialToQueue(materials.dataKeys()[i]);
                    }
                }
                
                PostMaster::PublishInstant<ShaderCompileEvent>(ShaderCompileEvent{.shaderName = shaderId});
            }
        }
        
        if (localAllShadersNeedRecompile)
        {
            Vulkan::Internal::CompileAllShaders();
        }
        
        localShadersToRecompile.clear();
        
        localAllShadersNeedRecompile = false;
        localHasPendingFileUpdates = false;
        
        localFileWatcherWaitCondition.notify_all();
    }

    void Destroy()
    {
        localShouldTerminate = true;
        localFileWatcherThread.join();
    }
}
