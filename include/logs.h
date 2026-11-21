#ifndef LOGS_H
#define LOGS_H

#define LEN_LOG_MESSAGES 64
#define NUM_ERROR_LOG_MESSAGES 4
#define NUM_WARNING_LOG_MESSAGES 5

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
    "[WARNING] App was not loaded. ObjID:"};

void isLogFileUsable(void);
void openLogsFile(void);
void closeLogsFile(void);
void writeLogToFile(char *);

void callErrorMessageBox(void);
void callWarningMessageBox(const char *);

void setWarningFlag(boolean);
boolean getWarningFlag(void);

#endif