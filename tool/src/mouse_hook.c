#include "../include/mouse_hook.h"
#include "../include/window.h"
#include "../../shared/include/config.h"

static boolean showing = FALSE;

LRESULT CALLBACK mouseProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    boolean keep_pressed = get_hook_info();
    if (nCode == HC_ACTION)
    {
        const MSLLHOOKSTRUCT *ms = (const MSLLHOOKSTRUCT *)lParam; // mouse data

        switch (wParam)
        {
        case WM_MBUTTONDOWN:
            if (keep_pressed)
                window_show();
            else
            {
                if (showing)
                    window_hide();
                else
                    window_show();
            }
            showing = !showing;
            return 1;

        case WM_MOUSEMOVE:
            if (keep_pressed)
                window_post(WM_APP_WHEEL_MOVE, (WPARAM)(INT_PTR)ms->pt.x, (LPARAM)ms->pt.y);
            break;

        case WM_MBUTTONUP:
            if (keep_pressed)
            {
                window_hide();
                window_post(WM_APP_WHEEL_RELEASED, (WPARAM)(INT_PTR)ms->pt.x, (LPARAM)ms->pt.y);
                showing = !showing;
                return 1;
            }
            break;
        }
    }

    return CallNextHookEx(NULL, nCode, wParam, lParam);
}

void set_showing(boolean value)
{
    showing = value;
}