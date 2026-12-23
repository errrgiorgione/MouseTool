#include <windows.h>
#include <windowsx.h>
#include <stdio.h>
#include "../include/window.h"
#include "../../shared/include/ellipse_points.h"
#include "../include/launcher.h"
#include "../include/mouse_hook.h"
#include "../include/volume.h"
#include "../../shared/include/config.h"
#include "../../shared/include/logs.h"
#include "../../shared/include/side_button.h"
#include "../../shared/include/ipc.h"
#include "../../shared/include/resource.h"

#define WM_APP_SYSTEM_TRAY_ICON_CLICK (WM_APP + 13)

#define EDITOR_CALL_ID 100
#define RELOAD_TOOL_ID 101
#define CLOSE_TOOL_ID 102

static HWND neWindowHwnd = NULL;
static HRGN increase_volume_region = 0, lower_volume_region = 0, power_button_region = 0, keyboard_button_region = 0, mute_volume_region = 0, settings_button_region = 0;
static HRGN circle_top_side_region = 0, circle_right_side_region = 0, circle_bottom_side_region = 0, circle_left_side_region = 0;
static short int highlighted_side = -1; // 0 = bottom, 1 = left, 2 = top, 3 = right, 4 = increase volume button, 5 = lower volume button, 6/7 = power/restart button, 8 = keyboard button, 9/10 = mute / unmute volume button, 11 = settings button
static POINT ellipse_sides_points[ELLIPSE_SIDES][NUM_POLYGON_POINTS];
static int window_width, window_height;
static double ellipses_x_center, ellipses_y_center;
static double inner_ellipse_half_width, inner_ellipse_half_height, outer_ellipse_half_width, outer_ellipse_half_height;
struct GDIObjectsCoordinates
{
    int ivx1;
    int ivx2;
    int ivy1;
    int ivy2;
    int lvx1;
    int lvx2;
    int lvy1;
    int lvy2;
    int mvx1;
    int mvx2;
    int mvy1;
    int mvy2;
    int pbx1;
    int pbx2;
    int pby1;
    int pby2;
    int kbx1;
    int kbx2;
    int kby1;
    int kby2;
    int sbx1;
    int sbx2;
    int sby1;
    int sby2;

    int wix;
    int wiy;
    int bix;
    int biy;
};
static struct GDIObjectsCoordinates GDIOC;
static int g_taskbar_created;
static NOTIFYICONDATA nid = {0};

void paint(HWND);
static void calculateGDIObjsCoordinates()
{
    GDIOC.ivx1 = calculateValueFromPercentage(4, true, window_width, window_height);
    GDIOC.ivx2 = calculateValueFromPercentage(14, true, window_width, window_height);
    GDIOC.ivy1 = calculateValueFromPercentage(25, false, window_width, window_height);
    GDIOC.ivy2 = calculateValueFromPercentage(38, false, window_width, window_height);

    GDIOC.lvx1 = calculateValueFromPercentage(4, true, window_width, window_height);
    GDIOC.lvx2 = calculateValueFromPercentage(14, true, window_width, window_height);
    GDIOC.lvy1 = calculateValueFromPercentage(43, false, window_width, window_height);
    GDIOC.lvy2 = calculateValueFromPercentage(56, false, window_width, window_height);

    GDIOC.mvx1 = calculateValueFromPercentage(4, true, window_width, window_height);
    GDIOC.mvx2 = calculateValueFromPercentage(14, true, window_width, window_height);
    GDIOC.mvy1 = calculateValueFromPercentage(60, false, window_width, window_height);
    GDIOC.mvy2 = calculateValueFromPercentage(73, false, window_width, window_height);

    GDIOC.pbx1 = calculateValueFromPercentage(90, true, window_width, window_height);
    GDIOC.pbx2 = calculateValueFromPercentage(100, true, window_width, window_height);
    GDIOC.pby1 = calculateValueFromPercentage(25, false, window_width, window_height);
    GDIOC.pby2 = calculateValueFromPercentage(38, false, window_width, window_height);

    GDIOC.kbx1 = calculateValueFromPercentage(90, true, window_width, window_height);
    GDIOC.kbx2 = calculateValueFromPercentage(100, true, window_width, window_height);
    GDIOC.kby1 = calculateValueFromPercentage(43, false, window_width, window_height);
    GDIOC.kby2 = calculateValueFromPercentage(56, false, window_width, window_height);

    GDIOC.sbx1 = calculateValueFromPercentage(90, true, window_width, window_height);
    GDIOC.sbx2 = calculateValueFromPercentage(100, true, window_width, window_height);
    GDIOC.sby1 = calculateValueFromPercentage(60, false, window_width, window_height);
    GDIOC.sby2 = calculateValueFromPercentage(73, false, window_width, window_height);

    GDIOC.wix = (GDIOC.ivx2 - GDIOC.ivx1) / 2 + GDIOC.ivx1 - (ICONS_WIDTH / 2);
    GDIOC.wiy = calculateValueFromPercentage(85, false, window_width, window_height);
    GDIOC.bix = (GDIOC.pbx2 - GDIOC.pbx1) / 2 + GDIOC.pbx1 - (ICONS_WIDTH / 2);
    GDIOC.biy = calculateValueFromPercentage(85, false, window_width, window_height);
}

