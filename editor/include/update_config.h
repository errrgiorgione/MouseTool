#ifndef UPDATE_CONFIG_H
#define UPDATE_CONFIG_H
#define RGB_STR_SIZE 32

#include "../../shared/include/config.h"

void overwriteChanges(boolean *);

typedef struct
{
    char application_path[MAX_PATH];
    char icon_path[MAX_PATH];
    char colour[RGB_STR_SIZE]; // RGB(RRR, GGG, BBB) + '\0'
    boolean modified;
} SlotBtns;
typedef struct
{
    int volume_change_step_value;
    boolean keep_mbuttondown_pressed;
    boolean power_button_poweroff;
    boolean power_button_single_click;
    boolean modified;
} GeneralConfigOptions; // to add turn off / reset option

extern SlotBtns btnNewConfig[TOTAL_OBJECTS - 1];
extern GeneralConfigOptions newGeneralConfig;

#endif