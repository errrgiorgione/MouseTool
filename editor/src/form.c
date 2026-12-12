#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <stdio.h>
#include "../include/update_config.h"
#include "../include/tools.h"
#include "../../shared/include/config.h"
#include "../../shared/include/ellipse_points.h"
#include "../../shared/include/side_button.h"

#define MAIN_LABEL_LEN 32
#define APPLICATION_PATH_TEXT_INPUT_ID 11
#define APPLICATION_PATH_BUTTON_ID 21
#define ICON_PATH_TEXT_INPUT_ID 12
#define ICON_PATH_BUTTON_ID 22
#define COLOUR_TEXT_INPUT_ID 13
#define COLOUR_BUTTON_ID 23
#define VOLUME_STEP_TEXT_INPUT_ID 14
#define VOLUME_STEP_UP_DOWN_ID 31
#define SAVE_CHANGES_BUTTON_ID 24
#define RESET_CHANGES_BUTTON_ID 25

#define LABELS_WIDTH 200
#define ELEMENTS_HEIGHT 25
#define TEXT_INPUTS_WIDTH 800
#define ELEMENTS_Y_GAP 40
#define ELEMENTS_START_Y_COORD 60
#define ELEMENTS_X_GAP 30

int window_width, window_height;

HWND editorWindow = NULL;
HWND applicationPathTextInput = NULL, iconPathTextInput = NULL, colourTextInput = NULL;
HWND applicationPathLabel = NULL, iconPathLabel = NULL, colourLabel = NULL, mainLabelOnTop = NULL;
HWND applicationPathButton = NULL, iconPathButton = NULL, colourButton = NULL;

HWND volumeStepLabel = NULL, volumeStepTextInput = NULL, volumeStepUpDown = NULL;

POINT ellipse_sides_points[ELLIPSE_SIDES][NUM_POLYGON_POINTS];
double ellipses_x_center, ellipses_y_center;
double inner_ellipse_half_width, inner_ellipse_half_height, outer_ellipse_half_width, outer_ellipse_half_height;

HRGN circle_bottom_side_region = 0, circle_left_side_region = 0, circle_top_side_region = 0, circle_right_side_region = 0;
HRGN increase_volume_region = 0, lower_volume_region = 0, power_button_region = 0, keyboard_button_region = 0, mute_volume_region = 0, settings_button_region = 0;
short int highlighted_side = 0; // 0 = bottom, 1 = left, 2 = top, 3 = right, 4 = increase volume button, 5 = lower volume button, 6 = power button, 7 = keyboard button, 8/9 = mute / unmute volume button, 10 = settings button
char buttons_names[TOTAL_OBJECTS - 1][MAIN_LABEL_LEN] = {"Bottom shortcut", "Left shortcut", "Top shortcut", "Right shortcut", "Increase volume button", "Lower volume button", "Power button", "Keyboard button", "Toggle mute button"};

boolean workingOnCircleBtns = TRUE, hasSomethingChanged = FALSE;

void paint(HWND);

static void formatColourStr(char *buffer, COLORREF colour)
{
    snprintf(buffer, RGB_STR_SIZE, "RGB(%i, %i, %i)", GetRValue(colour), GetGValue(colour), GetBValue(colour));
}
static void formatColourStrForFile(char *buffer)
{
    // on the JSON file the colour string must be saved this way: RRR,GGG,BBB
    int read_idx = 0;
    int write_idx = 0;

    while (buffer[read_idx] != '\0')
    {
        char c = buffer[read_idx];
        if (isdigit((unsigned char)c) || c == ',')
        {
            buffer[write_idx] = c;
            write_idx++;
        }
        read_idx++;
    }
    buffer[write_idx] = '\0';
}

