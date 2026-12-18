#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <stdio.h>
#include "../include/update_config.h"
#include "../include/tools.h"
#include "../../shared/include/config.h"
#include "../../shared/include/ellipse_points.h"
#include "../../shared/include/side_button.h"
#include "../../shared/include/ipc.h"
#include "../../shared/include/resource.h"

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
#define KEEP_WHEEL_PRESSED_CHECKBOX_ID 31

#define WINDOW_WIDTH_PERCENTUAL 59
#define WINDOW_HEIGHT_PERCENTUAL 35

HWND editorWindow = NULL;
HWND applicationPathTextInput = NULL, iconPathTextInput = NULL, colourTextInput = NULL;
HWND applicationPathLabel = NULL, iconPathLabel = NULL, colourLabel = NULL, mainLabelOnTop = NULL;
HWND applicationPathButton = NULL, iconPathButton = NULL, colourButton = NULL;
HWND volumeStepLabel = NULL, volumeStepTextInput = NULL, volumeStepUpDown = NULL;
HWND saveButton = NULL, keep_mouse_wheel_pressed_checkbox = NULL;

int window_width, window_height;
int labels_width, text_inputs_width, buttonsWidth, elements_height, elements_y_gap, elements_start_y_coord, elements_x_gap;
int mainLabelYCoord, pixelsTakenOnXAxis, yCoord, labelXCoord, textInputXCoord, buttonXCoord, saveButtonXCoord, resetButtonXCoord, saveButtonYCoord, resetButtonYCoord;

POINT ellipse_sides_points[ELLIPSE_SIDES][NUM_POLYGON_POINTS];
double ellipses_x_center, ellipses_y_center;
double inner_ellipse_half_width, inner_ellipse_half_height, outer_ellipse_half_width, outer_ellipse_half_height;

HRGN circle_bottom_side_region = 0, circle_left_side_region = 0, circle_top_side_region = 0, circle_right_side_region = 0;
HRGN increase_volume_region = 0, lower_volume_region = 0, power_button_region = 0, keyboard_button_region = 0, mute_volume_region = 0, settings_button_region = 0;
short int highlighted_side = 0; // 0 = bottom, 1 = left, 2 = top, 3 = right, 4 = increase volume button, 5 = lower volume button, 6 = power button, 7 = keyboard button, 8/9 = mute / unmute volume button, 10 = settings button
char buttons_names[TOTAL_OBJECTS - 1][MAIN_LABEL_LEN] = {"Bottom shortcut", "Left shortcut", "Top shortcut", "Right shortcut", "Increase volume button", "Lower volume button", "Power button", "Keyboard button", "Toggle mute button"};

boolean workingOnCircleBtns = TRUE, hasSomethingChanged = FALSE, loadedHookInfoValue = FALSE; // loadedHookInfoValue needs to be assigned with load_hook_info() in window_create()

void paint(HWND);
static void calculateWindowLayout(void);
static void relocateLayout(void);

static void formatColourStr(char *buffer, COLORREF colour)
{
    snprintf(buffer, RGB_STR_SIZE, "RGB(%i, %i, %i)", GetRValue(colour), GetGValue(colour), GetBValue(colour));
}

