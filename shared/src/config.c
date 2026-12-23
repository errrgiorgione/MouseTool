#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "../../shared/include/config.h"
#include "../../shared/include/parson.h"
#include "../../shared/include/logs.h"

#define JSON_PATH "data\\configuration.json"
#define WARNING_ICON_PATH "assets\\warning_icon.ico"

#define CIRCLE_SIDES_BUTTONS_NAME "circle_sides_applications"
#define SIDE_BUTTONS_NAME "side_applications"
#define APPLICATION_PATH_NAME "application_path"
#define ICON_PATH_NAME "icon_path"
#define COLOUR_NAME "colour"
#define VOLUME_CHANGE_NAME "volume_change_value"
#define KEEP_MBUTTONDOWN_PRESSED_NAME "keep_mbuttondown_pressed"
#define POWER_BUTTON_ACTION_CONFIG_NAME "power_button_action"
#define POWER_BUTTON_TRIGGER_CONFIG_NAME "power_button_click_trigger"
#define BATTERY_ICONS_ARRAY_NAME "battery_icons_path"

#define POWERBTN_TURNOFF_STRING_VALUE "poweroff"
#define POWERBTN_RESTART_STRING_VALUE "restart"
#define POWERBTN_SINGLE_CLICK_STRING_VALUE "single"
#define POWERBTN_DOUBLE_CLICK_STRING_VALUE "double"

static char logMessage[LEN_LOG_MESSAGES] = {0};
static char applications_path[4][MAX_PATH] = {0};
static HICON loaded_icons[TOTAL_OBJECTS];                 // last element must be the warning icon
static char loaded_icons_paths[CIRCLE_OBJECTS][MAX_PATH]; // only circle objs can have custom icons
static COLORREF loaded_colours[TOTAL_OBJECTS - 1];        // no need to count the warning icon here
static boolean hook_info;
static JSON_Value *root = 0;
static char json_path[MAX_PATH];
static JSON_Object *root_obj = 0;
static int volume_step = 0;
static boolean powerbtn_turnoff_action = TRUE; // TRUE = power off, FALSE = restart
static boolean powerbtn_single_click = TRUE;   // TRUE = single click, FALSE = double click
static HICON battery_state_icons[BATTERY_ICONS];

static boolean isExeFile(const char *path)
{
    // check if it's an exe valid and it's valid
    boolean isExe = FALSE, isValid = FALSE;

    /*
    GetBinaryTypeA returns non-zero value if the path points to a valid binary file, this includes .exe, .scr, .com, etc...
    At this moment this project as whole accepts only .exe binary files so the file gets checked with GetBinaryTypeA to test wheter it's a valid binary file but its extension also gets tested to check
    wheter it's a .exe binary file, ignoring the other binary files' extensions.
    Due to the way of proceeding of this code, GetBinaryTypeA must be run before the extension check.

    Also, GetBinaryTypeA may not be able to retreat the file if this is located in a protected folder (like C:\Program Files\WindowsApps), the script will therefore notifie the user and it will not
    proceed any further.
    */

    DWORD binaryType;
    isValid = GetBinaryTypeA(path, &binaryType) != 0;
    if (!isValid)
    {
        DWORD error = GetLastError();
        if (error == ERROR_ACCESS_DENIED)
        {
            callWarningMessageBox(warningMessageBoxTitleEditor, "The specified path is located in a protected folder and the necessary checks cannot be run on it. Please specify another path.");
            return FALSE;
        }
    }

    char *dot = strrchr(path, '.');
    path = dot;

    if (path)
    {
        if (!strcmp(path, ".exe"))
            isExe = TRUE;
    }
    else
        isExe = FALSE;

    return (isExe && isValid);
}
static boolean isIcoFile(const char *path)
{
    if (!strcmp(path, ""))
        return TRUE;
    /*
    To be improved by checking the ICO structure itself
    */
    char *dot = strrchr(path, '.');
    path = dot;

    if (!strcmp(path, ".ico"))
        return TRUE;
    return FALSE;
}
static JSON_Object *findMacroArea(char *area, int checkpoint_number)
{
    JSON_Object *obj = json_object_get_object(root_obj, area);
    if (!obj)
    {
        snprintf(logMessage, LEN_LOG_MESSAGES, "%s. Checkpoint %d\n", errorLogMessages[2], checkpoint_number);
        writeLogToFile(logMessage);
        callErrorMessageBox();
        exit(3); // close the script
    }
    return obj;
}
static COLORREF strToColour(char *colour_cpy)
{
    const char *delim = ",";
    const int COLOURS_COMPONENTS = 3;
    BYTE rgb_components[COLOURS_COMPONENTS];
    int x;
    for (x = 0; x < COLOURS_COMPONENTS; x++)
    {
        char *token;
        if (!x)
            token = strtok(colour_cpy, delim);
        else
            token = strtok(NULL, delim);

        int num = atoi(token);
        rgb_components[x] = (BYTE)num;
    }
    return RGB(rgb_components[0], rgb_components[1], rgb_components[2]);
}
static boolean isValidRGB(const char *str)
{
    int r, g, b;
    char extra;

    if (sscanf(str, "RGB(%d, %d, %d)%c", &r, &g, &b, &extra) != 3)
        return FALSE;

    return (r >= 0 && r <= 255 &&
            g >= 0 && g <= 255 &&
            b >= 0 && b <= 255);
}

