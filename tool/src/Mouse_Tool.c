#include <windows.h>
#include "../include/mouse_hook.h"
#include "../include/window.h"
#include "../../shared/include/config.h"
#include "../../shared/include/logs.h"

int main()
{
    // first, check logs file
    isLogFileUsable();
    openLogsFile();

    const HMODULE MODULE_HANDLE = GetModuleHandle(NULL);

    HHOOK mouseHook = SetWindowsHookExA(
        WH_MOUSE_LL,
        mouseProc,
        MODULE_HANDLE,
        0);

    if (!mouseHook)
    {
        writeLogToFile(errorLogMessages[0]);
        callErrorMessageBox();
        return 1;
    }

    int result_code = window_create(MODULE_HANDLE);
    if (result_code)
    {
        writeLogToFile(errorLogMessages[3]);
        callErrorMessageBox();
        return 4;
    }

    // load everything from JSON
    result_code = open_root();
    if (result_code)
        return result_code;

    result_code = load_applications_path();
    if (result_code)
        return result_code;

    result_code = load_icons();
    if (result_code)
        return result_code;

    result_code = load_colours();
    if (result_code)
        return result_code;

    result_code = load_hook_info();
    if (result_code)
    {
        writeLogToFile(warningLogMessages[2]);
        setWarningFlag(TRUE);
    }

    result_code = load_volume_change_step();
    if (result_code)
    {
        writeLogToFile(warningLogMessages[3]);
        setWarningFlag(TRUE);
    }

    close_root();

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    UnhookWindowsHookEx(mouseHook);

    return 0;
}