static void keepChanges(char *actualApplicationPath, char *actualIconPath, char *actualColourText, int actualVolumeStepNum)
{
    /*
    Regardless of what field was changed, now the modified field in the SlotBtns structure is set to true which means at the next reload of the same side
    the script will use the struct to find the data of the button.
    As the structure is initialized at 0 in update_config.c, we are now setting all the fields to their values so that at the next reload of the side the script will
    actually know what to display
    */
    if (workingOnCircleBtns) // side btns don't have these fields
    {
        snprintf(btnNewConfig[highlighted_side].application_path, MAX_PATH, "%s", actualApplicationPath);
        snprintf(btnNewConfig[highlighted_side].icon_path, MAX_PATH, "%s", actualIconPath);
    }
    else if (!workingOnCircleBtns && (highlighted_side == 4 || highlighted_side == 5) && actualVolumeStepNum > 0)
    {
        // first we need to make sure that the button pressed is a side btn
        // then we need to check the side btn pressed was either the increase volume or lower volume btn, as they are the only two that can change this value
        // then we need to check if the user actually modified this value or if they just modified the background colour
        newGeneralConfig.modified = TRUE;
        newGeneralConfig.volume_change_step_value = actualVolumeStepNum;
    }

    hasSomethingChanged = TRUE; // this counts if anything for any btn has been modified
    btnNewConfig[highlighted_side].modified = TRUE;

    char temp[RGB_STR_SIZE] = {0};
    strcpy(temp, actualColourText);
    formatColourStrForFile(temp);
    snprintf(btnNewConfig[highlighted_side].colour, MAX_PATH, "%s", temp); // this is the only common field in all btns
}
static void checkForChanges()
{
    char actualApplicationPath[MAX_PATH] = {0}, actualIconPath[MAX_PATH] = {0}, actualColourText[RGB_STR_SIZE] = {0}, actualVolumeStepStr[8] = {0};
    int actualVolumeStepNum = -1;
    if (workingOnCircleBtns) // side btns don't have these fields
    {
        GetWindowText(applicationPathTextInput, actualApplicationPath, MAX_PATH);
        GetWindowText(iconPathTextInput, actualIconPath, MAX_PATH);
    }
    else if (!workingOnCircleBtns && (highlighted_side == 4 || highlighted_side == 5))
    {
        // this is reserved ONLY for increase volume and lower volume btns, as they are the only btns with this field
        GetWindowText(volumeStepTextInput, actualVolumeStepStr, 8);
        actualVolumeStepNum = atoi(actualVolumeStepStr);
    }

    GetWindowText(colourTextInput, actualColourText, RGB_STR_SIZE); // this is the only common field in all btns

    char savedColour[RGB_STR_SIZE]; // the colour str saved in the JSON file
    formatColourStr(savedColour, get_colour(highlighted_side));

    if (strcmp(actualApplicationPath, get_application_path(highlighted_side)) ||
        strcmp(actualIconPath, get_icon_path(highlighted_side)) ||
        strcmp(actualColourText, savedColour) ||
        (actualVolumeStepNum != get_volume_change_step() && actualVolumeStepNum > 0))
        keepChanges(actualApplicationPath, actualIconPath, actualColourText, actualVolumeStepNum);
}