static bool isMuted()
{
    bool b;
    volume_get(NULL, &b);
    return b;
}
static HANDLE getMutedIcon()
{
    bool b = isMuted();

    /*
    If volume is muted, the button on the UI must show 'Unmute'
    otherwise, it must show 'Mute'
    */
    if (b)
        return get_icon(10);
    return get_icon(9);
}
static COLORREF getMutedColour()
{
    bool b = isMuted();
    if (b)
        return get_colour(10);
    return get_colour(9);
}
static HANDLE getPowerButtonIcon()
{
    bool b = get_power_button_action();
    // if b is TRUE, the power button turns off the device (ID 6), otherwise it restarts it (ID 7)
    if (b)
        return get_icon(6);
    else
        return get_icon(7);
}
static COLORREF getPowerButtonColour()
{
    bool b = get_power_button_action();
    // if b is TRUE, the power button turns off the device (ID 6), otherwise it restarts it (ID 7)
    if (b)
        return get_colour(6);
    else
        return get_colour(7);
}
static int getBatteryLevel()
{
    SYSTEM_POWER_STATUS sps;
    if (!GetSystemPowerStatus(&sps))
    {
        char logMessage[LEN_LOG_MESSAGES];
        snprintf(logMessage, LEN_LOG_MESSAGES, "%s %u\n", warningLogMessages[15], GetLastError());
        writeLogToFile(logMessage);
        return 6; // unknown battery status icon
    }

    if (sps.BatteryFlag == 255)
        return 6; // unknown battery status icon
    else if (sps.ACLineStatus)
        return 4; // charging icon
    else if (sps.BatteryFlag & 128)
        return 5; // no battery icon
    else if (sps.BatteryFlag & 8)
        return 4; // charging icon
    else if (sps.BatteryFlag & 4)
        return 0; // critical battery icon
    else if (sps.BatteryFlag & 2)
        return 1; // low battery icon
    else if (sps.BatteryFlag == 0)
        return 2; // medium battery icon
    else if (sps.BatteryFlag & 1)
        return 3; // high battery icon
    else
        return 6; // unknown battery status icon
}