static void keepChanges(char *actualApplicationPath, char *actualIconPath, char *actualColourText, int actualVolumeStepNum, boolean hasHookInfoChanged)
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

    if (hasHookInfoChanged) // regardless of what the highlighted side is
    {
        newGeneralConfig.modified = TRUE;
        boolean newValue = !loadedHookInfoValue;
        newGeneralConfig.keep_mbuttondown_pressed = newValue;
        loadedHookInfoValue = newValue;
    }

    hasSomethingChanged = TRUE; // this counts if anything for any btn has been modified

    // if the user modified the volume step value or the hook info, do not flag the button itself as modified and therefore do not color its border as these are general config options
    if (!(actualVolumeStepNum > 0) || !hasHookInfoChanged)
        btnNewConfig[highlighted_side].modified = TRUE;

    snprintf(btnNewConfig[highlighted_side].colour, MAX_PATH, "%s", actualColourText); // this is the only common field in all btns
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

    GetWindowText(colourTextInput, actualColourText, RGB_STR_SIZE);                                                   // this is the only common field in all btns
    boolean actual_keep_mouse_wheel_pressed_value = IsDlgButtonChecked(editorWindow, KEEP_WHEEL_PRESSED_CHECKBOX_ID); // this option does not depend on any btn so it always gets checked
    boolean hasHookInfoChanged = actual_keep_mouse_wheel_pressed_value != loadedHookInfoValue ? TRUE : FALSE;

    char savedColour[RGB_STR_SIZE]; // the colour str saved in the JSON file
    formatColourStr(savedColour, get_colour(highlighted_side));

    if (strcmp(actualApplicationPath, get_application_path(highlighted_side)) ||
        strcmp(actualIconPath, get_icon_path(highlighted_side)) ||
        strcmp(actualColourText, savedColour) ||
        (actualVolumeStepNum != get_volume_change_step() && actualVolumeStepNum > 0) ||
        hasHookInfoChanged)
        keepChanges(actualApplicationPath, actualIconPath, actualColourText, actualVolumeStepNum, hasHookInfoChanged);
}

static void createFields()
{
    // main label
    mainLabelOnTop = CreateWindowEx(
        0, "STATIC", buttons_names[highlighted_side],
        WS_CHILD | WS_VISIBLE,
        (window_width - labels_width) / 2, mainLabelYCoord, labels_width, elements_height,
        editorWindow, NULL,
        GetModuleHandle(NULL), NULL);

    // Application path input
    applicationPathLabel = CreateWindowEx(
        0, "STATIC", "Application path:",
        WS_CHILD | WS_VISIBLE,
        labelXCoord, yCoord, labels_width, elements_height,
        editorWindow, NULL,
        GetModuleHandle(NULL), NULL);
    applicationPathTextInput = CreateWindowEx(
        WS_EX_CLIENTEDGE, // border
        "EDIT",
        get_application_path(highlighted_side),
        WS_CHILD | WS_VISIBLE | WS_BORDER,
        textInputXCoord, yCoord,
        text_inputs_width, elements_height,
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
        buttonsWidth, elements_height,
        editorWindow,
        (HMENU)APPLICATION_PATH_BUTTON_ID,
        GetModuleHandle(NULL),
        NULL);
    yCoord += elements_y_gap;

    // Icon path input
    iconPathLabel = CreateWindowEx(
        0, "STATIC", "Icon path:",
        WS_CHILD | WS_VISIBLE,
        labelXCoord, yCoord, labels_width, elements_height,
        editorWindow, NULL,
        GetModuleHandle(NULL), NULL);
    iconPathTextInput = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        "EDIT",
        get_icon_path(highlighted_side),
        WS_CHILD | WS_VISIBLE | WS_BORDER,
        textInputXCoord, yCoord,
        text_inputs_width, elements_height,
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
        buttonsWidth, elements_height,
        editorWindow,
        (HMENU)ICON_PATH_BUTTON_ID,
        GetModuleHandle(NULL),
        NULL);
    yCoord += elements_y_gap;

    // Colour input
    char colour_buffer[RGB_STR_SIZE];
    formatColourStr(colour_buffer, get_colour(highlighted_side));
    colourLabel = CreateWindowEx(
        0, "STATIC", "Hover background color:",
        WS_CHILD | WS_VISIBLE,
        labelXCoord, yCoord, labels_width, elements_height,
        editorWindow, NULL,
        GetModuleHandle(NULL), NULL);
    colourTextInput = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        "EDIT",
        colour_buffer,
        WS_CHILD | WS_VISIBLE | WS_BORDER,
        textInputXCoord, yCoord,
        text_inputs_width, elements_height,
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
        buttonsWidth, elements_height,
        editorWindow,
        (HMENU)COLOUR_BUTTON_ID,
        GetModuleHandle(NULL),
        NULL);
    yCoord += elements_y_gap;

    // Keep mouse wheel pressed button
    keep_mouse_wheel_pressed_checkbox = CreateWindowEx(
        0,
        "BUTTON",
        "Keep mouse wheel down",
        WS_CHILD | WS_VISIBLE | BS_CHECKBOX,
        labelXCoord, yCoord,
        labels_width, elements_height,
        editorWindow,
        (HMENU)KEEP_WHEEL_PRESSED_CHECKBOX_ID,
        GetModuleHandle(NULL),
        NULL);
    if (loadedHookInfoValue)
        CheckDlgButton(editorWindow, KEEP_WHEEL_PRESSED_CHECKBOX_ID, BST_CHECKED);

    // Save buttons
    saveButton = CreateWindowEx(
        0,
        "BUTTON",
        "Save changes",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        saveButtonXCoord, saveButtonYCoord,
        buttonsWidth, elements_height,
        editorWindow,
        (HMENU)SAVE_CHANGES_BUTTON_ID,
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

    int yCoord = isVerticallyCentered ? elements_start_y_coord + elements_y_gap : elements_start_y_coord + (elements_y_gap * 2);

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
        r.left + labels_width + elements_x_gap,
        yCoord,
        0, // width (SWP_NOSIZE)
        0, // height (SWP_NOSIZE)
        SWP_NOSIZE | SWP_NOZORDER);
    SetWindowPos(
        colourButton,
        NULL, // SWP_NOZORDER
        r.left + labels_width + text_inputs_width + elements_x_gap * 2,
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
        yCoord = elements_start_y_coord;

        if (!volumeStepLabel)
            volumeStepLabel = CreateWindowEx(
                0, "STATIC", "Volume step value",
                WS_CHILD | WS_VISIBLE,
                labelXCoord, yCoord, labels_width, elements_height,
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
                text_inputs_width, elements_height,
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

    case WM_DISPLAYCHANGE:
        calculateWindowLayout();
        relocateLayout();
        InvalidateRect(hwnd, NULL, TRUE);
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
                checkForChanges();
                overwriteChanges(&hasSomethingChanged);
                break;

            case KEEP_WHEEL_PRESSED_CHECKBOX_ID:
                boolean isChecked = IsDlgButtonChecked(hwnd, KEEP_WHEEL_PRESSED_CHECKBOX_ID);
                if (isChecked)
                    CheckDlgButton(hwnd, KEEP_WHEEL_PRESSED_CHECKBOX_ID, BST_UNCHECKED);
                else
                    CheckDlgButton(hwnd, KEEP_WHEEL_PRESSED_CHECKBOX_ID, BST_CHECKED);
                break;
            }
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lp);
}

