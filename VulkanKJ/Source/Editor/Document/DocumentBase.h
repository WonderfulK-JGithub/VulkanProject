#pragma once
#include <Command/CommandManager.h>
#include <Util/StringRegistry.h>
#include <Util/FileManagement/FileTypes.h>
#include <imgui/imgui.h>
#include <Util/Flags.h>

namespace Wonder
{
    enum PanelFlag
    {
        PanelFlag_Hovered = BIT(0),
        PanelFlag_Focused = BIT(1),
        PanelFlag_Visible = BIT(2),
        PanelFlag_Hoverable = BIT(3),
    };
    
    class DocumentBase
    {
    public:
        virtual ~DocumentBase() = default;
        virtual void Init(const Filepath& aFilePath) = 0;
        virtual void Update(float aDeltaTime) = 0;
        virtual void Close() = 0;
        virtual void Save() = 0;
    
        Tga::StringId GetImGuiName() const;
        bool WasVisibleLastFrame() const;
        bool ShouldClose() const;
    
        void GenerateDocks();
    protected:
        virtual void GenerateSubDocks() = 0;
    
        void BaseUpdate();

        bool IsVisible() const;
    
        void DisplayClosePopUp();
        void SetPanelInfo(Flags<PanelFlag>& aInfo) const;

        static constexpr const char* CLOSE_DOCUMENT_POPUP = "Close document?";
    
        CommandManager myCommandManager;
        
        std::vector<std::string> myPanelNames;
        std::vector<Flags<PanelFlag>> myPanelInfos;

        Tga::StringId myImGuiName;
        Filepath myFilePath;

        bool myIsVisible           = false;
        bool myWasVisibleLastFrame = true;
        bool myShouldClose         = false;
        bool myShowClosePopup      = false;
    };
}