static void window_layout()
{
    const int WINDOW_WIDTH_PERCENTUAL = 28, WINDOW_HEIGHT_PERCENTUAL = 36;
    const int BOTTOM_Y_MARGIN = calculateValueFromPercentage(14, false, window_width, window_height);
    const int SCREEN_WIDTH = GetSystemMetrics(SM_CXSCREEN);
    const int SCREEN_HEIGHT = GetSystemMetrics(SM_CYSCREEN);

    window_width = SCREEN_WIDTH * WINDOW_WIDTH_PERCENTUAL / 100;
    window_height = SCREEN_HEIGHT * WINDOW_HEIGHT_PERCENTUAL / 100;
    const int window_x_offset = (SCREEN_WIDTH - window_width) / 2;
    const int window_y_offset = SCREEN_HEIGHT - window_height - BOTTOM_Y_MARGIN;

    SetWindowPos(neWindowHwnd, HWND_TOPMOST,
                 window_x_offset, window_y_offset,
                 window_width, window_height,
                 SWP_NOACTIVATE);

    createEllipseRegions(&ellipses_x_center, &ellipses_y_center, &inner_ellipse_half_width, &inner_ellipse_half_height, &outer_ellipse_half_width, &outer_ellipse_half_height,
                         window_width, window_height, ellipse_sides_points, 16, 22, 30, 41, 10, 0, 0);
    calculateGDIObjsCoordinates();

    circle_top_side_region = circle_right_side_region = circle_bottom_side_region = circle_left_side_region = 0;
    increase_volume_region = lower_volume_region = power_button_region = keyboard_button_region = mute_volume_region = settings_button_region = 0;
}
static void setSystemTrayIcon()
{
    nid.cbSize = sizeof(NOTIFYICONDATA);
    nid.hWnd = neWindowHwnd;
    nid.uID = 1;

    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;

    nid.uCallbackMessage = WM_APP_SYSTEM_TRAY_ICON_CLICK;
    nid.hIcon = (HICON)LoadImageA(GetModuleHandle(NULL), MAKEINTRESOURCEA(IDI_APP), IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR);

    strcpy(nid.szTip, "Mouse Tool");
}
static void showSystemTrayIcon()
{
    Shell_NotifyIcon(NIM_ADD, &nid);
}
static void createSystemTrayMenu()
{
    HMENU hMenu = CreatePopupMenu();
    AppendMenuA(hMenu, MF_STRING, EDITOR_CALL_ID, "Call Editor");
    AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuA(hMenu, MF_STRING, RELOAD_TOOL_ID, "Reload tool");
    AppendMenuA(hMenu, MF_STRING, CLOSE_TOOL_ID, "Close tool");
    AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);

    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(neWindowHwnd);
    int clickedId = TrackPopupMenu(hMenu, TPM_LEFTBUTTON | TPM_BOTTOMALIGN | TPM_RETURNCMD, pt.x, pt.y, 0, neWindowHwnd, NULL);
    PostMessage(neWindowHwnd, WM_NULL, 0, 0);
    DestroyMenu(hMenu);

    switch (clickedId)
    {
    case EDITOR_CALL_ID:
        callEditor();
        break;
    case RELOAD_TOOL_ID:
        window_hide();
        set_showing(FALSE);
        loadAllFieldsConfiguration();
        break;
    case CLOSE_TOOL_ID:
        exit(0);
        break;
    default:
        break;
    }
}