static void createFields()
{
    // coordinates and sizes
    int buttonWidth = 100;
    int pixelsTakenOnXAxis = LABELS_WIDTH + TEXT_INPUTS_WIDTH + buttonWidth + ELEMENTS_X_GAP * 2; // the width required to hold all the elements on a single row
    int yCoord = ELEMENTS_START_Y_COORD;
    int labelXCoord = (window_width - pixelsTakenOnXAxis) / 2; // allows the elements to be centered horizontally
    int textInputXCoord = labelXCoord + LABELS_WIDTH + ELEMENTS_X_GAP;
    int buttonXCoord = textInputXCoord + TEXT_INPUTS_WIDTH + ELEMENTS_X_GAP;

    // main label
    mainLabelOnTop = CreateWindowEx(
        0, "STATIC", buttons_names[highlighted_side],
        WS_CHILD | WS_VISIBLE,
        (window_width - LABELS_WIDTH) / 2, 20, LABELS_WIDTH, ELEMENTS_HEIGHT,
        editorWindow, NULL,
        GetModuleHandle(NULL), NULL);

    // Application path input
    applicationPathLabel = CreateWindowEx(
        0, "STATIC", "Application path:",
        WS_CHILD | WS_VISIBLE,
        labelXCoord, yCoord, LABELS_WIDTH, ELEMENTS_HEIGHT,
        editorWindow, NULL,
        GetModuleHandle(NULL), NULL);
    applicationPathTextInput = CreateWindowEx(
        WS_EX_CLIENTEDGE, // border
        "EDIT",
        get_application_path(highlighted_side),
        WS_CHILD | WS_VISIBLE | WS_BORDER,
        textInputXCoord, yCoord,
        TEXT_INPUTS_WIDTH, ELEMENTS_HEIGHT,
        editorWindow,
        (HMENU)APPLICATION_PATH_TEXT_INPUT_ID,
        GetModuleHandle(NULL),
        NULL);
    applicationPathButton = CreateWindowEx(
        0,
        "BUTTON",
        "...",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        buttonXCoord, yCoord,
        buttonWidth, ELEMENTS_HEIGHT,
        editorWindow,
        (HMENU)APPLICATION_PATH_BUTTON_ID,
        GetModuleHandle(NULL),
        NULL);
    yCoord += ELEMENTS_Y_GAP;

    // Icon path input
    iconPathLabel = CreateWindowEx(
        0, "STATIC", "Icon path:",
        WS_CHILD | WS_VISIBLE,
        labelXCoord, yCoord, LABELS_WIDTH, ELEMENTS_HEIGHT,
        editorWindow, NULL,
        GetModuleHandle(NULL), NULL);
    iconPathTextInput = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        "EDIT",
        get_icon_path(highlighted_side),
        WS_CHILD | WS_VISIBLE | WS_BORDER,
        textInputXCoord, yCoord,
        TEXT_INPUTS_WIDTH, ELEMENTS_HEIGHT,
        editorWindow,
        (HMENU)ICON_PATH_TEXT_INPUT_ID,
        GetModuleHandle(NULL),
        NULL);
    iconPathButton = CreateWindowEx(
        0,
        "BUTTON",
        "...",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        buttonXCoord, yCoord,
        buttonWidth, ELEMENTS_HEIGHT,
        editorWindow,
        (HMENU)ICON_PATH_BUTTON_ID,
        GetModuleHandle(NULL),
        NULL);
    yCoord += ELEMENTS_Y_GAP;

    // Colour input
    char colour_buffer[RGB_STR_SIZE];
    formatColourStr(colour_buffer, get_colour(highlighted_side));
    colourLabel = CreateWindowEx(
        0, "STATIC", "Hover background color:",
        WS_CHILD | WS_VISIBLE,
        labelXCoord, yCoord, LABELS_WIDTH, ELEMENTS_HEIGHT,
        editorWindow, NULL,
        GetModuleHandle(NULL), NULL);
    colourTextInput = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        "EDIT",
        colour_buffer,
        WS_CHILD | WS_VISIBLE | WS_BORDER,
        textInputXCoord, yCoord,
        TEXT_INPUTS_WIDTH, ELEMENTS_HEIGHT,
        editorWindow,
        (HMENU)COLOUR_TEXT_INPUT_ID,
        GetModuleHandle(NULL),
        NULL);
    colourButton = CreateWindowEx(
        0,
        "BUTTON",
        "...",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        buttonXCoord, yCoord,
        buttonWidth, ELEMENTS_HEIGHT,
        editorWindow,
        (HMENU)COLOUR_BUTTON_ID,
        GetModuleHandle(NULL),
        NULL);

    // Save and Reset buttons
    CreateWindowEx(
        0,
        "BUTTON",
        "Save changes",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        1200, 240,
        buttonWidth, ELEMENTS_HEIGHT,
        editorWindow,
        (HMENU)SAVE_CHANGES_BUTTON_ID,
        GetModuleHandle(NULL),
        NULL);
    CreateWindowEx(
        0,
        "BUTTON",
        "Reset changes",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        1200, 300,
        buttonWidth, ELEMENTS_HEIGHT,
        editorWindow,
        (HMENU)RESET_CHANGES_BUTTON_ID,
        GetModuleHandle(NULL),
        NULL);
}
static void updateFields(char *newApplicationPathStr, char *newIconPathStr, char *newColourStr, char *newMainLabelStr)
{
    SetWindowText(mainLabelOnTop, newMainLabelStr);
    if (newApplicationPathStr)
        SetWindowText(applicationPathTextInput, newApplicationPathStr);
    if (newIconPathStr)
        SetWindowText(iconPathTextInput, newIconPathStr);
    SetWindowText(colourTextInput, newColourStr);
}
static void moveColorPickerFields(boolean isVerticallyCentered)
{
    // we retrieve some data instead of recalculating them so that in case of future updates there are less points to modify in this code
    RECT r;
    GetWindowRect(colourLabel, &r);
    MapWindowPoints(HWND_DESKTOP, editorWindow, (POINT *)&r, 2);

    int yCoord = isVerticallyCentered ? ELEMENTS_START_Y_COORD + ELEMENTS_Y_GAP : ELEMENTS_START_Y_COORD + (ELEMENTS_Y_GAP * 2);

    SetWindowPos(
        colourLabel,
        NULL, // SWP_NOZORDER
        r.left,
        yCoord,
        0, // width (SWP_NOSIZE)
        0, // height (SWP_NOSIZE)
        SWP_NOSIZE | SWP_NOZORDER);
    SetWindowPos(
        colourTextInput,
        NULL, // SWP_NOZORDER
        r.left + LABELS_WIDTH + ELEMENTS_X_GAP,
        yCoord,
        0, // width (SWP_NOSIZE)
        0, // height (SWP_NOSIZE)
        SWP_NOSIZE | SWP_NOZORDER);
    SetWindowPos(
        colourButton,
        NULL, // SWP_NOZORDER
        r.left + LABELS_WIDTH + TEXT_INPUTS_WIDTH + ELEMENTS_X_GAP * 2,
        yCoord,
        0, // width (SWP_NOSIZE)
        0, // height (SWP_NOSIZE)
        SWP_NOSIZE | SWP_NOZORDER);
}

