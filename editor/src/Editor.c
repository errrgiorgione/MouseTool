#include <windows.h>
#include "../include/form.h"
#include "../../shared/include/config.h"
#include "../../shared/include/logs.h"

int main()
{
    // load everything from JSON
    int result_code = open_root();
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

    // proceed with the window creation
    create_window(GetModuleHandle(NULL));

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}