static void setHighlightSide(HWND hwnd, int x, int y)
{
    TRACKMOUSEEVENT tme = {0};
    tme.cbSize = sizeof(tme);
    tme.dwFlags = TME_LEAVE;
    tme.hwndTrack = hwnd;
    TrackMouseEvent(&tme);

    if (PtInRegion(circle_bottom_side_region, x, y))
        highlighted_side = 0;
    else if (PtInRegion(circle_left_side_region, x, y))
        highlighted_side = 1;
    else if (PtInRegion(circle_top_side_region, x, y))
        highlighted_side = 2;
    else if (PtInRegion(circle_right_side_region, x, y))
        highlighted_side = 3;
    else if (PtInRegion(increase_volume_region, x, y))
        highlighted_side = 4;
    else if (PtInRegion(lower_volume_region, x, y))
        highlighted_side = 5;
    else if (PtInRegion(power_button_region, x, y))
        highlighted_side = 6; // 7 included for restart action
    else if (PtInRegion(keyboard_button_region, x, y))
        highlighted_side = 8;
    else if (PtInRegion(mute_volume_region, x, y))
        highlighted_side = 9; // 10 included for unmute action
    else if (PtInRegion(settings_button_region, x, y))
        highlighted_side = 11;
}
LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    POINT mouseCoords;
    if (g_taskbar_created != 0 && msg == g_taskbar_created) // can't stay in switch-case statement because the message number isn't a compile-time constant
    {
        showSystemTrayIcon();
        return 0;
    }

    switch (msg)
    {
    case WM_PAINT:
        paint(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_DISPLAYCHANGE:
        window_hide(); // if it's already open, hide it
        window_layout();
        return 0;
    case WM_MOUSEMOVE:
        mouseCoords.x = (LONG)GET_X_LPARAM(lp);
        mouseCoords.y = (LONG)GET_Y_LPARAM(lp);

        setHighlightSide(hwnd, mouseCoords.x, mouseCoords.y);
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    case WM_MOUSELEAVE:
        highlighted_side = -1;
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    case WM_LBUTTONDOWN:
        mouseCoords.x = (LONG)GET_X_LPARAM(lp);
        mouseCoords.y = (LONG)GET_Y_LPARAM(lp);

        if (PtInRegion(increase_volume_region, mouseCoords.x, mouseCoords.y))
            changeMasterVolume(TRUE);
        else if (PtInRegion(lower_volume_region, mouseCoords.x, mouseCoords.y))
            changeMasterVolume(FALSE);
        else if (PtInRegion(power_button_region, mouseCoords.x, mouseCoords.y))
        {
            if (get_power_button_trigger()) // single-click
                powerButtonAction();
        }
        else if (PtInRegion(mute_volume_region, mouseCoords.x, mouseCoords.y))
            toggleMasterVolume();
        else if (PtInRegion(keyboard_button_region, mouseCoords.x, mouseCoords.y))
            openKeyboard();
        else if (PtInRegion(circle_bottom_side_region, mouseCoords.x, mouseCoords.y))
            callApplication(0);
        else if (PtInRegion(circle_left_side_region, mouseCoords.x, mouseCoords.y))
            callApplication(1);
        else if (PtInRegion(circle_top_side_region, mouseCoords.x, mouseCoords.y))
            callApplication(2);
        else if (PtInRegion(circle_right_side_region, mouseCoords.x, mouseCoords.y))
            callApplication(3);
        else if (PtInRegion(settings_button_region, mouseCoords.x, mouseCoords.y))
            callEditor();

        /*
        If the click happened OUTSIDE the power_button_region OR it happened inside that region AND the power button is set to trigger with only one click,
        then hide the tool when a single click event happens.

        If the click happened inside that region and the power button is set to trigger with a double click, then run the WM_LBUTTONDBLCLK event
        */
        if (!PtInRegion(power_button_region, mouseCoords.x, mouseCoords.y) || (PtInRegion(power_button_region, mouseCoords.x, mouseCoords.y) && get_power_button_trigger()))
        {
            window_hide();
            set_showing(FALSE);
        }
        return 0;
    case WM_LBUTTONDBLCLK:
        mouseCoords.x = (LONG)GET_X_LPARAM(lp);
        mouseCoords.y = (LONG)GET_Y_LPARAM(lp);

        // only btn that might be triggered with a double click
        if (PtInRegion(power_button_region, mouseCoords.x, mouseCoords.y))
        {
            if (!get_power_button_trigger()) // double-click
            {
                powerButtonAction();
                window_hide();
                set_showing(FALSE);
            }
        }
        return 0;
    case WM_APP_WHEEL_MOVE:
    {
        POINT p = {(int)(INT_PTR)wp, (int)lp};
        ScreenToClient(hwnd, &p);
        setHighlightSide(hwnd, p.x, p.y);
        return 0;
    }
    case WM_APP_WHEEL_RELEASED:
        highlighted_side = -1;
        window_hide();
        return 0;
    case WM_APP_RELOAD_JSON:
        highlighted_side = -1;
        window_hide();
        loadAllFieldsConfiguration();
        return 0;
    case WM_APP_SYSTEM_TRAY_ICON_CLICK:
        if (LOWORD(lp) == WM_LBUTTONUP)
            createSystemTrayMenu();
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wp, lp);
}
void window_post(UINT msg, WPARAM wp, LPARAM lp)
{
    if (neWindowHwnd)
        PostMessage(neWindowHwnd, msg, wp, lp);
}

