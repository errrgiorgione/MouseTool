#include <windows.h>
#include <windowsx.h>
#include "../include/window.h"
#include "../include/ellipse_points.h"
#include "../include/launcher.h"
#include "../include/mouse_hook.h"
#include "../include/volume.h"
#include "../include/config.h"
#include "../include/logs.h"

#define NUM_ELLIPSE_POINTS 100
#define NUM_ELLIPSE_POINTS_PER_SIDE 25
#define NUM_POLYGON_POINTS (NUM_ELLIPSE_POINTS_PER_SIDE * 2 + 1)
#define ELLIPSE_SIDES 4

HWND neWindowHwnd = NULL;
HRGN increase_volume_region = 0, lower_volume_region = 0, power_button_region = 0, keyboard_button_region = 0, mute_volume_region = 0;
HRGN circle_top_side_region, circle_right_side_region, circle_bottom_side_region, circle_left_side_region;
short int highlighted_side = -1; // 0 = bottom, 1 = left, 2 = top, 3 = right, 4 = increase volume button, 5 = lower volume button, 6 = power button, 7 = keyboard button, 8 = mute volume button
POINT ellipse_sides_points[ELLIPSE_SIDES][NUM_POLYGON_POINTS];
int window_width, window_height;
double ellipses_x_center, ellipses_y_center;
double inner_ellipse_half_width, inner_ellipse_half_height, outer_ellipse_half_width, outer_ellipse_half_height;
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
    int wix;
    int wiy;
};
struct GDIObjectsCoordinates GDIOC;
HPEN hPen;

void paint(HWND);
static int calculateValueFromPercentage(int, boolean);

