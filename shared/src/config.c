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

static char applications_path[4][MAX_PATH] = {0};
static HICON loaded_icons[TOTAL_OBJECTS];                 // last element must be the warning icon
static char loaded_icons_paths[CIRCLE_OBJECTS][MAX_PATH]; // only circle objs can have custom icons
static COLORREF loaded_colors[TOTAL_OBJECTS - 1];         // no need to count the warning icon here
static boolean hook_info;
static JSON_Value *root = 0;
static char json_path[MAX_PATH];
static JSON_Object *root_obj = 0;
static int volume_step = 0;

static boolean isExeFile(const char *buffer)
{
    char *dot = strrchr(buffer, '.');
    buffer = dot;

    if (!strcmp(buffer, ".exe"))
        return TRUE;
    return FALSE;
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
        writeLogToFile(errorLogMessages[1]);
        callErrorMessageBox();
        return 2;
    }

    root_obj = json_value_get_object(root);
    if (!root_obj)
    {
        writeLogToFile(errorLogMessages[2]);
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
    JSON_Object *circle_obj = json_object_get_object(root_obj, CIRCLE_SIDES_BUTTONS_NAME);
    if (!circle_obj)
    {
        writeLogToFile(errorLogMessages[2]);
        callErrorMessageBox();
        return 3;
    }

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

    char logBuffer[LEN_LOG_MESSAGES];
    int i;
    char json_index[2] = {'\0'};
    for (i = 0; i < CIRCLE_OBJECTS; i++)
    {
        snprintf(json_index, 2, "%d", i);
        JSON_Object *app = json_object_get_object(circle_obj, json_index);
        if (!app)
        {
            snprintf(logBuffer, LEN_LOG_MESSAGES, "%s %d\n", warningLogMessages[4], i);
            writeLogToFile(logBuffer);
            setWarningFlag(TRUE);
            continue;
        }

        const char *path = json_object_get_string(app, APPLICATION_PATH_NAME);
        if (!path)
        {
            snprintf(logBuffer, LEN_LOG_MESSAGES, "%s %d\n", warningLogMessages[4], i);
            writeLogToFile(logBuffer);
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
    JSON_Object *circle_obj = json_object_get_object(root_obj, CIRCLE_SIDES_BUTTONS_NAME);
    if (!circle_obj)
    {
        writeLogToFile(errorLogMessages[2]);
        callErrorMessageBox();
        return 3;
    }

    /*
    The reason why no return statement are defined in the for loops is because even if an icon was missing, the tool can still work and do what it is intended
    to do as long as load_applications_path() is successfull. The user experience will be affected, but I do not believe this needs to make the tool stops its
    execution. The user will be noticed of the problem.
    */

    char logBuffer[LEN_LOG_MESSAGES];
    int i;
    char json_index[2] = {'\0'};
    for (i = 0; i < CIRCLE_OBJECTS; i++)
    {
        HICON icon;
        snprintf(json_index, 2, "%d", i);
        JSON_Object *app = json_object_get_object(circle_obj, json_index);
        if (!app)
        {
            loaded_icons[i] = NULL;
            snprintf(logBuffer, LEN_LOG_MESSAGES, "%s %d\n", warningLogMessages[0], i);
            writeLogToFile(logBuffer);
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
            icon = LoadImage(GetModuleHandle(NULL), path, IMAGE_ICON, ICONS_WIDTH, ICONS_HEIGHT, LR_LOADFROMFILE);
        }

        if (!icon)
        {
            loaded_icons[i] = NULL;
            snprintf(logBuffer, LEN_LOG_MESSAGES, "%s %d\n", warningLogMessages[0], i);
            writeLogToFile(logBuffer);
            setWarningFlag(TRUE);
            continue;
        }

        if (isExeFile(path))
            path = "";
        strcpy(loaded_icons_paths[i], path);
        loaded_icons[i] = icon;
    }

    // side objects
    circle_obj = json_object_get_object(root_obj, SIDE_BUTTONS_NAME);
    if (!circle_obj)
    {
        writeLogToFile(errorLogMessages[2]);
        callErrorMessageBox();
        return 3;
    }

    for (i = 0; i < SIDE_OBJECTS; i++)
    {
        HICON icon;
        snprintf(json_index, 2, "%d", i);
        JSON_Object *app = json_object_get_object(circle_obj, json_index);
        if (!app)
        {
            loaded_icons[i + CIRCLE_OBJECTS] = NULL;
            snprintf(logBuffer, LEN_LOG_MESSAGES, "%s %d\n", warningLogMessages[0], i + CIRCLE_OBJECTS);
            writeLogToFile(logBuffer);
            setWarningFlag(TRUE);
            continue;
        }

        // nothing happens in case ICON_PATH_NAME is NULL because APPLICATION_PATH_NAME can still be checked to get an icon
        const char *path = json_object_get_string(app, ICON_PATH_NAME);

        icon = LoadImage(GetModuleHandle(NULL), path, IMAGE_ICON, ICONS_WIDTH, ICONS_HEIGHT, LR_LOADFROMFILE);
        if (!icon)
        {
            loaded_icons[i + CIRCLE_OBJECTS] = NULL;
            snprintf(logBuffer, LEN_LOG_MESSAGES, "%s %d\n", warningLogMessages[0], i + CIRCLE_OBJECTS);
            writeLogToFile(logBuffer);
            setWarningFlag(TRUE);
            continue;
        }

        loaded_icons[i + CIRCLE_OBJECTS] = icon;
    }

    // load warning icon
    char absWarningIconPath[MAX_PATH];
    getAbsPath(WARNING_ICON_PATH, absWarningIconPath);
    loaded_icons[TOTAL_OBJECTS - 1] = LoadImage(GetModuleHandle(NULL), absWarningIconPath, IMAGE_ICON, ICONS_WIDTH, ICONS_HEIGHT, LR_LOADFROMFILE);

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
int load_colours()
{
    // circle objects
    JSON_Object *circle_obj = json_object_get_object(root_obj, CIRCLE_SIDES_BUTTONS_NAME);
    if (!circle_obj)
    {
        writeLogToFile(errorLogMessages[2]);
        callErrorMessageBox();
        return 3;
    }

    /*
    No return statements in the loop because even if a color can't be loaded the tool can still operate normally.
    The user will be notified of the error and the DEFAULT_COLOR will be applied where the chosen color couldn't be loaded.
    */

    char log[LEN_LOG_MESSAGES];
    const COLORREF DEFAULT_COLOR = RGB(173, 216, 230);
    int i, x;
    char json_index[2] = {'\0'};
    for (i = 0; i < CIRCLE_OBJECTS; i++)
    {
        snprintf(json_index, 2, "%d", i);
        JSON_Object *app = json_object_get_object(circle_obj, json_index);
        if (!app)
        {
            snprintf(log, LEN_LOG_MESSAGES, "%s %d\n", warningLogMessages[1], i);
            writeLogToFile(log);
            setWarningFlag(TRUE);
            loaded_colors[i] = DEFAULT_COLOR;
            continue;
        }

        const char *colour_str = json_object_get_string(app, COLOUR_NAME);
        if (!colour_str)
        {
            snprintf(log, LEN_LOG_MESSAGES, "%s %d\n", warningLogMessages[1], i);
            writeLogToFile(log);
            setWarningFlag(TRUE);
            loaded_colors[i] = DEFAULT_COLOR;
            continue;
        }

        char color_cpy[16]; // enough to hold a RGB string like "rrr,ggg,bbb"
        strcpy(color_cpy, colour_str);

        const char *delim = ",";
        const int COLOURS_COMPONENTS = 3;
        BYTE rgb_components[3];
        for (x = 0; x < COLOURS_COMPONENTS; x++)
        {
            char *token;
            if (!x)
                token = strtok(color_cpy, delim);
            else
                token = strtok(NULL, delim);

            int num = atoi(token);
            rgb_components[x] = (BYTE)num;
        }

        loaded_colors[i] = RGB(rgb_components[0], rgb_components[1], rgb_components[2]);
    }

    // side objects
    circle_obj = json_object_get_object(root_obj, SIDE_BUTTONS_NAME);
    if (!circle_obj)
    {
        writeLogToFile(errorLogMessages[2]);
        callErrorMessageBox();
        return 3;
    }

    for (i = 0; i < SIDE_OBJECTS; i++)
    {
        snprintf(json_index, 2, "%d", i);
        JSON_Object *app = json_object_get_object(circle_obj, json_index);
        if (!app)
        {
            snprintf(log, LEN_LOG_MESSAGES, "%s %d\n", warningLogMessages[1], i + CIRCLE_OBJECTS);
            writeLogToFile(log);
            setWarningFlag(TRUE);
            loaded_colors[i + CIRCLE_OBJECTS] = DEFAULT_COLOR;
            continue;
        }

        const char *colour_str = json_object_get_string(app, COLOUR_NAME);
        if (!colour_str)
        {
            snprintf(log, LEN_LOG_MESSAGES, "%s %d\n", warningLogMessages[1], i + CIRCLE_OBJECTS);
            writeLogToFile(log);
            setWarningFlag(TRUE);
            loaded_colors[i + CIRCLE_OBJECTS] = DEFAULT_COLOR;
            continue;
        }

        char color_cpy[16]; // enough to hold a RGB string like "rrr,ggg,bbb"
        strcpy(color_cpy, colour_str);

        const char *delim = ",";
        const int COLOURS_COMPONENTS = 3;
        BYTE rgb_components[3];
        for (x = 0; x < COLOURS_COMPONENTS; x++)
        {
            char *token;
            if (!x)
                token = strtok(color_cpy, delim);
            else
                token = strtok(NULL, delim);

            int num = atoi(token);
            rgb_components[x] = (BYTE)num;
        }

        loaded_colors[i + CIRCLE_OBJECTS] = RGB(rgb_components[0], rgb_components[1], rgb_components[2]);
    }

    return 0;
}
COLORREF get_colour(int index)
{
    return loaded_colors[index];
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
    return 0;
}

// write to file functions
void update_applications_path(int index, char *newValue)
{
    JSON_Object *obj = json_object_get_object(root_obj, CIRCLE_SIDES_BUTTONS_NAME);

    char json_index[2] = {'\0'};
    snprintf(json_index, 2, "%d", index);
    JSON_Object *element = json_object_get_object(obj, json_index);

    JSON_Status status = json_object_set_string(element, APPLICATION_PATH_NAME, newValue);
}
void update_icons_path(int index, char *newValue)
{
    JSON_Object *obj = json_object_get_object(root_obj, CIRCLE_SIDES_BUTTONS_NAME);

    char json_index[2] = {'\0'};
    snprintf(json_index, 2, "%d", index);
    JSON_Object *element = json_object_get_object(obj, json_index);

    /*
    In case of no icon_path specified in the JSON file, the script uses the icon of the exe file specified in application_path.
    Due to this behaviour, in form.c the icon path input is set to the exe file
    */

    JSON_Status status = json_object_set_string(element, ICON_PATH_NAME, newValue);
}
void update_colour(boolean workingOnCircleBtns, int index, char *newValue)
{
    JSON_Object *obj = json_object_get_object(root_obj, workingOnCircleBtns ? CIRCLE_SIDES_BUTTONS_NAME : SIDE_BUTTONS_NAME);

    index = workingOnCircleBtns ? index : (index - CIRCLE_OBJECTS);
    char json_index[2] = {'\0'};
    snprintf(json_index, 2, "%d", index);
    JSON_Object *element = json_object_get_object(obj, json_index);

    JSON_Status status = json_object_set_string(element, COLOUR_NAME, newValue);
}
void update_general_options(int newVolumeStepValue, boolean newKeepButtonPressedValue)
{
    JSON_Status status;
    if (newVolumeStepValue != volume_step) // if the user changed the value, then update it
        status = json_object_set_number(root_obj, VOLUME_CHANGE_NAME, newVolumeStepValue);
    if (newKeepButtonPressedValue != hook_info)
        status = json_object_set_boolean(root_obj, KEEP_MBUTTONDOWN_PRESSED_NAME, newKeepButtonPressedValue);
}