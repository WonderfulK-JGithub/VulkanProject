#pragma once
#include <cstdint>

namespace GameLoop
{
    enum class GameLoopPhase : uint8_t
    {
        SceneStart, Update, FixedUpdate, LateUpdate, RenderSubmit, Shutdown, Count
    };
    
    typedef void(*GameLoopSystem)();
}