static void createEllipseRegions()
{
    // calculate ellipse sizes
    ellipses_x_center = window_width / 2;
    ellipses_y_center = window_height / 2;
    inner_ellipse_half_width = calculateValueFromPercentage(16, true);
    inner_ellipse_half_height = inner_ellipse_half_width;
    outer_ellipse_half_width = calculateValueFromPercentage(30, true);
    outer_ellipse_half_height = outer_ellipse_half_width;

    /*
    As the ellipse is calculated using 100 points, it means 25 points rappresents a quarter of the eclipse or one side of the ellipse.
    Normally, the ellipse starts being calculated clockwise from its rightmost point, as this creates problem the get_ellipse_points function
    has an offset parameter which let the user decide where to start calculating (the user specifies the index of the point they need if the
    function were to start at its rightmost point, for example the real starting point of the outer ellipse in this script was located at index 13,
    therefore we specify that and then the code proceeds to calculate the angle and the values needed to calculate from the specified point).

    As the Polygon function draws the points in the given order, the inner ellipse is calculated anticlockwise so that it can be drawn from left to right.

    The bottom side's points are the first to be calculated, the function proceeds clockwisely with the other sides' points.
    */
    const int RECESS_VALUE = calculateValueFromPercentage(10, true);
    int outer_ellipse_points_index = 0;
    int inner_ellipse_points_index = 0;
    POINT outer_ellipse_points[NUM_ELLIPSE_POINTS];
    POINT inner_ellipse_points[NUM_ELLIPSE_POINTS];
    get_ellipse_points(ellipses_x_center, ellipses_y_center, outer_ellipse_half_width, outer_ellipse_half_height, NUM_ELLIPSE_POINTS, outer_ellipse_points, FALSE, 13);
    get_ellipse_points(ellipses_x_center, ellipses_y_center, inner_ellipse_half_width, inner_ellipse_half_height, NUM_ELLIPSE_POINTS, inner_ellipse_points, TRUE, 36);

    int side;
    for (side = 1; side <= ELLIPSE_SIDES; side++)
    {
        POINT polygon_points[NUM_POLYGON_POINTS];
        memcpy(polygon_points, &outer_ellipse_points[outer_ellipse_points_index], NUM_ELLIPSE_POINTS_PER_SIDE * sizeof(POINT));
        polygon_points[NUM_ELLIPSE_POINTS_PER_SIDE].x = polygon_points[NUM_ELLIPSE_POINTS_PER_SIDE - 1].x + (side <= 2 ? RECESS_VALUE : -RECESS_VALUE);
        polygon_points[NUM_ELLIPSE_POINTS_PER_SIDE].y = inner_ellipse_points[inner_ellipse_points_index].y; // same height as the inner circle
        memcpy(&polygon_points[NUM_ELLIPSE_POINTS_PER_SIDE + 1], &inner_ellipse_points[inner_ellipse_points_index], NUM_ELLIPSE_POINTS_PER_SIDE * sizeof(POINT));

        memcpy(&ellipse_sides_points[side - 1], &polygon_points, NUM_POLYGON_POINTS * sizeof(POINT));

        outer_ellipse_points_index += NUM_ELLIPSE_POINTS_PER_SIDE;
        inner_ellipse_points_index = (NUM_ELLIPSE_POINTS - (side * NUM_ELLIPSE_POINTS_PER_SIDE));
    }
}
static void calculateGDIObjsCoordinates()
{
    GDIOC.ivx1 = calculateValueFromPercentage(4, true);
    GDIOC.ivx2 = calculateValueFromPercentage(14, true);
    GDIOC.ivy1 = calculateValueFromPercentage(25, false);
    GDIOC.ivy2 = calculateValueFromPercentage(38, false);

    GDIOC.lvx1 = calculateValueFromPercentage(4, true);
    GDIOC.lvx2 = calculateValueFromPercentage(14, true);
    GDIOC.lvy1 = calculateValueFromPercentage(43, false);
    GDIOC.lvy2 = calculateValueFromPercentage(56, false);

    GDIOC.mvx1 = calculateValueFromPercentage(4, true);
    GDIOC.mvx2 = calculateValueFromPercentage(14, true);
    GDIOC.mvy1 = calculateValueFromPercentage(60, false);
    GDIOC.mvy2 = calculateValueFromPercentage(73, false);

    GDIOC.pbx1 = calculateValueFromPercentage(90, true);
    GDIOC.pbx2 = calculateValueFromPercentage(100, true);
    GDIOC.pby1 = calculateValueFromPercentage(25, false);
    GDIOC.pby2 = calculateValueFromPercentage(38, false);

    GDIOC.kbx1 = calculateValueFromPercentage(90, true);
    GDIOC.kbx2 = calculateValueFromPercentage(100, true);
    GDIOC.kby1 = calculateValueFromPercentage(53, false);
    GDIOC.kby2 = calculateValueFromPercentage(66, false);

    GDIOC.wix = calculateValueFromPercentage(6, true);
    GDIOC.wiy = calculateValueFromPercentage(85, false);
}
// Calculate offsets of GDI objects using window calculated sizes
static int calculateValueFromPercentage(int percentage, boolean x_axis)
{
    int temp = x_axis ? window_width * percentage / 100 : window_height * percentage / 100;
    return temp;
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
        return get_icon(9);
    return get_icon(8);
}
static COLORREF getMutedColour()
{
    bool b = isMuted();
    if (b)
        return get_colour(9);
    return get_colour(8);
}
static void window_layout()
{
    const int WINDOW_WIDTH_PERCENTUAL = 28, WINDOW_HEIGHT_PERCENTUAL = 36;
    const int BOTTOM_Y_MARGIN = calculateValueFromPercentage(14, false);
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

    createEllipseRegions();
    calculateGDIObjsCoordinates();
}

LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    POINT mouseCoords;
    switch (msg)
    {
    case WM_PAINT:
        paint(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_DISPLAYCHANGE:
        window_hide(); // if it's already open, hide the old one
        window_layout();
        window_show(); // re-open it
        return 0;
    case WM_MOUSEMOVE:
        // tracking the mouse to get the WM_MOUSELEAVE event, this way we can reset highlighted_side to -1 when necessary
        TRACKMOUSEEVENT tme = {0};
        tme.cbSize = sizeof(tme);
        tme.dwFlags = TME_LEAVE;
        tme.hwndTrack = hwnd;
        TrackMouseEvent(&tme);

        mouseCoords.x = (LONG)GET_X_LPARAM(lp);
        mouseCoords.y = (LONG)GET_Y_LPARAM(lp);

        if (PtInRegion(increase_volume_region, mouseCoords.x, mouseCoords.y))
        {
            highlighted_side = 4;
        }
        else if (PtInRegion(lower_volume_region, mouseCoords.x, mouseCoords.y))
        {
            highlighted_side = 5;
        }
        else if (PtInRegion(power_button_region, mouseCoords.x, mouseCoords.y))
        {
            highlighted_side = 6;
        }
        else if (PtInRegion(mute_volume_region, mouseCoords.x, mouseCoords.y))
        {
            highlighted_side = 8;
        }
        else if (PtInRegion(keyboard_button_region, mouseCoords.x, mouseCoords.y))
        {
            highlighted_side = 7;
        }
        else if (PtInRegion(circle_bottom_side_region, mouseCoords.x, mouseCoords.y))
        {
            highlighted_side = 0;
        }
        else if (PtInRegion(circle_left_side_region, mouseCoords.x, mouseCoords.y))
        {
            highlighted_side = 1;
        }
        else if (PtInRegion(circle_top_side_region, mouseCoords.x, mouseCoords.y))
        {
            highlighted_side = 2;
        }
        else if (PtInRegion(circle_right_side_region, mouseCoords.x, mouseCoords.y))
        {
            highlighted_side = 3;
        }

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
        {
            changeMasterVolume(TRUE);
        }
        else if (PtInRegion(lower_volume_region, mouseCoords.x, mouseCoords.y))
        {
            changeMasterVolume(FALSE);
        }
        else if (PtInRegion(power_button_region, mouseCoords.x, mouseCoords.y))
        {
            powerButtonAction();
        }
        else if (PtInRegion(mute_volume_region, mouseCoords.x, mouseCoords.y))
        {
            toggleMasterVolume();
        }
        else if (PtInRegion(keyboard_button_region, mouseCoords.x, mouseCoords.y))
        {
            openKeyboard();
        }
        else if (PtInRegion(circle_bottom_side_region, mouseCoords.x, mouseCoords.y))
        {
            callApplication(0);
        }
        else if (PtInRegion(circle_left_side_region, mouseCoords.x, mouseCoords.y))
        {
            callApplication(1);
        }
        else if (PtInRegion(circle_top_side_region, mouseCoords.x, mouseCoords.y))
        {
            callApplication(2);
        }
        else if (PtInRegion(circle_right_side_region, mouseCoords.x, mouseCoords.y))
        {
            callApplication(3);
        }

        window_hide();
        set_showing(FALSE);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wp, lp);
}

