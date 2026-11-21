#ifndef CONFIG_H
#define CONFIG_H

#define MAX_PATH_LEN 260
#define ICONS_WIDTH 32
#define ICONS_HEIGHT 32

int open_root(void);
void close_root(void);

int load_applications_path(void);
char *get_application_path(int);
int load_volume_change_step(void);
int get_volume_change_step(void);
int load_icons(void);
HICON get_icon(int);
int load_colours(void);
COLORREF get_colour(int);
int load_hook_info(void);
boolean get_hook_info(void);
void getAbsPath(char *, char *);

#endif