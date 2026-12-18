#ifndef WINDOW_H
#define WINDOW_H
#include <windows.h>

#define WM_APP_WHEEL_MOVE (WM_APP + 10)
#define WM_APP_WHEEL_RELEASED (WM_APP + 11)

void window_post(UINT, WPARAM, LPARAM);
int window_create(HINSTANCE);
void window_show();
void window_hide();

#endif