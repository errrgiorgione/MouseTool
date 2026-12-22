#define COBJMACROS
#include <initguid.h>
#include <shobjidl.h>
#include <stdio.h>
#include "../include/tools.h"
#include "../../shared/include/logs.h"

static char logMessage[LEN_LOG_MESSAGES] = {0};

/**
 * @param destBuffer                The returned buffer with the picked path
 * @param destBufferSize            The size in bytes of destBuffer
 * @param filterIndex               Select what filter to apply to the IFileOpenDialog window specifying an index ranging from 0 to 1 (0 filters exe files, 1 filters ico files)
 */
void openFilePicker(char *destBuffer, int destBufferSize, int filterIndex)
{
    char warningMessageText[] = "An error occurred in the file picker. You can still type the path manually.";

    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (FAILED(hr))
    {
        snprintf(logMessage, LEN_LOG_MESSAGES, "%s 0x%08lX. Checkpoint 0\n", warningLogMessages[6], (unsigned long)hr);
        writeLogToFile(logMessage);
        callWarningMessageBox(warningMessageBoxTitleEditor, warningMessageText);
        return;
    }

    IFileOpenDialog *pFileOpen = NULL;

    hr = CoCreateInstance(
        &CLSID_FileOpenDialog,
        NULL,
        CLSCTX_ALL,
        &IID_IFileOpenDialog,
        (void **)&pFileOpen);

    if (SUCCEEDED(hr))
    {
        COMDLG_FILTERSPEC fileTypes[] = {
            {L"Executable files", L"*.exe"},
            {L"Icon files", L"*.ico"}};
        IFileOpenDialog_SetFileTypes(pFileOpen, sizeof(fileTypes) / sizeof(fileTypes[0]), fileTypes);
        IFileOpenDialog_SetFileTypeIndex(pFileOpen, filterIndex + 1);

        hr = IFileOpenDialog_Show(pFileOpen, NULL);

        if (SUCCEEDED(hr))
        {
            IShellItem *pItem = NULL;
            hr = IFileOpenDialog_GetResult(pFileOpen, &pItem);

            if (SUCCEEDED(hr))
            {
                PWSTR pszFilePath = NULL;
                hr = IShellItem_GetDisplayName(pItem, SIGDN_FILESYSPATH, &pszFilePath);

                if (SUCCEEDED(hr))
                {
                    // PWSTR points to a UTF-16 encoded buffer, therefore we are its characters to UTF-8 and inserting them in the destBuffer, which is UTF-8 encoded
                    int bytesWritten = WideCharToMultiByte(
                        CP_UTF8,
                        0,
                        pszFilePath,
                        -1,
                        destBuffer,
                        (int)destBufferSize,
                        NULL,
                        NULL);

                    if (bytesWritten <= 0)
                    {
                        snprintf(logMessage, LEN_LOG_MESSAGES, "%s %lu. Checkpoint 1\n", warningLogMessages[6], GetLastError());
                        writeLogToFile(logMessage);
                        callWarningMessageBox(warningMessageBoxTitleEditor, warningMessageText);
                    }
                }
                else
                {
                    snprintf(logMessage, LEN_LOG_MESSAGES, "%s 0x%08lX. Checkpoint 2\n", warningLogMessages[6], (unsigned long)hr);
                    writeLogToFile(logMessage);
                    callWarningMessageBox(warningMessageBoxTitleEditor, warningMessageText);
                }
                IShellItem_Release(pItem);
            }
            else
            {
                snprintf(logMessage, LEN_LOG_MESSAGES, "%s 0x%08lX. Checkpoint 3\n", warningLogMessages[6], (unsigned long)hr);
                writeLogToFile(logMessage);
                callWarningMessageBox(warningMessageBoxTitleEditor, warningMessageText);
            }
        }
        else
        {
            // ignore the case where the user just abort the operation
            if (hr != HRESULT_FROM_WIN32(ERROR_CANCELLED))
            {
                snprintf(logMessage, LEN_LOG_MESSAGES, "%s 0x%08lX. Checkpoint 4\n", warningLogMessages[6], (unsigned long)hr);
                writeLogToFile(logMessage);
                callWarningMessageBox(warningMessageBoxTitleEditor, warningMessageText);
            }
        }

        IFileOpenDialog_Release(pFileOpen);
    }
    else
    {
        snprintf(logMessage, LEN_LOG_MESSAGES, "%s 0x%08lX. Checkpoint 5\n", warningLogMessages[6], (unsigned long)hr);
        writeLogToFile(logMessage);
        callWarningMessageBox(warningMessageBoxTitleEditor, warningMessageText);
    }

    CoUninitialize();
}

void openColorPicker(HWND owner, COLORREF *colour)
{
    char warningMessageText[] = "An error occurred in the colour picker. You can still type the colour with the following format: RGB(RRR, GGG, BBB).";

    static COLORREF custom[16]; // the dialog's "custom colours" slots
    CHOOSECOLORA cc = {0};
    cc.lStructSize = sizeof(cc);
    cc.hwndOwner = owner;
    cc.lpCustColors = custom;
    cc.rgbResult = *colour; // colour shown when it opens
    cc.Flags = CC_RGBINIT | CC_FULLOPEN;

    if (!ChooseColorA(&cc))
    {
        DWORD error = CommDlgExtendedError();

        // if error == 0 the user aborted the operation
        if (error)
        {
            snprintf(logMessage, LEN_LOG_MESSAGES, "%s %lu\n", warningLogMessages[7], error);
            writeLogToFile(logMessage);
            callWarningMessageBox(warningMessageBoxTitleEditor, warningMessageText);
        }
        return;
    }

    *colour = cc.rgbResult;
}