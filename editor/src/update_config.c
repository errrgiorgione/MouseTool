#include <windows.h>
#include "../include/update_config.h"
#include "../../shared/include/ipc.h"

SlotBtns btnNewConfig[TOTAL_OBJECTS - 1] = {0}; // modified field is now false
GeneralConfigOptions newGeneralConfig = {0};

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

// once the changes have been saved, the script must treat the newly saved values as the new fixed values to which it can compare some other new values the user modifies
// after the first save
static void resetLoadedValues(boolean *hasSomethingChanged)
{
    *hasSomethingChanged = FALSE;
    memset(btnNewConfig, 0, sizeof(btnNewConfig));
    loadAllFieldsConfiguration();
}
static void notify_user()
{
    MessageBox(NULL, "Changes saved", "Editor message", MB_OK | MB_ICONINFORMATION);
}
static void notify_tool()
{
    HWND tool = FindWindowA(MOUSE_TOOL_CLASS_NAME, NULL);
    if (tool)
        PostMessage(tool, WM_APP_RELOAD_JSON, 0, 0);
}

void overwriteChanges(boolean *hasSomethingChanged)
{
    if (!*hasSomethingChanged)
        return; // the user modified nothing so it's useless to go ahead

    open_root();

    /*
    Variable "success" must keep track if AT LEAST ONE update operation has been successfull. If so, the user must be notified with a succesfull message. If not,
    the single update functions will alert the user of the failed operations
    */
    boolean success = FALSE;

    // btns configuration options
    int configSlot;
    for (configSlot = 0; configSlot < (TOTAL_OBJECTS - 1); configSlot++)
    {
        if (btnNewConfig[configSlot].modified)
        {
            boolean workingOnCircleBtns = (configSlot > (CIRCLE_OBJECTS - 1)) ? FALSE : TRUE;
            if (workingOnCircleBtns) // circle btns ONLY fields
            {
                success = update_applications_path(configSlot, btnNewConfig[configSlot].application_path);
                success = update_icons_path(configSlot, btnNewConfig[configSlot].icon_path) ? TRUE : (success ? TRUE : FALSE);
            }

            // every button has this field
            char temp[RGB_STR_SIZE] = {0};
            strcpy(temp, btnNewConfig[configSlot].colour);
            formatColourStrForFile(temp);
            success = update_colour(workingOnCircleBtns, configSlot, temp) ? TRUE : (success ? TRUE : FALSE);
        }
    }

    // general configuration options
    if (newGeneralConfig.modified)
        success = update_general_options(newGeneralConfig.volume_change_step_value, newGeneralConfig.keep_mbuttondown_pressed, newGeneralConfig.power_button_poweroff,
                                         newGeneralConfig.power_button_single_click)
                      ? TRUE
                      : (success ? TRUE : FALSE);

    save_file(); // save anyway, if something was wrong in the new values the previous update_x functions handled it
    close_root();

    if (success)
    {
        notify_user();
        notify_tool();
        resetLoadedValues(hasSomethingChanged);
    }
}