int window_create(HINSTANCE inst)
{
    WNDCLASS wc = {0};

    wc.lpfnWndProc = windowProc;
    wc.hInstance = inst;
    wc.lpszClassName = MOUSE_TOOL_CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = (HICON)LoadImageA(inst, MAKEINTRESOURCEA(IDI_APP), IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR);
    wc.style = CS_DBLCLKS;

    RegisterClass(&wc);

    // calculate bottom center of screen and window size
    const int WINDOW_WIDTH_PERCENTUAL = 28, WINDOW_HEIGHT_PERCENTUAL = 36;
    const int BOTTOM_Y_MARGIN = calculateValueFromPercentage(14, false, window_width, window_height);
    const int SCREEN_WIDTH = GetSystemMetrics(SM_CXSCREEN);
    const int SCREEN_HEIGHT = GetSystemMetrics(SM_CYSCREEN);

    window_width = SCREEN_WIDTH * WINDOW_WIDTH_PERCENTUAL / 100;
    window_height = SCREEN_HEIGHT * WINDOW_HEIGHT_PERCENTUAL / 100;
    const int window_x_offset = (SCREEN_WIDTH - window_width) / 2;
    const int window_y_offset = SCREEN_HEIGHT - window_height - BOTTOM_Y_MARGIN;

    neWindowHwnd = CreateWindowEx(
        WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW,
        MOUSE_TOOL_CLASS_NAME,
        "Mouse tool window",
        WS_POPUP,
        window_x_offset, window_y_offset, window_width, window_height,
        NULL,
        NULL,
        inst,
        NULL);
    if (neWindowHwnd == NULL)
        return 1;

    SetLayeredWindowAttributes(neWindowHwnd, RGB(0, 0, 0), 0, LWA_COLORKEY);
    ShowWindow(neWindowHwnd, SW_HIDE); // make sure that it always starts as hidden

    createEllipseRegions(&ellipses_x_center, &ellipses_y_center, &inner_ellipse_half_width, &inner_ellipse_half_height, &outer_ellipse_half_width, &outer_ellipse_half_height,
                         window_width, window_height, ellipse_sides_points, 16, 22, 30, 41, 10, 0, 0);
    calculateGDIObjsCoordinates();

    // icon in System Tray
    // this might fail as the tool might run before the taskbar is completely created, this is handled in WindowProc
    g_taskbar_created = RegisterWindowMessageA("TaskbarCreated");
    ChangeWindowMessageFilterEx(neWindowHwnd, g_taskbar_created, MSGFLT_ALLOW, NULL);
    setSystemTrayIcon();
    showSystemTrayIcon();

    return 0;
}

void window_show()
{
    ShowWindow(neWindowHwnd, SW_SHOW);
}
void window_hide()
{
    ShowWindow(neWindowHwnd, SW_HIDE);
}