static void calculateWindowLayout()
{
    const int SCREEN_WIDTH = GetSystemMetrics(SM_CXSCREEN);
    const int SCREEN_HEIGHT = GetSystemMetrics(SM_CYSCREEN);
    window_width = SCREEN_WIDTH * WINDOW_WIDTH_PERCENTUAL / 100;
    window_height = SCREEN_HEIGHT * WINDOW_HEIGHT_PERCENTUAL / 100;

    SetWindowPos(editorWindow,
                 NULL, // SWP_NOZORDER
                 0, 0, // SWP_NOMOVE
                 window_width, window_height,
                 SWP_NOMOVE | SWP_NOZORDER);

    createEllipseRegions(&ellipses_x_center, &ellipses_y_center, &inner_ellipse_half_width, &inner_ellipse_half_height, &outer_ellipse_half_width, &outer_ellipse_half_height,
                         window_width, window_height, ellipse_sides_points, 4, 12, 7, 22, 2, 0, 18);

    labels_width = calculateValueFromPercentage(13, TRUE, window_width, window_height);
    text_inputs_width = calculateValueFromPercentage(53, TRUE, window_width, window_height);
    buttonsWidth = calculateValueFromPercentage(7, TRUE, window_width, window_height);
    elements_height = calculateValueFromPercentage(5, FALSE, window_width, window_height);
    elements_y_gap = calculateValueFromPercentage(8, FALSE, window_width, window_height);
    elements_start_y_coord = calculateValueFromPercentage(12, FALSE, window_width, window_height);
    elements_x_gap = calculateValueFromPercentage(2, TRUE, window_width, window_height);

    mainLabelYCoord = calculateValueFromPercentage(4, FALSE, window_width, window_height);
    pixelsTakenOnXAxis = labels_width + text_inputs_width + buttonsWidth + elements_x_gap * 2; // the width required to hold all the elements on a single row
    yCoord = elements_start_y_coord;
    labelXCoord = (window_width - pixelsTakenOnXAxis) / 2; // allows the elements to be centered horizontally
    textInputXCoord = labelXCoord + labels_width + elements_x_gap;
    buttonXCoord = textInputXCoord + text_inputs_width + elements_x_gap;
    saveButtonXCoord = calculateValueFromPercentage(79, TRUE, window_width, window_height);
    resetButtonXCoord = saveButtonXCoord;
    saveButtonYCoord = calculateValueFromPercentage(48, FALSE, window_width, window_height);
    resetButtonYCoord = calculateValueFromPercentage(59, FALSE, window_width, window_height);

    // new new function to move and resize the elements
}
static void relocateLayout()
{
    SetWindowPos(mainLabelOnTop, NULL, (window_width - labels_width) / 2, mainLabelYCoord, labels_width, elements_height, SWP_NOZORDER);

    SetWindowPos(applicationPathLabel, NULL, labelXCoord, yCoord, labels_width, elements_height, SWP_NOZORDER);
    SetWindowPos(applicationPathTextInput, NULL, textInputXCoord, yCoord, text_inputs_width, elements_height, SWP_NOZORDER);
    SetWindowPos(applicationPathButton, NULL, buttonXCoord, yCoord, buttonsWidth, elements_height, SWP_NOZORDER);
    yCoord += elements_y_gap;
    SetWindowPos(iconPathLabel, NULL, labelXCoord, yCoord, labels_width, elements_height, SWP_NOZORDER);
    SetWindowPos(iconPathTextInput, NULL, textInputXCoord, yCoord, text_inputs_width, elements_height, SWP_NOZORDER);
    SetWindowPos(iconPathButton, NULL, buttonXCoord, yCoord, buttonsWidth, elements_height, SWP_NOZORDER);
    yCoord += elements_y_gap;
    SetWindowPos(colourLabel, NULL, labelXCoord, yCoord, labels_width, elements_height, SWP_NOZORDER);
    SetWindowPos(colourTextInput, NULL, textInputXCoord, yCoord, text_inputs_width, elements_height, SWP_NOZORDER);
    SetWindowPos(colourButton, NULL, buttonXCoord, yCoord, buttonsWidth, elements_height, SWP_NOZORDER);
    yCoord += elements_y_gap;
    SetWindowPos(keep_mouse_wheel_pressed_checkbox, NULL, labelXCoord, yCoord, labels_width, elements_height, SWP_NOZORDER);

    SetWindowPos(saveButton, NULL, saveButtonXCoord, saveButtonYCoord, buttonsWidth, elements_height, SWP_NOZORDER);

    yCoord = elements_start_y_coord;
    if (volumeStepLabel)
        SetWindowPos(volumeStepLabel, NULL, labelXCoord, yCoord, labels_width, elements_height, SWP_NOZORDER);
    if (volumeStepTextInput)
        SetWindowPos(volumeStepTextInput, NULL, textInputXCoord, yCoord, text_inputs_width, elements_height, SWP_NOZORDER);
    if (volumeStepUpDown)
        SetWindowPos(volumeStepUpDown, NULL, 0, 0, 0, 0, SWP_NOZORDER);

    // reset the areas in order to re-assign them to new regions in paint func
    circle_bottom_side_region = circle_left_side_region = circle_top_side_region = circle_right_side_region = 0;
    increase_volume_region = lower_volume_region = power_button_region = keyboard_button_region = mute_volume_region = 0;
}
int create_window(HINSTANCE inst)
{
    WNDCLASS wc = {0};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = inst;
    wc.lpszClassName = EDITOR_CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hIcon = (HICON)LoadImageA(inst, MAKEINTRESOURCEA(IDI_APP), IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR);

    RegisterClass(&wc);

    // calculate bottom center of screen and window size
    const int SCREEN_WIDTH = GetSystemMetrics(SM_CXSCREEN);
    const int SCREEN_HEIGHT = GetSystemMetrics(SM_CYSCREEN);

    window_width = SCREEN_WIDTH * WINDOW_WIDTH_PERCENTUAL / 100;
    window_height = SCREEN_HEIGHT * WINDOW_HEIGHT_PERCENTUAL / 100;

    editorWindow = CreateWindowEx(
        0,
        EDITOR_CLASS_NAME,
        "Mouse Tool Configuration Software",
        WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        0, 0, window_width, window_height,
        NULL,
        NULL,
        inst,
        NULL);
    if (editorWindow == NULL)
        return 1;

    // assignment of real saved values in the JSON file to local variables
    // loadedHookInfoValue is needed in the creation of the checkbox in createFields() so it needs to be assigned before that function runs
    loadedHookInfoValue = get_hook_info();
    newGeneralConfig.keep_mbuttondown_pressed = loadedHookInfoValue;
    newGeneralConfig.volume_change_step_value = get_volume_change_step();
    // calculate measures needed to draw the elements
    calculateWindowLayout();
    createFields();

    ShowWindow(editorWindow, SW_SHOW);
    UpdateWindow(editorWindow);

    return 0;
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
    const int SIDE_BUTTONS_WIDTH = calculateValueFromPercentage(4, TRUE, window_width, window_height);
    const int SIDE_BUTTONS_HEIGHT = SIDE_BUTTONS_WIDTH;
    const int X_ICON_OFFSET = (int)((SIDE_BUTTONS_WIDTH - ICONS_WIDTH) / 2);
    const int Y_ICON_OFFSET = (int)((SIDE_BUTTONS_HEIGHT - ICONS_HEIGHT) / 2);
    COLORREF border_colour;

    // increase volume button
    const int INCREASE_VOLUME_BUTTON_ID = 4;
    const int INCREASE_VOLUME_BUTTON_X1 = calculateValueFromPercentage(36, TRUE, window_width, window_height);  // top-left point's x coord
    const int INCREASE_VOLUME_BUTTON_Y1 = calculateValueFromPercentage(46, FALSE, window_width, window_height); // top-left point's y coord
    border_colour = btnNewConfig[INCREASE_VOLUME_BUTTON_ID].modified ? MODIFIED_OBJ_COLOUR : CLR_INVALID;
    drawSideButton(INCREASE_VOLUME_BUTTON_X1, INCREASE_VOLUME_BUTTON_Y1, INCREASE_VOLUME_BUTTON_X1 + SIDE_BUTTONS_WIDTH, INCREASE_VOLUME_BUTTON_Y1 + SIDE_BUTTONS_HEIGHT,
                   X_ICON_OFFSET, Y_ICON_OFFSET, (highlighted_side == INCREASE_VOLUME_BUTTON_ID), (increase_volume_region != NULL), FALSE, hdc, DEFAULT_COLOUR,
                   get_colour(INCREASE_VOLUME_BUTTON_ID), border_colour, get_icon(INCREASE_VOLUME_BUTTON_ID), &increase_volume_region);

    // lower volume button
    const int LOWER_VOLUME_BUTTON_ID = 5;
    const int LOWER_VOLUME_BUTTON_X1 = calculateValueFromPercentage(36, TRUE, window_width, window_height);  // top-left point's x coord
    const int LOWER_VOLUME_BUTTON_Y1 = calculateValueFromPercentage(58, FALSE, window_width, window_height); // top-left point's y coord
    border_colour = btnNewConfig[LOWER_VOLUME_BUTTON_ID].modified ? MODIFIED_OBJ_COLOUR : CLR_INVALID;
    drawSideButton(LOWER_VOLUME_BUTTON_X1, LOWER_VOLUME_BUTTON_Y1, LOWER_VOLUME_BUTTON_X1 + SIDE_BUTTONS_WIDTH, LOWER_VOLUME_BUTTON_Y1 + SIDE_BUTTONS_HEIGHT,
                   X_ICON_OFFSET, Y_ICON_OFFSET, (highlighted_side == LOWER_VOLUME_BUTTON_ID), (lower_volume_region != NULL), FALSE, hdc, DEFAULT_COLOUR,
                   get_colour(LOWER_VOLUME_BUTTON_ID), border_colour, get_icon(LOWER_VOLUME_BUTTON_ID), &lower_volume_region);

    // power button
    const int POWER_BUTTON_ID = 6;
    const int POWER_BUTTON_X1 = calculateValueFromPercentage(60, TRUE, window_width, window_height);  // top-left point's x coord
    const int POWER_BUTTON_Y1 = calculateValueFromPercentage(46, FALSE, window_width, window_height); // top-left point's y coord
    border_colour = btnNewConfig[POWER_BUTTON_ID].modified ? MODIFIED_OBJ_COLOUR : CLR_INVALID;
    drawSideButton(POWER_BUTTON_X1, POWER_BUTTON_Y1, POWER_BUTTON_X1 + SIDE_BUTTONS_WIDTH, POWER_BUTTON_Y1 + SIDE_BUTTONS_HEIGHT,
                   X_ICON_OFFSET, Y_ICON_OFFSET, (highlighted_side == POWER_BUTTON_ID), (power_button_region != NULL), FALSE, hdc, DEFAULT_COLOUR,
                   get_colour(POWER_BUTTON_ID), border_colour, get_icon(POWER_BUTTON_ID), &power_button_region);

    // keyboard button
    const int KEYBOARD_BUTTON_ID = 7;
    const int KEYBOARD_BUTTON_X1 = calculateValueFromPercentage(60, TRUE, window_width, window_height);  // top-left point's x coord
    const int KEYBOARD_BUTTON_Y1 = calculateValueFromPercentage(58, FALSE, window_width, window_height); // top-left point's y coord
    border_colour = btnNewConfig[KEYBOARD_BUTTON_ID].modified ? MODIFIED_OBJ_COLOUR : CLR_INVALID;
    drawSideButton(KEYBOARD_BUTTON_X1, KEYBOARD_BUTTON_Y1, KEYBOARD_BUTTON_X1 + SIDE_BUTTONS_WIDTH, KEYBOARD_BUTTON_Y1 + SIDE_BUTTONS_HEIGHT,
                   X_ICON_OFFSET, Y_ICON_OFFSET, (highlighted_side == KEYBOARD_BUTTON_ID), (keyboard_button_region != NULL), FALSE, hdc, DEFAULT_COLOUR,
                   get_colour(KEYBOARD_BUTTON_ID), border_colour, get_icon(KEYBOARD_BUTTON_ID), &keyboard_button_region);

    // mute / unmute volume button
    const int MUTE_VOLUME_BUTTON_ID = 8;                                                                    // ID 9 is also occupied by the other icon and colour of this button (volume muted / unmuted)
    const int MUTE_VOLUME_BUTTON_X1 = calculateValueFromPercentage(36, TRUE, window_width, window_height);  // top-left point's x coord
    const int MUTE_VOLUME_BUTTON_Y1 = calculateValueFromPercentage(70, FALSE, window_width, window_height); // top-left point's y coord
    border_colour = btnNewConfig[MUTE_VOLUME_BUTTON_ID].modified ? MODIFIED_OBJ_COLOUR : CLR_INVALID;
    drawSideButton(MUTE_VOLUME_BUTTON_X1, MUTE_VOLUME_BUTTON_Y1, MUTE_VOLUME_BUTTON_X1 + SIDE_BUTTONS_WIDTH, MUTE_VOLUME_BUTTON_Y1 + SIDE_BUTTONS_HEIGHT,
                   X_ICON_OFFSET, Y_ICON_OFFSET, (highlighted_side == MUTE_VOLUME_BUTTON_ID), (mute_volume_region != NULL), FALSE, hdc, DEFAULT_COLOUR,
                   get_colour(MUTE_VOLUME_BUTTON_ID), border_colour, get_icon(MUTE_VOLUME_BUTTON_ID), &mute_volume_region);

    EndPaint(hwnd, &window);
}