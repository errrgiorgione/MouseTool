#include <windows.h>
#include "../include/mouse_hook.h"
#include "../include/window.h"
#include "../../shared/include/config.h"
#include "../../shared/include/logs.h"

int main()
{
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

    int result_code = loadAllFieldsConfiguration();
    if (result_code)
        return result_code;

    result_code = window_create(MODULE_HANDLE);
    if (result_code)
    {
        writeLogToFile(errorLogMessages[3]);
        callErrorMessageBox();
        return 4;
    }

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    UnhookWindowsHookEx(mouseHook);

    return 0;
}