void paint(HWND hwnd)
{
    PAINTSTRUCT window;
    HDC hdc = BeginPaint(hwnd, &window);

    RECT client;
    GetClientRect(hwnd, &client);
    int width = client.right - client.left;
    int height = client.bottom - client.top;

    /*
    As the transparency obtained by SetLayeredWindowAttributes and FillRect causes flickering, we draw everything on a non-visible buffer and then
    copy it to the visible window.
    */
    HDC mem_hdc = CreateCompatibleDC(hdc);
    HBITMAP mem_bitmap = CreateCompatibleBitmap(hdc, width, height);
    HBITMAP old_bitmap = (HBITMAP)SelectObject(mem_hdc, mem_bitmap);

    HBRUSH bg = CreateSolidBrush(RGB(0, 0, 0)); // color-key to get transparency
    FillRect(mem_hdc, &client, bg);
    DeleteObject(bg);

    COLORREF DEFAULT_COLOUR = RGB(255, 255, 255);
    COLORREF BLACK_COLOUR = RGB(1, 1, 1);

    // draw the main 4 buttons
    HRGN circle_sides_regions[] = {circle_bottom_side_region, circle_left_side_region, circle_top_side_region, circle_right_side_region};

    // the distance is calculate between the center of the ellipses and the top border of the icons
    int icon_distance_from_center_x_axis = (abs(outer_ellipse_half_width - inner_ellipse_half_width) / 2 + inner_ellipse_half_width);
    int icon_distance_from_center_y_axis = (abs(outer_ellipse_half_height - inner_ellipse_half_height) / 2 + inner_ellipse_half_height);
    int side;

    for (side = 1; side <= ELLIPSE_SIDES; side++)
    {
        COLORREF c = (highlighted_side == side - 1) ? get_colour(side - 1) : DEFAULT_COLOUR;
        SelectObject(mem_hdc, GetStockObject(DC_BRUSH));
        SetDCBrushColor(mem_hdc, c);

        HPEN hPen = CreatePen(PS_SOLID, 1, BLACK_COLOUR); // GDI object's border
        HPEN hOldPen = SelectObject(mem_hdc, hPen);

        Polygon(mem_hdc, ellipse_sides_points[side - 1], NUM_POLYGON_POINTS);

        SelectObject(mem_hdc, hOldPen);
        DeleteObject(hPen);

        if (!circle_sides_regions[side - 1])
            circle_sides_regions[side - 1] = CreatePolygonRgn(ellipse_sides_points[side - 1], NUM_POLYGON_POINTS, ALTERNATE);

        HICON icon = get_icon(side - 1);
        switch (side)
        {
        case 1: // bottom
            DrawIcon(mem_hdc, ellipses_x_center - ((int)(ICONS_WIDTH / 2)), ellipses_y_center + icon_distance_from_center_y_axis - (int)(ICONS_HEIGHT / 2), icon);
            break;
        case 3: // top
            DrawIcon(mem_hdc, ellipses_x_center - ((int)(ICONS_WIDTH / 2)), ellipses_y_center - icon_distance_from_center_y_axis - (int)(ICONS_HEIGHT / 2), icon);
            break;
        case 2: // left
            DrawIcon(mem_hdc, ellipses_x_center - icon_distance_from_center_x_axis - (int)(ICONS_WIDTH / 2), ellipses_y_center - ((int)(ICONS_HEIGHT / 2)), icon);
            break;
        case 4: // right
            DrawIcon(mem_hdc, ellipses_x_center + icon_distance_from_center_x_axis - (int)(ICONS_WIDTH / 2), ellipses_y_center - ((int)(ICONS_HEIGHT / 2)), icon);
            break;
        }
    }
    // makes the new PolygonRgns global
    circle_bottom_side_region = circle_sides_regions[0];
    circle_left_side_region = circle_sides_regions[1];
    circle_top_side_region = circle_sides_regions[2];
    circle_right_side_region = circle_sides_regions[3];

    // constant for all the following buttons
    // we can use any button as they're all the same size
    const int X_ICON_OFFSET = (int)((GDIOC.ivx2 - GDIOC.ivx1 - ICONS_WIDTH) / 2);
    const int Y_ICON_OFFSET = (int)((GDIOC.ivy2 - GDIOC.ivy1 - ICONS_HEIGHT) / 2);
    const int BORDER_THICKNESS = 1;

    // draw the increase volume button
    const int INCREASE_VOLUME_BUTTON_ID = 4;
    drawSideButton(GDIOC.ivx1, GDIOC.ivy1, GDIOC.ivx2, GDIOC.ivy2, X_ICON_OFFSET, Y_ICON_OFFSET, BORDER_THICKNESS,
                   (highlighted_side == INCREASE_VOLUME_BUTTON_ID), (increase_volume_region != NULL), TRUE, mem_hdc, DEFAULT_COLOUR, get_colour(INCREASE_VOLUME_BUTTON_ID),
                   CLR_INVALID, get_icon(INCREASE_VOLUME_BUTTON_ID), &increase_volume_region);

    // draw the lower volume button
    const int LOWER_VOLUME_BUTTON_ID = 5;
    drawSideButton(GDIOC.lvx1, GDIOC.lvy1, GDIOC.lvx2, GDIOC.lvy2, X_ICON_OFFSET, Y_ICON_OFFSET, BORDER_THICKNESS,
                   (highlighted_side == LOWER_VOLUME_BUTTON_ID), (lower_volume_region != NULL), TRUE, mem_hdc, DEFAULT_COLOUR, get_colour(LOWER_VOLUME_BUTTON_ID),
                   CLR_INVALID, get_icon(LOWER_VOLUME_BUTTON_ID), &lower_volume_region);

    // draw the power button
    const int POWER_BUTTON_ID = 6; // ID 7 is also occupied by the restart button
    drawSideButton(GDIOC.pbx1, GDIOC.pby1, GDIOC.pbx2, GDIOC.pby2, X_ICON_OFFSET, Y_ICON_OFFSET, BORDER_THICKNESS,
                   (highlighted_side == POWER_BUTTON_ID), (power_button_region != NULL), TRUE, mem_hdc, DEFAULT_COLOUR, getPowerButtonColour(),
                   CLR_INVALID, getPowerButtonIcon(), &power_button_region);

    // draw the keyboard button
    const int KEYBOARD_BUTTON_ID = 8;
    drawSideButton(GDIOC.kbx1, GDIOC.kby1, GDIOC.kbx2, GDIOC.kby2, X_ICON_OFFSET, Y_ICON_OFFSET, BORDER_THICKNESS,
                   (highlighted_side == KEYBOARD_BUTTON_ID), (keyboard_button_region != NULL), TRUE, mem_hdc, DEFAULT_COLOUR, get_colour(KEYBOARD_BUTTON_ID),
                   CLR_INVALID, get_icon(KEYBOARD_BUTTON_ID), &keyboard_button_region);

    // draw the mute volume button
    const int MUTE_VOLUME_BUTTON_ID = 9; // ID 10 is also occupied by the other icon and colour of this button (volume muted / unmuted)
    drawSideButton(GDIOC.mvx1, GDIOC.mvy1, GDIOC.mvx2, GDIOC.mvy2, X_ICON_OFFSET, Y_ICON_OFFSET, BORDER_THICKNESS,
                   (highlighted_side == MUTE_VOLUME_BUTTON_ID), (mute_volume_region != NULL), TRUE, mem_hdc, DEFAULT_COLOUR, getMutedColour(),
                   CLR_INVALID, getMutedIcon(), &mute_volume_region);

    // draw the settings button
    const int SETTINGS_BUTTON_ID = 11;
    drawSideButton(GDIOC.sbx1, GDIOC.sby1, GDIOC.sbx2, GDIOC.sby2, X_ICON_OFFSET, Y_ICON_OFFSET, BORDER_THICKNESS,
                   (highlighted_side == SETTINGS_BUTTON_ID), (settings_button_region != NULL), TRUE, mem_hdc, DEFAULT_COLOUR, get_colour(SETTINGS_BUTTON_ID),
                   CLR_INVALID, get_icon(SETTINGS_BUTTON_ID), &settings_button_region);

    // warning icon
    if (getWarningFlag())
    {
        const int WARNING_ICON_ID = TOTAL_OBJECTS - 1;
        DrawIcon(mem_hdc, GDIOC.wix, GDIOC.wiy, get_icon(WARNING_ICON_ID));
    }

    // battery icon
    DrawIcon(mem_hdc, GDIOC.bix, GDIOC.biy, get_battery_icon(getBatteryLevel()));

    // copy the buffer to the real window
    BitBlt(hdc, 0, 0, width, height, mem_hdc, 0, 0, SRCCOPY);

    SelectObject(mem_hdc, old_bitmap);
    DeleteObject(mem_bitmap);
    DeleteDC(mem_hdc);

    EndPaint(hwnd, &window);
}