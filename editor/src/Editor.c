#include <windows.h>
#include "../include/form.h"
#include "../../shared/include/config.h"
#include "../../shared/include/logs.h"

int main()
{
    isLogFileUsable();
    openLogsFile();

    int result_code = loadAllFieldsConfiguration();
    if (result_code)
        return result_code;

    result_code = create_window(GetModuleHandle(NULL));
    if (result_code)
    {
        writeLogToFile(errorLogMessages[3]);
        callErrorMessageBox();
        return 4;
    }

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}