int window_create(HINSTANCE inst)
{
    const char CLASS_NAME[] = "Mouse tool window";

    WNDCLASS wc = {0};

    wc.lpfnWndProc = windowProc;
    wc.hInstance = inst;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);

    RegisterClass(&wc);

    // calculate bottom center of screen and window size
    const int WINDOW_WIDTH_PERCENTUAL = 28, WINDOW_HEIGHT_PERCENTUAL = 36;
    const int BOTTOM_Y_MARGIN = calculateValueFromPercentage(14, false);
    const int SCREEN_WIDTH = GetSystemMetrics(SM_CXSCREEN);
    const int SCREEN_HEIGHT = GetSystemMetrics(SM_CYSCREEN);

    window_width = SCREEN_WIDTH * WINDOW_WIDTH_PERCENTUAL / 100;
    window_height = SCREEN_HEIGHT * WINDOW_HEIGHT_PERCENTUAL / 100;
    const int window_x_offset = (SCREEN_WIDTH - window_width) / 2;
    const int window_y_offset = SCREEN_HEIGHT - window_height - BOTTOM_Y_MARGIN;

    neWindowHwnd = CreateWindowEx(
        WS_EX_TOPMOST | WS_EX_LAYERED,
        CLASS_NAME,
        "Mouse tool window",
        WS_POPUP,
        window_x_offset, window_y_offset, window_width, window_height,
        NULL,
        NULL,
        inst,
        NULL);

    if (neWindowHwnd == NULL)
    {
        return 1;
    }

    SetLayeredWindowAttributes(neWindowHwnd, RGB(0, 0, 0), 0, LWA_COLORKEY);
    createEllipseRegions();
    calculateGDIObjsCoordinates();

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

        hPen = CreatePen(PS_SOLID, 2, BLACK_COLOUR); // GDI object's border
        SelectObject(mem_hdc, hPen);

        Polygon(mem_hdc, ellipse_sides_points[side - 1], NUM_POLYGON_POINTS);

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

    // draw the increase volume button
    const int INCREASE_VOLUME_X1 = GDIOC.ivx1, INCREASE_VOLUME_Y1 = GDIOC.ivy1, INCREASE_VOLUME_X2 = GDIOC.ivx2, INCREASE_VOLUME_Y2 = GDIOC.ivy2;
    const int INCREASE_VOLUME_BUTTON_ID = 4;

    COLORREF c = (highlighted_side == INCREASE_VOLUME_BUTTON_ID) ? get_colour(INCREASE_VOLUME_BUTTON_ID) : DEFAULT_COLOUR;
    SelectObject(mem_hdc, GetStockObject(DC_BRUSH));
    SetDCBrushColor(mem_hdc, c);

    Ellipse(mem_hdc, INCREASE_VOLUME_X1, INCREASE_VOLUME_Y1, INCREASE_VOLUME_X2, INCREASE_VOLUME_Y2);
    if (!increase_volume_region)
        increase_volume_region = CreateEllipticRgn(INCREASE_VOLUME_X1, INCREASE_VOLUME_Y1, INCREASE_VOLUME_X2, INCREASE_VOLUME_Y2);

    DrawIcon(mem_hdc, INCREASE_VOLUME_X1 + X_ICON_OFFSET, INCREASE_VOLUME_Y1 + Y_ICON_OFFSET, get_icon(INCREASE_VOLUME_BUTTON_ID));

    // draw the lower volume button
    const int LOWER_VOLUME_X1 = GDIOC.lvx1, LOWER_VOLUME_Y1 = GDIOC.lvy1, LOWER_VOLUME_X2 = GDIOC.lvx2, LOWER_VOLUME_Y2 = GDIOC.lvy2;
    const int LOWER_VOLUME_BUTTON_ID = 5;

    c = (highlighted_side == LOWER_VOLUME_BUTTON_ID) ? get_colour(LOWER_VOLUME_BUTTON_ID) : DEFAULT_COLOUR;
    SelectObject(mem_hdc, GetStockObject(DC_BRUSH));
    SetDCBrushColor(mem_hdc, c);

    Ellipse(mem_hdc, LOWER_VOLUME_X1, LOWER_VOLUME_Y1, LOWER_VOLUME_X2, LOWER_VOLUME_Y2);
    if (!lower_volume_region)
        lower_volume_region = CreateEllipticRgn(LOWER_VOLUME_X1, LOWER_VOLUME_Y1, LOWER_VOLUME_X2, LOWER_VOLUME_Y2);
    DrawIcon(mem_hdc, LOWER_VOLUME_X1 + X_ICON_OFFSET, LOWER_VOLUME_Y1 + Y_ICON_OFFSET, get_icon(LOWER_VOLUME_BUTTON_ID));

    // draw the mute volume button
    const int MUTE_VOLUME_X1 = GDIOC.mvx1, MUTE_VOLUME_Y1 = GDIOC.mvy1, MUTE_VOLUME_X2 = GDIOC.mvx2, MUTE_VOLUME_Y2 = GDIOC.mvy2;
    const int MUTE_VOLUME_BUTTON_ID = 8;

    c = (highlighted_side == MUTE_VOLUME_BUTTON_ID) ? getMutedColour() : DEFAULT_COLOUR;
    SelectObject(mem_hdc, GetStockObject(DC_BRUSH));
    SetDCBrushColor(mem_hdc, c);

    Ellipse(mem_hdc, MUTE_VOLUME_X1, MUTE_VOLUME_Y1, MUTE_VOLUME_X2, MUTE_VOLUME_Y2);
    if (!mute_volume_region)
        mute_volume_region = CreateEllipticRgn(MUTE_VOLUME_X1, MUTE_VOLUME_Y1, MUTE_VOLUME_X2, MUTE_VOLUME_Y2);
    HANDLE mute_icon = getMutedIcon();
    DrawIcon(mem_hdc, MUTE_VOLUME_X1 + X_ICON_OFFSET, MUTE_VOLUME_Y1 + Y_ICON_OFFSET, mute_icon);

    // draw the power button
    const int POWER_BUTTON_X1 = GDIOC.pbx1, POWER_BUTTON_Y1 = GDIOC.pby1, POWER_BUTTON_X2 = GDIOC.pbx2, POWER_BUTTON_Y2 = GDIOC.pby2;
    const int POWER_BUTTON_ID = 6;

    c = (highlighted_side == POWER_BUTTON_ID) ? get_colour(POWER_BUTTON_ID) : DEFAULT_COLOUR;
    SelectObject(mem_hdc, GetStockObject(DC_BRUSH));
    SetDCBrushColor(mem_hdc, c);

    Ellipse(mem_hdc, POWER_BUTTON_X1, POWER_BUTTON_Y1, POWER_BUTTON_X2, POWER_BUTTON_Y2);
    if (!power_button_region)
        power_button_region = CreateEllipticRgn(POWER_BUTTON_X1, POWER_BUTTON_Y1, POWER_BUTTON_X2, POWER_BUTTON_Y2);
    DrawIcon(mem_hdc, POWER_BUTTON_X1 + X_ICON_OFFSET, POWER_BUTTON_Y1 + Y_ICON_OFFSET, get_icon(POWER_BUTTON_ID));

    // draw the keyboard button
    const int KEYBOARD_BUTTON_X1 = GDIOC.kbx1, KEYBOARD_BUTTON_Y1 = GDIOC.kby1, KEYBOARD_BUTTON_X2 = GDIOC.kbx2, KEYBOARD_BUTTON_Y2 = GDIOC.kby2;
    const int KEYBOARD_BUTTON_ID = 7;

    c = (highlighted_side == KEYBOARD_BUTTON_ID) ? get_colour(KEYBOARD_BUTTON_ID) : DEFAULT_COLOUR;
    SelectObject(mem_hdc, GetStockObject(DC_BRUSH));
    SetDCBrushColor(mem_hdc, c);

    Ellipse(mem_hdc, KEYBOARD_BUTTON_X1, KEYBOARD_BUTTON_Y1, KEYBOARD_BUTTON_X2, KEYBOARD_BUTTON_Y2);
    if (!keyboard_button_region)
        keyboard_button_region = CreateEllipticRgn(KEYBOARD_BUTTON_X1, KEYBOARD_BUTTON_Y1, KEYBOARD_BUTTON_X2, KEYBOARD_BUTTON_Y2);
    DrawIcon(mem_hdc, KEYBOARD_BUTTON_X1 + X_ICON_OFFSET, KEYBOARD_BUTTON_Y1 + Y_ICON_OFFSET, get_icon(KEYBOARD_BUTTON_ID));

    // warning icon
    if (getWarningFlag())
    {
        const int WARNING_ICON_ID = 10;
        DrawIcon(mem_hdc, GDIOC.wix, GDIOC.wiy, get_icon(WARNING_ICON_ID));
    }

    DeleteObject(hPen); // delete the custom HPEN made for the borders

    // copy the buffer to the real window
    BitBlt(hdc, 0, 0, width, height, mem_hdc, 0, 0, SRCCOPY);

    SelectObject(mem_hdc, old_bitmap);
    DeleteObject(mem_bitmap);
    DeleteDC(mem_hdc);

    EndPaint(hwnd, &window);
}