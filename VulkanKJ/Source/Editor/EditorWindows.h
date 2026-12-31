#pragma once
#include <cstdint>
#include <Util/Flags.h>

namespace Wonder
{
    enum EditorWindowType : uint16_t
    {
        EditorWindowType_PhysicsLayers = BIT(0),
    };
    
    void DisplayOpenWindows();
    void OpenWindow(EditorWindowType aWindowType);
}
