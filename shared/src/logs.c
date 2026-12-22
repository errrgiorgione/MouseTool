#include <stdio.h>
#include <windows.h>
#include "../../shared/include/config.h"

/* RETURN CODES TABLE ACROSS THE ENTIRE TOOL

FROM 1 TO 10 THEY ARE ERROR CODES
0 = no error
1 = error related to hook
2 = the JSON configuration file was not found
3 = the JSON configuration was found but its objects / key-value elements are not readable. File presumed corrupted, tool can't work without missing data
4 = error related to the creation of the window

FROM 11 TO 20 THEY ARE WARNINGS
11 = an icon was failed to be loaded or extracted. To be intended as ERROR CODE 3 but the code can still run even though with missing icons
12 = same as WARNING CODE 11 but applied to a color background
13 = same as WARNING CODE 11 but applied to the hook customization setting
14 = same as WARNING CODE 11 but applied to change volume step
15 = same as WARNING CODE 11 but applied to applications that are supposed to run after W_LBUTTONDOWN
16 = same as WARNING CODE 11 but applied to the power / restart button's action
*/

#define LOG_FILE_PATH "data\\logs.txt"

static char log_file[MAX_PATH] = {0};
static FILE *fptr;
static boolean loggingDisabled = FALSE;
static boolean hasWarningOccurred = FALSE;

void isLogFileUsable()
{
    getAbsPath(LOG_FILE_PATH, log_file);

    FILE *f = fopen(log_file, "a");
    if (f)
        fclose(f);
    else
    {
        loggingDisabled = TRUE;
        OutputDebugStringA("Mouse tool: log file unusable, logging disabled\n");
    }
}
void openLogsFile()
{
    fptr = fopen(log_file, "a");
}
void writeLogToFile(char *text)
{
    if (loggingDisabled)
        return;
    if (!fptr)
        OutputDebugStringA("Logs file should be available but it's not found\n");
    fprintf(fptr, text);
    fflush(fptr);
}

void callErrorMessageBox()
{
    MessageBox(NULL, "An error didn't allow the correct execution of the Mouse tool.", "Mouse tool error", MB_OK | MB_ICONERROR);
}
void callWarningMessageBox(const char *title, const char *message)
{
    MessageBox(NULL, message, title, MB_OK | MB_ICONEXCLAMATION);
}

void setWarningFlag(boolean value)
{
    hasWarningOccurred = value;
}
boolean getWarningFlag()
{
    return hasWarningOccurred;
}