#include "ProjectRunControls.h"

#include <Windows.h>
#include "Util/StringUtils.h"

namespace ProjectRunControls
{
    static STARTUPINFO si{};
    static PROCESS_INFORMATION pi{};
    static bool hasLaunchedGame = false;
}



void ProjectRunControls::StartGame(const char* aArgs)
{
    if (hasLaunchedGame)
    {
        if (pi.hProcess && TerminateProcess(pi.hProcess, WM_CLOSE))
        {
            if (WaitForSingleObject(pi.hProcess, 1000) == WAIT_OBJECT_0)
            {
                CloseHandle(pi.hProcess);
                CloseHandle(pi.hThread);
                ZeroMemory(&si, sizeof(si));
                ZeroMemory(&pi, sizeof(pi));
                hasLaunchedGame = false;
            }
        }
    }

    {
        int result = 0;
        //if (ImGui::GetIO().KeyShift) {
        //result = Editor::MSBuild("../Game.sln");
        //}
        if (result == 0) {
            ZeroMemory(&si, sizeof(si));
            ZeroMemory(&pi, sizeof(pi));
            si.cb = sizeof(si);
#ifdef _DEBUG
            const std::string exe = "Game_Launcher_Debug.exe";
            const wchar_t* exe_path = TEXT("..\\Bin\\Game_Launcher_Debug.exe");
#else
            const std::string exe = "Game_Launcher_Release.exe";
            const wchar_t* exe_path = TEXT("..\\Bin\\Game_Launcher_Release.exe");
#endif
            const std::string cmdline = exe + " " +  aArgs;
            const std::wstring cmdline_w = Goose::StringUtils::string_cast<std::wstring>(cmdline);

            // note: CreateProcess second argument is the FULL commandline, so to get argv[1] in GameMain to
            // correspond to the path to a scene we MUST see the second argument as the full argv in GameMain
            bool createResult = CreateProcess(exe_path, const_cast<LPWSTR>(cmdline_w.c_str()), NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi);
            if (createResult)
            {
                hasLaunchedGame = true;
            }
        }
    }
}
