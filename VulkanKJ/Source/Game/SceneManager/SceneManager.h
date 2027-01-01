#pragma once
#include <Id/IdTypes.h>

namespace Wonder
{
    class SceneManager
    {
    public:
        SceneManager();
        static SceneManager& GetInstance();
        
        void AwakeCheck();
        void DestroyCheck();
        
        void ClearScene();
        void LoadScene(SceneId aSceneId);
        
        void AddDebugTab();
    };
}
