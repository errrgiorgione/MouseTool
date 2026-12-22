#include <stdio.h>
#include <windows.h>
#include "../../shared/include/config.h"
#include "../include/launcher.h"
#include "../include/volume.h"
#include "../../shared/include/logs.h"

static char logMessage[LEN_LOG_MESSAGES];

static void spawnChildProcess(char path[])
{
    const char warningMessage[] = "Failed to open the desidered application.";

    if (!(strcmp(path, "")))
    {
        snprintf(logMessage, LEN_LOG_MESSAGES, "%s", warningLogMessages[8]);
        writeLogToFile(logMessage);
        callWarningMessageBox(warningMessageBoxTitleTool, warningMessage);
        return;
    }

    SHELLEXECUTEINFOA sei = {0};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
    sei.lpVerb = "open";
    sei.lpFile = path;
    sei.nShow = SW_SHOWNORMAL;

    int value = ShellExecuteExA(&sei);
    if (!value)
    {
        snprintf(logMessage, LEN_LOG_MESSAGES, "%s %lu\n", warningLogMessages[9], GetLastError());
        writeLogToFile(logMessage);
        callWarningMessageBox(warningMessageBoxTitleTool, warningMessage);
    }
}

static int getPrivileges(void)
{
    HANDLE hToken;
    TOKEN_PRIVILEGES tp;
    LUID luid;

    int result_code = OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &hToken);
    if (!result_code)
    {
        snprintf(logMessage, LEN_LOG_MESSAGES, "%s %d. Checkpoint 0\n", warningLogMessages[10], GetLastError());
        writeLogToFile(logMessage);
        return 1;
    }

    result_code = LookupPrivilegeValue(NULL, SE_SHUTDOWN_NAME, &luid);
    if (!result_code)
    {
        snprintf(logMessage, LEN_LOG_MESSAGES, "%s %d. Checkpoint 1\n", warningLogMessages[10], GetLastError());
        writeLogToFile(logMessage);
        return 1;
    }

    tp.PrivilegeCount = 1;
    tp.Privileges[0].Luid = luid;
    tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;

    result_code = AdjustTokenPrivileges(hToken, FALSE, &tp, sizeof(TOKEN_PRIVILEGES), NULL, NULL);
    if (!result_code)
    {
        snprintf(logMessage, LEN_LOG_MESSAGES, "%s %d. Checkpoint 2\n", warningLogMessages[10], GetLastError());
        writeLogToFile(logMessage);
        return 1;
    }
    CloseHandle(hToken);

    return 0;
}

void callApplication(int index)
{
    char application_name[MAX_PATH]; // constant defined in config.h, used in config.c as well
    strcpy(application_name, get_application_path(index));

    spawnChildProcess(application_name);
}
void callEditor()
{
    char editor_name[] = "Editor.exe";
    char editor_path[MAX_PATH];
    getAbsPath(editor_name, editor_path);
    spawnChildProcess(editor_path);
}

void openKeyboard()
{
    char keyboard_path[] = "C:\\Windows\\System32\\osk.exe";

    spawnChildProcess(keyboard_path);
}

void changeMasterVolume(boolean increase)
{
    int n;
    int step = get_volume_change_step();

    VolumeStatus st;
    if (increase)
        st = volume_increase(step, &n);
    else
        st = volume_decrease(step, &n);

    if (st != VOLUME_OK)
        callWarningMessageBox(warningMessageBoxTitleTool, "Impossible to modify the device's volume.");
}

void toggleMasterVolume()
{
    bool b;
    VolumeStatus st = volume_toggle_mute(&b);

    if (st != VOLUME_OK)
        callWarningMessageBox(warningMessageBoxTitleTool, "Impossible to mute/unmute the device's volume.");
}

void powerButtonAction()
{
    int result_code = getPrivileges();
    if (result_code)
    {
        callWarningMessageBox(warningMessageBoxTitleTool, "Failed to shut down the device.");
        return;
    }
    if (get_power_button_action())
        ExitWindowsEx(EWX_POWEROFF, SHTDN_REASON_MAJOR_OTHER);
    else
        ExitWindowsEx(EWX_REBOOT, SHTDN_REASON_MAJOR_OTHER);
}