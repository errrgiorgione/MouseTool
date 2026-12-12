#define COBJMACROS
#include <initguid.h>
#include <shobjidl.h>
#include <stdio.h>
#include "../include/tools.h"

/**
 * @param destBuffer                The returned buffer with the picked path
 * @param destBufferSize            The size in bytes of destBuffer
 * @param filterIndex               Select what filter to apply to the IFileOpenDialog window specifying an index ranging from 0 to 1 (0 filters exe files, 1 filters ico files)
 */
void openFilePicker(char *destBuffer, int destBufferSize, int filterIndex)
{
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (FAILED(hr))
    {
        printf("CoInitializeEx for file picker failed\n");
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
                        printf("Conversion failed with error: %lu\n", GetLastError());
                    }
                }
                else
                    printf("failed 1\n");
                IShellItem_Release(pItem);
            }
            else
                printf("failed 2\n");
        }
        else
            printf("failed 3\n"); // most common cause is the user just aborted the operation
        IFileOpenDialog_Release(pFileOpen);
    }
    else
        printf("hr not initialized\n");

    CoUninitialize();
}

void openColorPicker(HWND owner, COLORREF *colour)
{
    static COLORREF custom[16]; /* the dialog's "custom colours" slots; must persist */

    CHOOSECOLORA cc = {0};
    cc.lStructSize = sizeof cc;
    cc.hwndOwner = owner;
    cc.lpCustColors = custom;
    cc.rgbResult = *colour; /* colour shown when it opens */
    cc.Flags = CC_RGBINIT | CC_FULLOPEN;

    if (!ChooseColorA(&cc))
        return; /* cancelled (or an error) */

    *colour = cc.rgbResult;
}