static void hideCircleBtnsFields()
{
    ShowWindow(applicationPathLabel, SW_HIDE);
    ShowWindow(iconPathLabel, SW_HIDE);
    ShowWindow(applicationPathTextInput, SW_HIDE);
    ShowWindow(iconPathTextInput, SW_HIDE);
    ShowWindow(applicationPathButton, SW_HIDE);
    ShowWindow(iconPathButton, SW_HIDE);
}
static void showCircleBtnsFields()
{
    moveColorPickerFields(FALSE);
    ShowWindow(applicationPathLabel, SW_SHOW);
    ShowWindow(iconPathLabel, SW_SHOW);
    ShowWindow(applicationPathTextInput, SW_SHOW);
    ShowWindow(iconPathTextInput, SW_SHOW);
    ShowWindow(applicationPathButton, SW_SHOW);
    ShowWindow(iconPathButton, SW_SHOW);
}
static void hideSideBtnsFields()
{
    if (volumeStepLabel)
        ShowWindow(volumeStepLabel, SW_HIDE);
    if (volumeStepTextInput)
        ShowWindow(volumeStepTextInput, SW_HIDE);
    if (volumeStepUpDown)
        ShowWindow(volumeStepUpDown, SW_HIDE);
}
static void createSideBtnsFields()
{
    hideCircleBtnsFields();
    moveColorPickerFields(TRUE);

    if (highlighted_side == 4 || highlighted_side == 5) // increase and decrease buttons
    {
        // coordinates and sizes
        int buttonWidth = 100;
        int pixelsTakenOnXAxis = LABELS_WIDTH + TEXT_INPUTS_WIDTH + buttonWidth + ELEMENTS_X_GAP * 2; // the width required to hold all the elements on a single row
        int yCoord = ELEMENTS_START_Y_COORD;
        int labelXCoord = (window_width - pixelsTakenOnXAxis) / 2; // allows the elements to be centered horizontally
        int textInputXCoord = labelXCoord + LABELS_WIDTH + ELEMENTS_X_GAP;

        if (!volumeStepLabel)
            volumeStepLabel = CreateWindowEx(
                0, "STATIC", "Volume step value",
                WS_CHILD | WS_VISIBLE,
                labelXCoord, yCoord, LABELS_WIDTH, ELEMENTS_HEIGHT,
                editorWindow, NULL,
                GetModuleHandle(NULL), NULL);
        else
            ShowWindow(volumeStepLabel, SW_SHOW);

        if (!volumeStepTextInput)
            volumeStepTextInput = CreateWindowEx(
                WS_EX_CLIENTEDGE,
                "EDIT",
                "empty",
                WS_CHILD | WS_VISIBLE | WS_BORDER,
                textInputXCoord, yCoord,
                TEXT_INPUTS_WIDTH, ELEMENTS_HEIGHT,
                editorWindow,
                (HMENU)VOLUME_STEP_TEXT_INPUT_ID,
                GetModuleHandle(NULL),
                NULL);
        else
            ShowWindow(volumeStepTextInput, SW_SHOW);

        if (!volumeStepUpDown)
        {
            volumeStepUpDown = CreateWindowExA(
                0, UPDOWN_CLASSA, NULL,
                WS_CHILD | WS_VISIBLE | UDS_SETBUDDYINT | UDS_ALIGNRIGHT | UDS_ARROWKEYS | UDS_NOTHOUSANDS,
                0, 0, 0, 0, // gets aligned later to the left side of volumeStepTextInput
                editorWindow, (HMENU)VOLUME_STEP_UP_DOWN_ID, GetModuleHandle(NULL), NULL);

            SendMessageA(volumeStepUpDown, UDM_SETBUDDY, (WPARAM)volumeStepTextInput, 0);
            SendMessageA(volumeStepUpDown, UDM_SETRANGE32, 1, 100);
            SendMessageA(volumeStepUpDown, UDM_SETPOS32, 0, get_volume_change_step());
        }
        else
            ShowWindow(volumeStepUpDown, SW_SHOW);
    }
    else
        hideSideBtnsFields();
}

LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lp)
{
    POINT mouseCoords;
    switch (msg)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    case WM_PAINT:
        paint(hwnd);
        return 0;

    case WM_LBUTTONDOWN:
        mouseCoords.x = (LONG)GET_X_LPARAM(lp);
        mouseCoords.y = (LONG)GET_Y_LPARAM(lp);

        int old_highlited_side = highlighted_side;
        checkForChanges();

        if (PtInRegion(circle_bottom_side_region, mouseCoords.x, mouseCoords.y))
            highlighted_side = 0;
        else if (PtInRegion(circle_left_side_region, mouseCoords.x, mouseCoords.y))
            highlighted_side = 1;
        else if (PtInRegion(circle_top_side_region, mouseCoords.x, mouseCoords.y))
            highlighted_side = 2;
        else if (PtInRegion(circle_right_side_region, mouseCoords.x, mouseCoords.y))
            highlighted_side = 3;
        else if (PtInRegion(increase_volume_region, mouseCoords.x, mouseCoords.y))
            highlighted_side = 4;
        else if (PtInRegion(lower_volume_region, mouseCoords.x, mouseCoords.y))
            highlighted_side = 5;
        else if (PtInRegion(power_button_region, mouseCoords.x, mouseCoords.y))
            highlighted_side = 6;
        else if (PtInRegion(keyboard_button_region, mouseCoords.x, mouseCoords.y))
            highlighted_side = 7;
        else if (PtInRegion(mute_volume_region, mouseCoords.x, mouseCoords.y))
            highlighted_side = 8;

        if (old_highlited_side != highlighted_side)
        {
            if (highlighted_side > (CIRCLE_OBJECTS - 1)) // side btns
            {
                workingOnCircleBtns = FALSE;

                createSideBtnsFields();

                char colour_buffer[RGB_STR_SIZE];
                formatColourStr(colour_buffer, get_colour(highlighted_side));

                if (!btnNewConfig[highlighted_side].modified)
                    updateFields(NULL, NULL, colour_buffer, buttons_names[highlighted_side]);
                else
                    updateFields(NULL, NULL, btnNewConfig[highlighted_side].colour, buttons_names[highlighted_side]);
            }
            else // circle btns
            {
                workingOnCircleBtns = TRUE;

                char colour_buffer[RGB_STR_SIZE];
                formatColourStr(colour_buffer, get_colour(highlighted_side));

                hideSideBtnsFields();
                showCircleBtnsFields();
                if (!btnNewConfig[highlighted_side].modified)
                    updateFields(get_application_path(highlighted_side), get_icon_path(highlighted_side), colour_buffer, buttons_names[highlighted_side]);
                else
                    updateFields(btnNewConfig[highlighted_side].application_path, btnNewConfig[highlighted_side].icon_path, btnNewConfig[highlighted_side].colour, buttons_names[highlighted_side]);
            }
        }

        InvalidateRect(hwnd, NULL, FALSE);
        return 0;

    case WM_COMMAND:
        if (HIWORD(wParam) == BN_CLICKED)
        {
            char pickedFileBuffer[MAX_PATH] = {0};

            switch (LOWORD(wParam))
            {
            case APPLICATION_PATH_BUTTON_ID:
                openFilePicker(pickedFileBuffer, MAX_PATH, 0);
                if (strcmp(pickedFileBuffer, ""))
                    SetWindowText(applicationPathTextInput, pickedFileBuffer);
                break;

            case ICON_PATH_BUTTON_ID:
                openFilePicker(pickedFileBuffer, MAX_PATH, 1);
                if (strcmp(pickedFileBuffer, ""))
                    SetWindowText(iconPathTextInput, pickedFileBuffer);
                break;

            case COLOUR_BUTTON_ID:
                COLORREF actual_colour = get_colour(highlighted_side);
                char formatted_colour[RGB_STR_SIZE];
                openColorPicker(hwnd, &actual_colour);
                formatColourStr(formatted_colour, actual_colour);
                // no need to perform checks if the user picked a color or aborted the operation because the function will just return the old colour, write it again in the
                // textbox and the checkForChanges() will find no changes at all as the colour stays the same
                SetWindowText(colourTextInput, formatted_colour);
                break;

            case SAVE_CHANGES_BUTTON_ID:
                printf("salvato\n");
                checkForChanges();
                overwriteChanges(workingOnCircleBtns, hasSomethingChanged);
                break;

            case RESET_CHANGES_BUTTON_ID:
                printf("resettato\n");
                break;
            }
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lp);
}

