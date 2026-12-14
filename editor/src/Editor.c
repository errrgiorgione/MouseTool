#include <windows.h>
#include "../include/form.h"
#include "../../shared/include/config.h"

int main()
{
    int result_code = loadAllFieldsConfiguration();
    if (result_code)
        return result_code;

    create_window(GetModuleHandle(NULL));

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}