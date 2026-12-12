#include "../include/mouse_hook.h"
#include "../include/window.h"
#include "../../shared/include/config.h"
#include <stdio.h>

static boolean showing = FALSE;

LRESULT CALLBACK mouseProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    boolean keep_pressed = get_hook_info();
    if (nCode == HC_ACTION)
    {
        if (wParam == WM_MBUTTONDOWN)
        {
            if (showing && !keep_pressed)
                window_hide();
            else
                window_show();
            showing = !showing;
            fflush(stdout);
        }
        else if (wParam == WM_MBUTTONUP)
        {
            if (keep_pressed)
            {
                showing = FALSE;
                window_hide();
            }
        }
    }

    return CallNextHookEx(NULL, nCode, wParam, lParam);
}

void set_showing(boolean value)
{
    showing = value;
}