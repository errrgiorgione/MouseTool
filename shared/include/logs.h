#ifndef LOGS_H
#define LOGS_H

#define LEN_LOG_MESSAGES 128
#define NUM_ERROR_LOG_MESSAGES 4
#define NUM_WARNING_LOG_MESSAGES 16

static char warningMessageBoxTitleTool[] = "Mouse tool warning";
static char warningMessageBoxTitleEditor[] = "Editor warning";

static char errorLogMessages[NUM_ERROR_LOG_MESSAGES][LEN_LOG_MESSAGES] = {
    "[ERROR] Hook not installed\n",
    "[ERROR] Configuration file not found\n",
    "[ERROR] Configuration options corrupted\n",
    "[ERROR] Window failed to be created\n"};
static char warningLogMessages[NUM_WARNING_LOG_MESSAGES][LEN_LOG_MESSAGES] = {
    "[WARNING] Icon failed to load. ObjID:",
    "[WARNING] Hover background colour failed to load. ObjId:",
    "[WARNING] Hook customization setting failed to load\n",
    "[WARNING] Volume change value failed to load\n",
    "[WARNING] Power / Restart button setting failed to load\n",
    "[WARNING] App was not loaded. ObjID:",

    "[WARNING] File picker failure. Error:",
    "[WARNING] Colour picker failure. Error:",

    "[WARNING] Failed to open undefined appliction\n",
    "[WARNING] Failed to open defined application. Error code:",
    "[WARNING] Failed to get privileges. Error code:",

    "[WARNING] Failed to read volume level. Error:",
    "[WARNING] Failed to read mute state. Error:",
    "[WARNING] Failed to change volume. Error:",
    "[WARNING] Failed to change mute state. Error:",

    "[WARNING] Failed to retrieve battery's information. Error:"};

void isLogFileUsable(void);
void openLogsFile(void);
void writeLogToFile(char *);

void callErrorMessageBox(void);
void callWarningMessageBox(const char *, const char *);

void setWarningFlag(boolean);
boolean getWarningFlag(void);

#endif