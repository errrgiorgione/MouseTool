#include <windows.h>

#include <stdio.h>
#include "../include/update_config.h"

SlotBtns btnNewConfig[TOTAL_OBJECTS - 1] = {0}; // modified field is now false
GeneralConfigOptions newGeneralConfig = {0};

void overwriteChanges(boolean workingOnCircleBtns, boolean hasSomethingChanged)
{
    if (!hasSomethingChanged)
        return; // the user modified nothing so it's useless to go ahead

    open_root();

    int configSlot;
    for (configSlot = 0; configSlot < (TOTAL_OBJECTS - 1); configSlot++)
    {
        if (btnNewConfig[configSlot].modified)
        {
            if (workingOnCircleBtns) // circle btns ONLY fields
            {
                update_applications_path(configSlot, btnNewConfig[configSlot].application_path);
                update_icons_path(configSlot, btnNewConfig[configSlot].icon_path);
            }

            // every button field
            update_colour(workingOnCircleBtns, configSlot, btnNewConfig[configSlot].colour);
        }
    }

    save_file();
    close_root();
}