void create_window(HINSTANCE inst)
{
    const char CLASS_NAME[] = "Mouse Tool Configuration Software";

    WNDCLASS wc = {0};

    wc.lpfnWndProc = windowProc;
    wc.hInstance = inst;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClass(&wc);

    // calculate bottom center of screen and window size
    const int WINDOW_WIDTH_PERCENTUAL = 59, WINDOW_HEIGHT_PERCENTUAL = 35;
    const int SCREEN_WIDTH = GetSystemMetrics(SM_CXSCREEN);
    const int SCREEN_HEIGHT = GetSystemMetrics(SM_CYSCREEN);

    window_width = SCREEN_WIDTH * WINDOW_WIDTH_PERCENTUAL / 100;
    window_height = SCREEN_HEIGHT * WINDOW_HEIGHT_PERCENTUAL / 100;

    editorWindow = CreateWindowEx(
        0,
        CLASS_NAME,
        "Mouse Tool Configuration Software",
        WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        0, 0, window_width, window_height, // supposed to be at least 1500 x 500
        NULL,
        NULL,
        inst,
        NULL);

    createEllipseRegions(&ellipses_x_center, &ellipses_y_center, &inner_ellipse_half_width, &inner_ellipse_half_height, &outer_ellipse_half_width, &outer_ellipse_half_height,
                         window_width, window_height, ellipse_sides_points, 4, 12, 7, 22, 2, 0, calculateValueFromPercentage(18, FALSE, window_width, window_height));
    createFields();

    ShowWindow(editorWindow, SW_SHOW);
    UpdateWindow(editorWindow);
}