void getAbsPath(char *dest, char *output)
{
    char exe_dir[MAX_PATH];
    GetModuleFileNameA(NULL, exe_dir, MAX_PATH);

    char *slash = strrchr(exe_dir, '\\');
    if (slash)
        *slash = '\0';

    snprintf(output, MAX_PATH, "%s\\%s", exe_dir, dest);
}
int open_root()
{
    getAbsPath(JSON_PATH, json_path);
    root = json_parse_file(json_path);

    if (!root)
    {
        strcpy(logMessage, errorLogMessages[1]);
        writeLogToFile(logMessage);
        callErrorMessageBox();
        return 2;
    }

    root_obj = json_value_get_object(root);
    if (!root_obj)
    {
        snprintf(logMessage, LEN_LOG_MESSAGES, "%s. Checkpoint 0", errorLogMessages[2]);
        writeLogToFile(logMessage);
        callErrorMessageBox();
        return 3;
    }

    return 0;
}
void close_root()
{
    if (root)
        json_value_free(root);
}
void save_file()
{
    json_serialize_to_file_pretty(root, json_path);
}

// read file functions
int load_applications_path()
{
    JSON_Object *circle_obj = findMacroArea(CIRCLE_SIDES_BUTTONS_NAME, 1);

    /*
    json_object_get_object 's 2nd parameter expects a const char * .
    As we know only the big circle displayed is customizable and it has 4 sides, we expect 4 JSON objects.
    We use a for loop to iterate though these 4 JSON objects, which gives us an iterator variable called 'i'.
    We can use 'i' to find the JSON objects in the JSON file by converting it to a char * using a null-terminated
    array and the snprintf() function.
    */
    /*
    No return statement is defined inside the loop so that the code can still work even if an Application path was not loaded. The tool will be partially
    (or completely in the worst case) unusable. Launcher.c will handle the moment when an user click on a side with no Application defined. The user will be
    notified of this problem.
    */

    int i;
    char json_index[2] = {'\0'};
    for (i = 0; i < CIRCLE_OBJECTS; i++)
    {
        snprintf(json_index, 2, "%d", i);
        JSON_Object *app = json_object_get_object(circle_obj, json_index);
        if (!app)
        {
            snprintf(logMessage, LEN_LOG_MESSAGES, "%s %d. Checkpoint 0\n", warningLogMessages[5], i);
            writeLogToFile(logMessage);
            setWarningFlag(TRUE);
            continue;
        }

        const char *path = json_object_get_string(app, APPLICATION_PATH_NAME);
        if (!path)
        {
            snprintf(logMessage, LEN_LOG_MESSAGES, "%s %d. Checkpoint 1\n", warningLogMessages[5], i);
            writeLogToFile(logMessage);
            setWarningFlag(TRUE);
            continue;
        }

        snprintf(applications_path[i], MAX_PATH, "%s", path);
    }

    return 0;
}
char *get_application_path(int side)
{
    return applications_path[side];
}
int load_volume_change_step()
{
    // If this value can't be loaded, the tool will assume it to be set to 10. The tool will keep running and the user will be notified.

    const int DEFAULT_VOLUME_STEP = 10;
    volume_step = (int)json_object_get_number(root_obj, VOLUME_CHANGE_NAME);
    if (!volume_step)
    {
        volume_step = DEFAULT_VOLUME_STEP;
        return 14;
    }
    return 0;
}
int get_volume_change_step()
{
    return volume_step;
}
int load_icons()
{
    // circle objects
    JSON_Object *obj = findMacroArea(CIRCLE_SIDES_BUTTONS_NAME, 2);

    /*
    The reason why no return statement are defined in the for loops is because even if an icon was missing, the tool can still work and do what it is intended
    to do as long as load_applications_path() is successfull. The user experience will be affected, but I do not believe this needs to make the tool stops its
    execution. The user will be notified of the problem.
    */

    int i;
    char json_index[2] = {'\0'};
    for (i = 0; i < CIRCLE_OBJECTS; i++)
    {
        HICON icon;
        snprintf(json_index, 2, "%d", i);
        JSON_Object *app = json_object_get_object(obj, json_index);
        if (!app)
        {
            loaded_icons[i] = NULL;
            snprintf(logMessage, LEN_LOG_MESSAGES, "%s %d. Checkpoint 0\n", warningLogMessages[0], i);
            writeLogToFile(logMessage);
            setWarningFlag(TRUE);
            continue;
        }

        // nothing happens in case ICON_PATH_NAME is NULL because APPLICATION_PATH_NAME can still be checked to get an icon
        const char *path = json_object_get_string(app, ICON_PATH_NAME);

        if (!(strcmp(path, "")))
        {
            path = json_object_get_string(app, APPLICATION_PATH_NAME);
            if (path)
                icon = ExtractIcon(GetModuleHandle(NULL), path, 0);
        }
        else
        {
            char absoluteIconPath[MAX_PATH], path_temp[MAX_PATH];
            strcpy(path_temp, path);
            getAbsPath(path_temp, absoluteIconPath);
            icon = LoadImage(GetModuleHandle(NULL), absoluteIconPath, IMAGE_ICON, ICONS_WIDTH, ICONS_HEIGHT, LR_LOADFROMFILE);
        }

        if (!icon)
        {
            loaded_icons[i] = NULL;
            snprintf(logMessage, LEN_LOG_MESSAGES, "%s %d. Checkpoint 1\n", warningLogMessages[0], i);
            writeLogToFile(logMessage);
            setWarningFlag(TRUE);
            continue;
        }

        if (isExeFile(path))
            path = "";
        strcpy(loaded_icons_paths[i], path);
        loaded_icons[i] = icon;
    }

    // side objects
    obj = findMacroArea(SIDE_BUTTONS_NAME, 3);

    for (i = 0; i < SIDE_OBJECTS; i++)
    {
        HICON icon;
        snprintf(json_index, 2, "%d", i);
        JSON_Object *app = json_object_get_object(obj, json_index);
        if (!app)
        {
            loaded_icons[i + CIRCLE_OBJECTS] = NULL;
            snprintf(logMessage, LEN_LOG_MESSAGES, "%s %d. Checkpoint 2\n", warningLogMessages[0], i + CIRCLE_OBJECTS);
            writeLogToFile(logMessage);
            setWarningFlag(TRUE);
            continue;
        }

        // nothing happens in case ICON_PATH_NAME is NULL because APPLICATION_PATH_NAME can still be checked to get an icon
        const char *path = json_object_get_string(app, ICON_PATH_NAME);

        icon = LoadImage(GetModuleHandle(NULL), path, IMAGE_ICON, ICONS_WIDTH, ICONS_HEIGHT, LR_LOADFROMFILE);
        if (!icon)
        {
            loaded_icons[i + CIRCLE_OBJECTS] = NULL;
            snprintf(logMessage, LEN_LOG_MESSAGES, "%s %d. Checkpoint 3\n", warningLogMessages[0], i + CIRCLE_OBJECTS);
            writeLogToFile(logMessage);
            setWarningFlag(TRUE);
            continue;
        }

        loaded_icons[i + CIRCLE_OBJECTS] = icon;
    }

    // load warning icon
    char absWarningIconPath[MAX_PATH];
    getAbsPath(WARNING_ICON_PATH, absWarningIconPath);
    loaded_icons[TOTAL_OBJECTS - 1] = LoadImage(GetModuleHandle(NULL), absWarningIconPath, IMAGE_ICON, ICONS_WIDTH, ICONS_HEIGHT, LR_LOADFROMFILE);

    // load battery icons
    JSON_Array *icons_array = json_object_get_array(root_obj, BATTERY_ICONS_ARRAY_NAME);
    int count = json_array_get_count(icons_array);
    for (int i = 0; i < count; i++)
    {
        char batteryIconAbsPath[MAX_PATH], temp[MAX_PATH];
        const char *icon_path = json_array_get_string(icons_array, i);
        strcpy(temp, icon_path);
        getAbsPath(temp, batteryIconAbsPath);

        HICON icon = LoadImage(GetModuleHandle(NULL), batteryIconAbsPath, IMAGE_ICON, ICONS_WIDTH, ICONS_HEIGHT, LR_LOADFROMFILE);
        if (!icon)
        {
            battery_state_icons[i] = NULL;
            snprintf(logMessage, LEN_LOG_MESSAGES, "%s %d. Checkpoint 4\n", warningLogMessages[0], i);
            writeLogToFile(logMessage);
            setWarningFlag(TRUE);
            continue;
        }
        battery_state_icons[i] = icon;
    }

    return 0;
}
char *get_icon_path(int index)
{
    // only works from index 0 to 3 (CIRCLE_OBJECTS)
    return loaded_icons_paths[index];
}
HICON get_icon(int index)
{
    return loaded_icons[index];
}
HICON get_battery_icon(int index)
{
    return battery_state_icons[index];
}
int load_colours()
{
    // circle objects
    JSON_Object *obj = findMacroArea(CIRCLE_SIDES_BUTTONS_NAME, 4);

    /*
    No return statements in the loop because even if a color can't be loaded the tool can still operate normally.
    The user will be notified of the error and the DEFAULT_COLOR will be applied where the chosen color couldn't be loaded.
    */

    const COLORREF DEFAULT_COLOR = RGB(173, 216, 230);
    int i, x;
    char json_index[2] = {'\0'};
    for (i = 0; i < CIRCLE_OBJECTS; i++)
    {
        snprintf(json_index, 2, "%d", i);
        JSON_Object *app = json_object_get_object(obj, json_index);
        if (!app)
        {
            snprintf(logMessage, LEN_LOG_MESSAGES, "%s %d. Checkpoint 0\n", warningLogMessages[1], i);
            writeLogToFile(logMessage);
            setWarningFlag(TRUE);
            loaded_colours[i] = DEFAULT_COLOR;
            continue;
        }

        const char *colour_str = json_object_get_string(app, COLOUR_NAME);
        if (!colour_str)
        {
            snprintf(logMessage, LEN_LOG_MESSAGES, "%s %d. Checkpoint 1\n", warningLogMessages[1], i);
            writeLogToFile(logMessage);
            setWarningFlag(TRUE);
            loaded_colours[i] = DEFAULT_COLOR;
            continue;
        }

        char color_cpy[16]; // enough to hold a RGB string like "rrr,ggg,bbb"
        strcpy(color_cpy, colour_str);
        loaded_colours[i] = strToColour(color_cpy);
    }

    // side objects
    obj = findMacroArea(SIDE_BUTTONS_NAME, 5);

    for (i = 0; i < SIDE_OBJECTS; i++)
    {
        snprintf(json_index, 2, "%d", i);
        JSON_Object *app = json_object_get_object(obj, json_index);
        if (!app)
        {
            snprintf(logMessage, LEN_LOG_MESSAGES, "%s %d. Checkpoint 2\n", warningLogMessages[1], i + CIRCLE_OBJECTS);
            writeLogToFile(logMessage);
            setWarningFlag(TRUE);
            loaded_colours[i + CIRCLE_OBJECTS] = DEFAULT_COLOR;
            continue;
        }

        const char *colour_str = json_object_get_string(app, COLOUR_NAME);
        if (!colour_str)
        {
            snprintf(logMessage, LEN_LOG_MESSAGES, "%s %d. Checkpoint 3\n", warningLogMessages[1], i + CIRCLE_OBJECTS);
            writeLogToFile(logMessage);
            setWarningFlag(TRUE);
            loaded_colours[i + CIRCLE_OBJECTS] = DEFAULT_COLOR;
            continue;
        }

        char color_cpy[16]; // enough to hold a RGB string like "rrr,ggg,bbb"
        strcpy(color_cpy, colour_str);
        loaded_colours[i + CIRCLE_OBJECTS] = strToColour(color_cpy);
    }

    return 0;
}
COLORREF get_colour(int index)
{
    return loaded_colours[index];
}
int load_hook_info()
{
    // If this value can't be loaded, the tool will assume it to be false. The tool will keep running and the user will be notified.
    int value = json_object_get_boolean(root_obj, KEEP_MBUTTONDOWN_PRESSED_NAME);

    if (value == -1)
    {
        hook_info = FALSE;
        return 13;
    }

    hook_info = (boolean)value;
    return 0;
}
boolean get_hook_info()
{
    return hook_info;
}
int load_power_button_info()
{
    /*
    If this value can't be loaded, the tool will assume it to be POWERBTN_TURNOFF_STRING_VALUE. The tool will keep running and the user will be notified.
    Also, if the value is unexpected (not POWERBTN_TURNOFF_STRING_VALUE nor POWERBTN_RESTART_STRING_VALUE) then assume it to be POWERBTN_TURNOFF_STRING_VALUE
    The value is converted in boolean as it's easier to use than strings. The question the boolean answer is: does the button turn the computer off? If not, it restarts it
    */
    const char *actionValue = json_object_get_string(root_obj, POWER_BUTTON_ACTION_CONFIG_NAME);
    if (actionValue == NULL || (strcmp(actionValue, POWERBTN_TURNOFF_STRING_VALUE) && strcmp(actionValue, POWERBTN_RESTART_STRING_VALUE)))
    {
        powerbtn_turnoff_action = TRUE;
        return 16;
    }

    powerbtn_turnoff_action = !strcmp(actionValue, POWERBTN_TURNOFF_STRING_VALUE) ? TRUE : FALSE;

    /*
    Now retrieve the other value about this button. This indicates if the user must click once or twice (as security feature) to trigger the power button's action.
    If the value is unexpected (not POWERBTN_SINGLE_CLICK_STRING_VALUE nor POWERBTN_DOUBLE_CLICK_STRING_VALUE) then assume it to be POWERBTN_SINGLE_CLICK_STRING_VALUE.
    This value is converted to boolean as well as it's easier to use than strings. The question the boolean answer is: does the user need to click one to run the action?
    */
    const char *triggerValue = json_object_get_string(root_obj, POWER_BUTTON_TRIGGER_CONFIG_NAME);
    if (triggerValue == NULL || (strcmp(triggerValue, POWERBTN_SINGLE_CLICK_STRING_VALUE) && strcmp(triggerValue, POWERBTN_DOUBLE_CLICK_STRING_VALUE)))
    {
        powerbtn_single_click = TRUE;
        return 16;
    }

    powerbtn_single_click = !strcmp(triggerValue, POWERBTN_SINGLE_CLICK_STRING_VALUE) ? TRUE : FALSE;
    return 0;
}
boolean get_power_button_action()
{
    return powerbtn_turnoff_action;
}
boolean get_power_button_trigger()
{
    return powerbtn_single_click;
}

