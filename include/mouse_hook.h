#ifndef MOUSE_HOOK_H
#define MOUSE_HOOK_H
#include <windows.h>

LRESULT CALLBACK mouseProc(int nCode, WPARAM wParam, LPARAM lParam);
void set_showing(boolean);

#endif