void paint(HWND hwnd)
{
    PAINTSTRUCT window;
    HDC hdc = BeginPaint(hwnd, &window);

    // draw the C tool GUI
    HRGN circle_regions[] = {circle_bottom_side_region, circle_left_side_region, circle_top_side_region, circle_right_side_region};
    COLORREF DEFAULT_COLOUR = RGB(255, 255, 255);
    COLORREF MODIFIED_OBJ_COLOUR = RGB(186, 142, 35);

    int side;
    for (side = 0; side < ELLIPSE_SIDES; side++)
    {
        COLORREF c = (highlighted_side == side) ? get_colour(side) : DEFAULT_COLOUR;
        SelectObject(hdc, GetStockObject(DC_BRUSH));
        SetDCBrushColor(hdc, c);

        // border
        HPEN hPen = btnNewConfig[side].modified ? CreatePen(PS_SOLID, 2, MODIFIED_OBJ_COLOUR) : (HPEN)GetStockObject(BLACK_PEN);
        HPEN hOldPen = SelectObject(hdc, hPen);

        Polygon(hdc, ellipse_sides_points[side], NUM_POLYGON_POINTS);

        SelectObject(hdc, hOldPen);
        if (btnNewConfig[side].modified)
            DeleteObject(hPen);

        if (!circle_regions[side])
            circle_regions[side] = CreatePolygonRgn(ellipse_sides_points[side], NUM_POLYGON_POINTS, ALTERNATE);
    }
    circle_bottom_side_region = circle_regions[0];
    circle_left_side_region = circle_regions[1];
    circle_top_side_region = circle_regions[2];
    circle_right_side_region = circle_regions[3];

    // draw the side buttons
    // constant for all the following buttons
    // we can use any button as they're all the same size
    const int X_ICON_OFFSET = (int)((600 - 550 - ICONS_WIDTH) / 2);
    const int Y_ICON_OFFSET = (int)((282 - 232 - ICONS_HEIGHT) / 2);
    COLORREF border_colour;

    // increase volume button
    const int INCREASE_VOLUME_BUTTON_ID = 4;
    border_colour = btnNewConfig[INCREASE_VOLUME_BUTTON_ID].modified ? MODIFIED_OBJ_COLOUR : CLR_INVALID;
    drawSideButton(550, 232, 600, 282, X_ICON_OFFSET, Y_ICON_OFFSET, (highlighted_side == INCREASE_VOLUME_BUTTON_ID), (increase_volume_region != NULL), hdc, DEFAULT_COLOUR,
                   get_colour(INCREASE_VOLUME_BUTTON_ID), border_colour, get_icon(INCREASE_VOLUME_BUTTON_ID), &increase_volume_region);

    // lower volume button
    const int LOWER_VOLUME_BUTTON_ID = 5;
    border_colour = btnNewConfig[LOWER_VOLUME_BUTTON_ID].modified ? MODIFIED_OBJ_COLOUR : CLR_INVALID;
    drawSideButton(550, 292, 600, 342, X_ICON_OFFSET, Y_ICON_OFFSET, (highlighted_side == LOWER_VOLUME_BUTTON_ID), (lower_volume_region != NULL), hdc, DEFAULT_COLOUR,
                   get_colour(LOWER_VOLUME_BUTTON_ID), border_colour, get_icon(LOWER_VOLUME_BUTTON_ID), &lower_volume_region);

    // power button
    const int POWER_BUTTON_ID = 6;
    border_colour = btnNewConfig[POWER_BUTTON_ID].modified ? MODIFIED_OBJ_COLOUR : CLR_INVALID;
    drawSideButton(910, 232, 960, 282, X_ICON_OFFSET, Y_ICON_OFFSET, (highlighted_side == POWER_BUTTON_ID), (power_button_region != NULL), hdc, DEFAULT_COLOUR,
                   get_colour(POWER_BUTTON_ID), border_colour, get_icon(POWER_BUTTON_ID), &power_button_region);

    // keyboard button
    const int KEYBOARD_BUTTON_ID = 7;
    border_colour = btnNewConfig[KEYBOARD_BUTTON_ID].modified ? MODIFIED_OBJ_COLOUR : CLR_INVALID;
    drawSideButton(910, 292, 960, 342, X_ICON_OFFSET, Y_ICON_OFFSET, (highlighted_side == KEYBOARD_BUTTON_ID), (keyboard_button_region != NULL), hdc, DEFAULT_COLOUR,
                   get_colour(KEYBOARD_BUTTON_ID), border_colour, get_icon(KEYBOARD_BUTTON_ID), &keyboard_button_region);

    // mute / unmute volume button
    const int MUTE_VOLUME_BUTTON_ID = 8; // ID 9 is also occupied by the other icon and colour of this button (volume muted / unmuted)
    border_colour = btnNewConfig[MUTE_VOLUME_BUTTON_ID].modified ? MODIFIED_OBJ_COLOUR : CLR_INVALID;
    drawSideButton(550, 352, 600, 402, X_ICON_OFFSET, Y_ICON_OFFSET, (highlighted_side == MUTE_VOLUME_BUTTON_ID), (mute_volume_region != NULL), hdc, DEFAULT_COLOUR,
                   get_colour(MUTE_VOLUME_BUTTON_ID), border_colour, get_icon(MUTE_VOLUME_BUTTON_ID), &mute_volume_region);

    EndPaint(hwnd, &window);
}