int loadAllFieldsConfiguration()
{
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
        strcpy(logMessage, warningLogMessages[2]);
        writeLogToFile(logMessage);
        setWarningFlag(TRUE);
    }

    result_code = load_volume_change_step();
    if (result_code)
    {
        strcpy(logMessage, warningLogMessages[3]);
        writeLogToFile(logMessage);
        setWarningFlag(TRUE);
    }

    result_code = load_power_button_info();
    if (result_code)
    {
        strcpy(logMessage, warningLogMessages[4]);
        writeLogToFile(logMessage);
        setWarningFlag(TRUE);
    }

    close_root();
    return 0;
}

// write to file functions
boolean update_applications_path(int index, char *newValue)
{
    if (!strcmp(newValue, applications_path[index]))
        return FALSE;

    if (!isExeFile(newValue))
    {
        callWarningMessageBox(warningMessageBoxTitleEditor, "Software specified in application path must be a valid .exe file");
        return FALSE;
    }

    JSON_Object *obj = findMacroArea(CIRCLE_SIDES_BUTTONS_NAME, 6);

    char json_index[2] = {'\0'};
    snprintf(json_index, 2, "%d", index);
    JSON_Object *element = json_object_get_object(obj, json_index);

    JSON_Status status = json_object_set_string(element, APPLICATION_PATH_NAME, newValue);
    if (status == JSONFailure)
    {
        callWarningMessageBox(warningMessageBoxTitleEditor, "Failed to set the new software specified in application path.");
        // JSON_Status doesn't give any additional information on why the operation failed so writing it to log would be useless
        return FALSE;
    }
    return TRUE;
}
boolean update_icons_path(int index, char *newValue)
{
    if (!strcmp(newValue, loaded_icons_paths[index]))
        return FALSE;

    // newValue might be empty string (the script will then use the icon of the exe file specified in application path)
    if (!isIcoFile(newValue))
    {
        callWarningMessageBox(warningMessageBoxTitleEditor, "Icon specified in icon path must be a valid .ico file");
        return FALSE;
    }

    JSON_Object *obj = findMacroArea(CIRCLE_SIDES_BUTTONS_NAME, 7);

    char json_index[2] = {'\0'};
    snprintf(json_index, 2, "%d", index);
    JSON_Object *element = json_object_get_object(obj, json_index);

    JSON_Status status = json_object_set_string(element, ICON_PATH_NAME, newValue);
    if (status == JSONFailure)
    {
        callWarningMessageBox(warningMessageBoxTitleEditor, "Failed to set the new icon specified in icon path.");
        // JSON_Status doesn't give any additional information on why the operation failed so writing it to log would be useless
        return FALSE;
    }
    return TRUE;
}
boolean update_colour(boolean workingOnCircleBtns, int index, char *newValue)
{
    if (strToColour(newValue) == loaded_colours[index])
        return FALSE;
    if (!isValidRGB(newValue))
    {
        callWarningMessageBox(warningMessageBoxTitleEditor, "Specified colour is not valid.");
        return FALSE;
    }

    JSON_Object *obj = findMacroArea(workingOnCircleBtns ? CIRCLE_SIDES_BUTTONS_NAME : SIDE_BUTTONS_NAME, 8);

    index = workingOnCircleBtns ? index : (index - CIRCLE_OBJECTS);
    char json_index[2] = {'\0'};
    snprintf(json_index, 2, "%d", index);
    JSON_Object *element = json_object_get_object(obj, json_index);

    JSON_Status status = json_object_set_string(element, COLOUR_NAME, newValue);
    if (status == JSONFailure)
    {
        callWarningMessageBox(warningMessageBoxTitleEditor, "Failed to set the new specified colour.");
        // JSON_Status doesn't give any additional information on why the operation failed so writing it to log would be useless
        return FALSE;
    }
    return TRUE;
}
boolean update_general_options(int newVolumeStepValue, boolean newKeepButtonPressedValue, boolean newPowerButtonAction, boolean newPowerButtonTrigger)
{
    /*
    The variable "result" keeps track if AT LEAST ONE of the general option has been successfully overwritten. This is essential as if even just one of the four
    general options has been successfully overwritten and saved the user must be notified with a successfull message, the user will be notified of the other three
    failed operations in the if statements below.
    */

    boolean result = FALSE;
    JSON_Status status;
    if (newVolumeStepValue != volume_step) // if the user changed the value, then update it
    {
        status = json_object_set_number(root_obj, VOLUME_CHANGE_NAME, newVolumeStepValue);
        if (status == JSONFailure)
        {
            callWarningMessageBox(warningMessageBoxTitleEditor, "Failed to set the new specified volume step value.");
            // JSON_Status doesn't give any additional information on why the operation failed so writing it to log would be useless
            result = FALSE;
        }
        else
            result = TRUE;
    }
    if (newKeepButtonPressedValue != hook_info)
    {
        status = json_object_set_boolean(root_obj, KEEP_MBUTTONDOWN_PRESSED_NAME, newKeepButtonPressedValue);
        if (status == JSONFailure)
        {
            callWarningMessageBox(warningMessageBoxTitleEditor, "Failed to change the hold-to-activate preference");
            // JSON_Status doesn't give any additional information on why the operation failed so writing it to log would be useless
            result = result ? TRUE : FALSE;
        }
        else
            result = TRUE;
    }
    if (newPowerButtonAction != powerbtn_turnoff_action)
    {
        char newValue[32];
        snprintf(newValue, sizeof(newValue), "%s", newPowerButtonAction ? POWERBTN_TURNOFF_STRING_VALUE : POWERBTN_RESTART_STRING_VALUE);
        status = json_object_set_string(root_obj, POWER_BUTTON_ACTION_CONFIG_NAME, newValue);
        if (status == JSONFailure)
        {
            callWarningMessageBox(warningMessageBoxTitleEditor, "Failed to change the power button's action");
            // JSON_Status doesn't give any additional information on why the operation failed so writing it to log would be useless
            result = result ? TRUE : FALSE;
        }
        else
            result = TRUE;
    }
    if (newPowerButtonTrigger != powerbtn_single_click)
    {
        char newValue[32];
        snprintf(newValue, sizeof(newValue), "%s", newPowerButtonTrigger ? POWERBTN_SINGLE_CLICK_STRING_VALUE : POWERBTN_DOUBLE_CLICK_STRING_VALUE);
        status = json_object_set_string(root_obj, POWER_BUTTON_TRIGGER_CONFIG_NAME, newValue);
        if (status == JSONFailure)
        {
            callWarningMessageBox(warningMessageBoxTitleEditor, "Failed to change the power button's trigger");
            // JSON_Status doesn't give any additional information on why the operation failed so writing it to log would be useless
            result = result ? TRUE : FALSE;
        }
        else
            result = TRUE;
    }
    return result;
}