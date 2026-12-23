#ifndef CONFIG_H
#define CONFIG_H

#define ICONS_WIDTH 32
#define ICONS_HEIGHT 32

#define BATTERY_ICONS 7
#define CIRCLE_OBJECTS 4
#define SIDE_OBJECTS 8
#define TOTAL_OBJECTS (CIRCLE_OBJECTS + SIDE_OBJECTS + 1) // 1 is the warning icon

int open_root(void);
void close_root(void);
void save_file(void);

int load_applications_path(void);
char *get_application_path(int);
int load_volume_change_step(void);
int get_volume_change_step(void);
int load_icons(void);
char *get_icon_path(int);
HICON get_icon(int);
HICON get_battery_icon(int);
int load_colours(void);
COLORREF get_colour(int);
int load_hook_info(void);
boolean get_hook_info(void);
int load_power_button_info(void);
boolean get_power_button_action(void);
boolean get_power_button_trigger(void);
void getAbsPath(char *, char *);

int loadAllFieldsConfiguration(void);

boolean update_applications_path(int, char *);
boolean update_icons_path(int, char *);
boolean update_colour(boolean, int, char *);
boolean update_general_options(int, boolean, boolean, boolean);

#endif