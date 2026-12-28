#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commctrl.h>
#include <locale.h>

#pragma comment(lib, "comctl32.lib")

#define MAX_PATH_LEN 1024
#define MAX_FILE_COUNT 10000
#define MAX_STRING_LEN 256

int DetectTextEncoding(const char* path);

char* UTF8ToGBK(const char* utf8Str) {
    int len = MultiByteToWideChar(CP_UTF8, 0, utf8Str, -1, NULL, 0);
    if (len <= 0) return NULL;
    
    wchar_t* wstr = (wchar_t*)malloc(len * sizeof(wchar_t));
    if (!wstr) return NULL;
    
    MultiByteToWideChar(CP_UTF8, 0, utf8Str, -1, wstr, len);
    
    len = WideCharToMultiByte(CP_ACP, 0, wstr, -1, NULL, 0, NULL, NULL);
    if (len <= 0) {
        free(wstr);
        return NULL;
    }
    
    char* gbkStr = (char*)malloc(len);
    if (!gbkStr) {
        free(wstr);
        return NULL;
    }
    
    WideCharToMultiByte(CP_ACP, 0, wstr, -1, gbkStr, len, NULL, NULL);
    free(wstr);
    
    return gbkStr;
}

char* UTF16ToGBK(const unsigned char* utf16Data, int bomType) {
    int byteOrder = 0;
    if (bomType == 2) byteOrder = 0;
    else if (bomType == 3) byteOrder = 1;
    else return NULL;

    const unsigned char* p = utf16Data;
    int wstrCap = 4096;
    int wstrLen = 0;
    wchar_t* wstr = (wchar_t*)malloc(wstrCap * sizeof(wchar_t));
    if (!wstr) return NULL;

    while (1) {
        unsigned short unit;
        if (byteOrder == 0) {
            unit = p[0] | (p[1] << 8);
        } else {
            unit = (p[0] << 8) | p[1];
        }
        if (unit == 0) break;
        if (wstrLen >= wstrCap - 1) {
            wstrCap += 4096;
            wstr = (wchar_t*)realloc(wstr, wstrCap * sizeof(wchar_t));
        }
        wstr[wstrLen++] = (wchar_t)unit;
        p += 2;
    }
    wstr[wstrLen] = L'\0';

    int len = WideCharToMultiByte(CP_ACP, 0, wstr, -1, NULL, 0, NULL, NULL);
    if (len <= 0) {
        free(wstr);
        return NULL;
    }
    char* gbkStr = (char*)malloc(len);
    if (!gbkStr) {
        free(wstr);
        return NULL;
    }
    WideCharToMultiByte(CP_ACP, 0, wstr, -1, gbkStr, len, NULL, NULL);
    free(wstr);
    return gbkStr;
}

int IsUTF8File(const char* path) {
    return DetectTextEncoding(path) == 1;
}

int DetectTextEncoding(const char* path) {
    FILE* fp = fopen(path, "rb");
    if (!fp) return 0;

    unsigned char bom[3];
    size_t readBytes = fread(bom, 1, 3, fp);
    fclose(fp);

    if (readBytes >= 3 && bom[0] == 0xEF && bom[1] == 0xBB && bom[2] == 0xBF) {
        return 1;
    }

    fp = fopen(path, "rb");
    if (!fp) return 0;
    unsigned char buffer[2];
    readBytes = fread(buffer, 1, 2, fp);
    fclose(fp);
    if (readBytes >= 2 && buffer[0] == 0xFF && buffer[1] == 0xFE) {
        return 2;
    }
    if (readBytes >= 2 && buffer[0] == 0xFE && buffer[1] == 0xFF) {
        return 3;
    }

    fp = fopen(path, "rb");
    if (!fp) return 0;

    unsigned char data[4096];
    size_t bytesRead = fread(data, 1, sizeof(data), fp);
    fclose(fp);

    int utf8Count = 0;
    int invalidCount = 0;

    for (size_t i = 0; i < bytesRead; i++) {
        unsigned char c = data[i];

        if ((c & 0x80) == 0) continue;

        int count = 0;
        if ((c & 0xE0) == 0xC0) count = 1;
        else if ((c & 0xF0) == 0xE0) count = 2;
        else if ((c & 0xF8) == 0xF0) count = 3;
        else {
            invalidCount++;
            continue;
        }

        if (i + count > bytesRead) {
            invalidCount++;
            continue;
        }

        int valid = 1;
        for (int j = 1; j <= count; j++) {
            if ((data[i + j] & 0xC0) != 0x80) {
                valid = 0;
                break;
            }
        }

        if (valid) {
            utf8Count++;
            i += count;
        } else {
            invalidCount++;
        }
    }

    return (utf8Count > 0 && invalidCount < utf8Count / 10) ? 1 : 0;
}

typedef struct {
    HWND hListBox;
    HWND hProgressBar;
    HWND hProgressText;
    HWND hStatusText;
    HWND hBtnExecute;
    HWND hBtnPause;
    HWND hBtnStop;
    HWND hBtnSource;
    HWND hBtnTarget;
    HWND hBtnList;
    HWND hChkListEnabled;
    HWND hRadioCopy;
    HWND hRadioMove;
    HWND hTxtSource;
    HWND hTxtTarget;
    HWND hTxtList;
    HWND hLblListInfo;
    HWND hChkIncludeSubfolders;
} CONTROLS;

typedef struct {
    HWND hListBox;
    HWND hProgressBar;
    HWND hProgressText;
    HWND hStatusText;
    HWND hBtnImport;
    HWND hBtnTarget;
    HWND hBtnStart;
    HWND hBtnPause;
    HWND hBtnStop;
    HWND hTxtTarget;
    HWND hLblFileCount;
    HWND hLblSelectFile;
    HWND hTabControl;
    HWND hRadioCopyTab2;
    HWND hRadioMoveTab2;
} CONTROLS_TAB2;

typedef struct {
    char sourcePath[MAX_PATH_LEN];
    char targetPath[MAX_PATH_LEN];
    char listPath[MAX_PATH_LEN];
    char fileNames[MAX_FILE_COUNT][MAX_PATH_LEN];
    int fileCount;
    int listEnabled;
    int mode;
    int includeSubfolders;
} APP_DATA;

APP_DATA g_appData;
CONTROLS g_controls;
CONTROLS_TAB2 g_controlsTab2;
HANDLE g_hThread;
HANDLE g_hThreadTab2;
volatile int g_bCancel;
volatile int g_bPaused;
volatile int g_bPausedTab2;
volatile int g_bCancelTab2;
char g_importedFiles[MAX_FILE_COUNT][MAX_PATH_LEN];
int g_importedCount = 0;

wchar_t g_wszSourceFolder[MAX_STRING_LEN] = L"\u6e90\u6587\u4ef6\u5939";
wchar_t g_wszTargetFolder[MAX_STRING_LEN] = L"\u76ee\u6807\u6587\u4ef6\u5939";
wchar_t g_wszFileList[MAX_STRING_LEN] = L"\u6587\u4ef6\u5217\u8868";
wchar_t g_wszBrowse[MAX_STRING_LEN] = L"\u6d4f\u89c8";
wchar_t g_wszImport[MAX_STRING_LEN] = L"\u5bfc\u5165";
wchar_t g_wszEnableFilter[MAX_STRING_LEN] = L"\u542f\u7528\u7b5b\u9009\uff08\u652f\u6301\u901a\u914d\u7b26\uff09";
wchar_t g_wszMode[MAX_STRING_LEN] = L"\u6a21\u5f0f";
wchar_t g_wszCopy[MAX_STRING_LEN] = L"\u590d\u5236";
wchar_t g_wszMove[MAX_STRING_LEN] = L"\u79fb\u52a8";
wchar_t g_wszExecute[MAX_STRING_LEN] = L"\u5f00\u59cb\u6267\u884c";
wchar_t g_wszPause[MAX_STRING_LEN] = L"\u6682\u505c";
wchar_t g_wszResume[MAX_STRING_LEN] = L"\u7ee7\u7eed";
wchar_t g_wszStop[MAX_STRING_LEN] = L"\u505c\u6b62";
wchar_t g_wszReady[MAX_STRING_LEN] = L"\u5c31\u7eea";
wchar_t g_wszLog[MAX_STRING_LEN] = L"\u65e5\u5fd7";
wchar_t g_wszTab1[MAX_STRING_LEN] = L"\u6587\u4ef6\u5939\u590d\u5236";
wchar_t g_wszTab2[MAX_STRING_LEN] = L"\u6587\u4ef6\u5217\u8868\u590d\u5236/\u79fb\u52a8";
wchar_t g_wszSelectFileList[MAX_STRING_LEN] = L"\u9009\u62e9\u6587\u4ef6\u5217\u8868";
wchar_t g_wszStart[MAX_STRING_LEN] = L"\u5f00\u59cb";
wchar_t g_wszFileCount[MAX_STRING_LEN] = L"\u6587\u4ef6\u6570: 0";
wchar_t g_wszIncludeSubfolders[MAX_STRING_LEN] = L"\u5305\u542b\u5b50\u6587\u4ef6\u5939";

char g_szSourceFolder[MAX_STRING_LEN];
char g_szTargetFolder[MAX_STRING_LEN];
char g_szFileList[MAX_STRING_LEN];
char g_szBrowse[MAX_STRING_LEN];
char g_szImport[MAX_STRING_LEN];
char g_szEnableFilter[MAX_STRING_LEN];
char g_szMode[MAX_STRING_LEN];
char g_szCopy[MAX_STRING_LEN];
char g_szMove[MAX_STRING_LEN];
char g_szExecute[MAX_STRING_LEN];
char g_szPause[MAX_STRING_LEN];
char g_szResume[MAX_STRING_LEN];
char g_szStop[MAX_STRING_LEN];
char g_szReady[MAX_STRING_LEN];
char g_szLog[MAX_STRING_LEN];
char g_szTab1[MAX_STRING_LEN];
char g_szTab2[MAX_STRING_LEN];
char g_szSelectFileList[MAX_STRING_LEN];
char g_szStart[MAX_STRING_LEN];
char g_szFileCount[MAX_STRING_LEN];
char g_szIncludeSubfolders[MAX_STRING_LEN];

void InitStrings() {
    WideCharToMultiByte(CP_ACP, 0, g_wszSourceFolder, -1, g_szSourceFolder, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszTargetFolder, -1, g_szTargetFolder, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszFileList, -1, g_szFileList, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszBrowse, -1, g_szBrowse, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszImport, -1, g_szImport, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszEnableFilter, -1, g_szEnableFilter, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszMode, -1, g_szMode, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_szCopy, -1, g_szCopy, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszMove, -1, g_szMove, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszExecute, -1, g_szExecute, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszPause, -1, g_szPause, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszResume, -1, g_szResume, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszStop, -1, g_szStop, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszReady, -1, g_szReady, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszLog, -1, g_szLog, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszTab1, -1, g_szTab1, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszTab2, -1, g_szTab2, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszSelectFileList, -1, g_szSelectFileList, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszStart, -1, g_szStart, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszFileCount, -1, g_szFileCount, MAX_STRING_LEN, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, g_wszIncludeSubfolders, -1, g_szIncludeSubfolders, MAX_STRING_LEN, NULL, NULL);
    strcpy(g_szCopy, "\u590d\u5236");
}

void AddLog(HWND hWnd, const char* message) {
    char timestamp[32];
    SYSTEMTIME st;
    GetLocalTime(&st);
    sprintf(timestamp, "[%02d:%02d:%02d] ", st.wHour, st.wMinute, st.wSecond);

    char fullMsg[MAX_PATH_LEN + 64];
    strcpy(fullMsg, timestamp);
    strcat(fullMsg, message);

    int index = SendMessage(g_controls.hListBox, LB_ADDSTRING, 0, (LPARAM)fullMsg);
    SendMessage(g_controls.hListBox, LB_SETTOPINDEX, index, 0);
}

void AddLogTab2(HWND hWnd, const char* message) {
    char timestamp[32];
    SYSTEMTIME st;
    GetLocalTime(&st);
    sprintf(timestamp, "[%02d:%02d:%02d] ", st.wHour, st.wMinute, st.wSecond);

    char fullMsg[MAX_PATH_LEN + 64];
    strcpy(fullMsg, timestamp);
    strcat(fullMsg, message);

    int index = SendMessage(g_controlsTab2.hListBox, LB_ADDSTRING, 0, (LPARAM)fullMsg);
    SendMessage(g_controlsTab2.hListBox, LB_SETTOPINDEX, index, 0);
}

void SetProgress(HWND hWnd, int percent) {
    SendMessage(g_controls.hProgressBar, PBM_SETPOS, percent, 0);

    char text[64];
    sprintf(text, "\u8fdb\u5ea6: %d%%", percent);
    SetWindowTextA(g_controls.hProgressText, text);
}

void SetProgressTab2(HWND hWnd, int percent) {
    SendMessage(g_controlsTab2.hProgressBar, PBM_SETPOS, percent, 0);

    char text[64];
    sprintf(text, "\u8fdb\u5ea6: %d%%", percent);
    SetWindowTextA(g_controlsTab2.hProgressText, text);
}

void EnableControls(HWND hWnd, BOOL enable) {
    EnableWindow(g_controls.hBtnSource, enable);
    EnableWindow(g_controls.hBtnTarget, enable);
    EnableWindow(g_controls.hBtnList, enable);
    EnableWindow(g_controls.hChkListEnabled, enable);
    EnableWindow(g_controls.hRadioCopy, enable);
    EnableWindow(g_controls.hRadioMove, enable);
    EnableWindow(g_controls.hBtnExecute, enable);
    EnableWindow(g_controls.hBtnPause, !enable);
    EnableWindow(g_controls.hBtnStop, !enable);
}

void EnableControlsTab2(HWND hWnd, BOOL enable) {
    EnableWindow(g_controlsTab2.hBtnImport, enable);
    EnableWindow(g_controlsTab2.hBtnTarget, enable);
    EnableWindow(g_controlsTab2.hBtnStart, enable);
    EnableWindow(g_controlsTab2.hBtnPause, !enable);
    EnableWindow(g_controlsTab2.hBtnStop, !enable);
}

void BrowseFolder(HWND hWnd, char* path, int isSource) {
    IFileDialog* pfd = NULL;
    HRESULT hr = CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, &IID_IFileDialog, (void**)&pfd);

    if (SUCCEEDED(hr)) {
        DWORD dwOptions;
        pfd->lpVtbl->GetOptions(pfd, &dwOptions);
        pfd->lpVtbl->SetOptions(pfd, dwOptions | FOS_PICKFOLDERS);

        wchar_t* titleW = isSource ? L"\u9009\u62e9\u6e90\u6587\u4ef6\u5939" : L"\u9009\u62e9\u76ee\u6807\u6587\u4ef6\u5939";
        pfd->lpVtbl->SetTitle(pfd, titleW);

        hr = pfd->lpVtbl->Show(pfd, hWnd);
        if (SUCCEEDED(hr)) {
            IShellItem* psi = NULL;
            hr = pfd->lpVtbl->GetResult(pfd, &psi);
            if (SUCCEEDED(hr)) {
                PWSTR pszPath = NULL;
                hr = psi->lpVtbl->GetDisplayName(psi, SIGDN_FILESYSPATH, &pszPath);
                if (SUCCEEDED(hr) && pszPath) {
                    WideCharToMultiByte(CP_ACP, 0, pszPath, -1, path, MAX_PATH_LEN, NULL, NULL);
                    CoTaskMemFree(pszPath);

                    if (isSource) {
                        SetWindowTextA(g_controls.hTxtSource, path);
                    } else {
                        SetWindowTextA(g_controls.hTxtTarget, path);
                    }

                    char msg[MAX_PATH_LEN + 32];
                    sprintf(msg, isSource ? "\u5df2\u9009\u62e9\u6e90\u6587\u4ef6\u5939: %s" : "\u5df2\u9009\u62e9\u76ee\u6807\u6587\u4ef6\u5939: %s", path);
                    AddLog(hWnd, msg);
                }
                psi->lpVtbl->Release(psi);
            }
        }
        pfd->lpVtbl->Release(pfd);
    }
}

void BrowseFolderTab2(HWND hWnd) {
    IFileDialog* pfd = NULL;
    HRESULT hr = CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, &IID_IFileDialog, (void**)&pfd);

    if (SUCCEEDED(hr)) {
        DWORD dwOptions;
        pfd->lpVtbl->GetOptions(pfd, &dwOptions);
        pfd->lpVtbl->SetOptions(pfd, dwOptions | FOS_PICKFOLDERS);

        pfd->lpVtbl->SetTitle(pfd, L"\u9009\u62e9\u76ee\u6807\u6587\u4ef6\u5939");

        hr = pfd->lpVtbl->Show(pfd, hWnd);
        if (SUCCEEDED(hr)) {
            IShellItem* psi = NULL;
            hr = pfd->lpVtbl->GetResult(pfd, &psi);
            if (SUCCEEDED(hr)) {
                PWSTR pszPath = NULL;
                hr = psi->lpVtbl->GetDisplayName(psi, SIGDN_FILESYSPATH, &pszPath);
                if (SUCCEEDED(hr) && pszPath) {
                    char path[MAX_PATH_LEN];
                    WideCharToMultiByte(CP_ACP, 0, pszPath, -1, path, MAX_PATH_LEN, NULL, NULL);
                    CoTaskMemFree(pszPath);

                    SetWindowTextA(g_controlsTab2.hTxtTarget, path);

                    char msg[MAX_PATH_LEN + 32];
                    sprintf(msg, "\u5df2\u9009\u62e9\u76ee\u6807\u6587\u4ef6\u5939: %s", path);
                    AddLogTab2(hWnd, msg);
                }
                psi->lpVtbl->Release(psi);
            }
        }
        pfd->lpVtbl->Release(pfd);
    }
}

void BrowseFileList(HWND hWnd) {
    OPENFILENAMEA ofn;
    char path[MAX_PATH_LEN] = {0};

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hWnd;
    ofn.lpstrFilter = "\u6587\u672c\u6587\u4ef6(*.txt)\0*.txt\0\u6240\u6709\u6587\u4ef6(*.*)\0*.*\0\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH_LEN;
    ofn.lpstrTitle = "\u5bfc\u5165\u6587\u4ef6\u5217\u8868";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;

    if (GetOpenFileNameA(&ofn)) {
        strcpy(g_appData.listPath, path);

        int encoding = DetectTextEncoding(path);

        if (encoding == 2 || encoding == 3) {
            FILE* fp = fopen(path, "rb");
            if (!fp) {
                MessageBoxA(hWnd, "\u65e0\u6cd5\u8bfb\u53d6\u6587\u4ef6", "\u9519\u8bef", MB_ICONERROR);
                return;
            }
            fseek(fp, 0, SEEK_END);
            long fileSize = ftell(fp);
            fseek(fp, 0, SEEK_SET);
            unsigned char* rawData = (unsigned char*)malloc(fileSize + 2);
            if (!rawData) {
                fclose(fp);
                MessageBoxA(hWnd, "\u5185\u5b58\u4e0d\u8db3", "\u9519\u8bef", MB_ICONERROR);
                return;
            }
            fread(rawData, 1, fileSize, fp);
            fclose(fp);
            rawData[fileSize] = 0;
            rawData[fileSize + 1] = 0;

            char* gbkContent = UTF16ToGBK(rawData, encoding);
            free(rawData);
            if (!gbkContent) {
                MessageBoxA(hWnd, "\u7f16\u7801\u8f6c\u6362\u5931\u8d25", "\u9519\u8bef", MB_ICONERROR);
                return;
            }

            g_appData.fileCount = 0;
            g_importedCount = 0;
            char* p = gbkContent;
            char line[MAX_PATH_LEN];
            int linePos = 0;
            while (*p && g_appData.fileCount < MAX_FILE_COUNT) {
                if (*p == '\r' || *p == '\n') {
                    line[linePos] = '\0';
                    if (linePos > 0) {
                        strcpy(g_appData.fileNames[g_appData.fileCount], line);
                        strcpy(g_importedFiles[g_importedCount], line);
                        g_importedCount++;
                        g_appData.fileCount++;
                    }
                    linePos = 0;
                    if (*p == '\r' && *(p + 1) == '\n') p++;
                } else {
                    if (linePos < MAX_PATH_LEN - 1) {
                        line[linePos++] = *p;
                    }
                }
                p++;
            }
            if (linePos > 0 && g_appData.fileCount < MAX_FILE_COUNT) {
                line[linePos] = '\0';
                strcpy(g_appData.fileNames[g_appData.fileCount], line);
                strcpy(g_importedFiles[g_importedCount], line);
                g_importedCount++;
                g_appData.fileCount++;
            }
            free(gbkContent);

            char info[128];
            sprintf(info, "\u5df2\u52a0\u8f7d %d \u4e2a\u6587\u4ef6\u540d", g_appData.fileCount);
            SetWindowTextA(g_controls.hLblListInfo, info);

            sprintf(g_szFileCount, "\u6587\u4ef6\u6570: %d", g_importedCount);
            SetWindowTextA(g_controlsTab2.hLblFileCount, g_szFileCount);

            char msg[MAX_PATH_LEN + 64];
            sprintf(msg, "\u5df2\u5bfc\u5165\u6587\u4ef6\u5217\u8868(UTF-16): %s (%d \u4e2a\u6587\u4ef6)", path, g_appData.fileCount);
            AddLog(hWnd, msg);
            AddLogTab2(hWnd, msg);
        } else {
            FILE* fp = fopen(path, "r");
            if (fp) {
                char line[MAX_PATH_LEN];
                g_appData.fileCount = 0;
                g_importedCount = 0;
                while (fgets(line, MAX_PATH_LEN, fp) && g_appData.fileCount < MAX_FILE_COUNT) {
                    line[strcspn(line, "\r\n")] = 0;
                    if (strlen(line) > 0) {
                        if (encoding == 1) {
                            char* gbkLine = UTF8ToGBK(line);
                            if (gbkLine) {
                                strcpy(g_appData.fileNames[g_appData.fileCount], gbkLine);
                                strcpy(g_importedFiles[g_importedCount], gbkLine);
                                g_importedCount++;
                                free(gbkLine);
                            } else {
                                strcpy(g_appData.fileNames[g_appData.fileCount], line);
                                strcpy(g_importedFiles[g_importedCount], line);
                                g_importedCount++;
                            }
                        } else {
                            strcpy(g_appData.fileNames[g_appData.fileCount], line);
                            strcpy(g_importedFiles[g_importedCount], line);
                            g_importedCount++;
                        }
                        g_appData.fileCount++;
                    }
                }
                fclose(fp);

                char info[128];
                sprintf(info, "\u5df2\u52a0\u8f7d %d \u4e2a\u6587\u4ef6\u540d", g_appData.fileCount);
                SetWindowTextA(g_controls.hLblListInfo, info);

                sprintf(g_szFileCount, "\u6587\u4ef6\u6570: %d", g_importedCount);
                SetWindowTextA(g_controlsTab2.hLblFileCount, g_szFileCount);

                char msg[MAX_PATH_LEN + 64];
                sprintf(msg, "\u5df2\u5bfc\u5165\u6587\u4ef6\u5217\u8868: %s (%d \u4e2a\u6587\u4ef6)", path, g_appData.fileCount);
                AddLog(hWnd, msg);
                AddLogTab2(hWnd, msg);
            } else {
                MessageBoxA(hWnd, "\u65e0\u6cd5\u8bfb\u53d6\u6587\u4ef6", "\u9519\u8bef", MB_ICONERROR);
            }
        }
    }
}

int MatchFileName(const char* fileName) {
    if (!g_appData.listEnabled || g_appData.fileCount == 0) {
        return 1;
    }

    for (int i = 0; i < g_appData.fileCount; i++) {
        if (PathMatchSpecA(fileName, g_appData.fileNames[i])) {
            return 1;
        }
    }
    return 0;
}

void ParseFilterPatterns(HWND hWnd) {
    char text[4096];
    GetWindowTextA(g_controls.hTxtList, text, sizeof(text));

    if (strlen(text) == 0) {
        return;
    }

    g_appData.fileCount = 0;
    char* line = strtok(text, "\r\n");
    while (line != NULL && g_appData.fileCount < MAX_FILE_COUNT) {
        while (*line == ' ' || *line == '\t') line++;
        char* end = line + strlen(line) - 1;
        while (end > line && (*end == ' ' || *end == '\t')) *end-- = 0;
        if (strlen(line) > 0) {
            strcpy(g_appData.fileNames[g_appData.fileCount], line);
            g_appData.fileCount++;
        }
        line = strtok(NULL, "\r\n");
    }

    if (g_appData.fileCount > 0) {
        char info[128];
        sprintf(info, "\u5df2\u52a0\u8f7d %d \u4e2a\u6a21\u5f0f", g_appData.fileCount);
        SetWindowTextA(g_controls.hLblListInfo, info);
    }
}

void GetUniqueFileName(char* dest, const char* targetDir, const char* fileName) {
    char baseName[MAX_PATH_LEN];
    char ext[MAX_PATH_LEN];
    char* dot = strrchr(fileName, '.');
    
    if (dot != NULL && dot != fileName) {
        strncpy(baseName, fileName, dot - fileName);
        baseName[dot - fileName] = '\0';
        strcpy(ext, dot);
    } else {
        strcpy(baseName, fileName);
        ext[0] = '\0';
    }
    
    sprintf(dest, "%s\\%s", targetDir, fileName);
    
    if (GetFileAttributesA(dest) == INVALID_FILE_ATTRIBUTES) {
        return;
    }
    
    for (int i = 1; i < 10000; i++) {
        sprintf(dest, "%s\\%s_%d%s", targetDir, baseName, i, ext);
        if (GetFileAttributesA(dest) == INVALID_FILE_ATTRIBUTES) {
            return;
        }
    }
    
    sprintf(dest, "%s\\%s_9999%s", targetDir, baseName, ext);
}

void CollectFilesRecursive(const char* dirPath, char*** fileList, int* total, int* capacity, int includeSubfolders) {
    WIN32_FIND_DATAA findData;
    char searchPath[MAX_PATH_LEN];
    sprintf(searchPath, "%s\\*", dirPath);
    
    HANDLE hFind = FindFirstFileA(searchPath, &findData);
    if (hFind == INVALID_HANDLE_VALUE) return;
    
    do {
        if (strcmp(findData.cFileName, ".") == 0 || strcmp(findData.cFileName, "..") == 0) continue;
        
        if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (includeSubfolders) {
                char subDir[MAX_PATH_LEN];
                sprintf(subDir, "%s\\%s", dirPath, findData.cFileName);
                CollectFilesRecursive(subDir, fileList, total, capacity, includeSubfolders);
            }
        } else {
            if (*total >= *capacity) {
                *capacity += 1000;
                *fileList = realloc(*fileList, sizeof(char*) * (*capacity));
            }
            char fullPath[MAX_PATH_LEN];
            sprintf(fullPath, "%s\\%s", dirPath, findData.cFileName);
            (*fileList)[*total] = malloc(MAX_PATH_LEN);
            strcpy((*fileList)[*total], fullPath);
            (*total)++;
        }
    } while (FindNextFileA(hFind, &findData));
    
    FindClose(hFind);
}

DWORD WINAPI ThreadFunc(LPVOID lpParam) {
    HWND hWnd = (HWND)lpParam;

    char sourcePath[MAX_PATH_LEN];
    char targetPath[MAX_PATH_LEN];
    GetWindowTextA(g_controls.hTxtSource, sourcePath, MAX_PATH_LEN);
    GetWindowTextA(g_controls.hTxtTarget, targetPath, MAX_PATH_LEN);

    if (strlen(sourcePath) == 0) {
        MessageBoxA(hWnd, "\u8bf7\u9009\u62e9\u6e90\u6587\u4ef6\u5939", "\u63d0\u793a", MB_ICONWARNING);
        EnableControls(hWnd, TRUE);
        return 0;
    }

    if (strlen(targetPath) == 0) {
        MessageBoxA(hWnd, "\u8bf7\u9009\u62e9\u76ee\u6807\u6587\u4ef6\u5939", "\u63d0\u793a", MB_ICONWARNING);
        EnableControls(hWnd, TRUE);
        return 0;
    }

    if (g_appData.listEnabled && g_appData.fileCount == 0) {
        MessageBoxA(hWnd, "\u8bf7\u5148\u5bfc\u5165\u6587\u4ef6\u5217\u8868", "\u63d0\u793a", MB_ICONWARNING);
        EnableControls(hWnd, TRUE);
        return 0;
    }

    if (!CreateDirectoryA(targetPath, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) {
        MessageBoxA(hWnd, "\u65e0\u6cd5\u521b\u5efa\u76ee\u6807\u6587\u4ef6\u5939", "\u9519\u8bef", MB_ICONERROR);
        EnableControls(hWnd, TRUE);
        return 0;
    }

    WIN32_FIND_DATAA findData;
    char searchPath[MAX_PATH_LEN];
    sprintf(searchPath, "%s\\*", sourcePath);

    HANDLE hFind = FindFirstFileA(searchPath, &findData);
    if (hFind == INVALID_HANDLE_VALUE) {
        MessageBoxA(hWnd, "\u65e0\u6cd5\u8bfb\u53d6\u6e90\u6587\u4ef6\u5939", "\u9519\u8bef", MB_ICONERROR);
        EnableControls(hWnd, TRUE);
        return 0;
    }

    int total = 0;
    int capacity = MAX_FILE_COUNT;
    int success = 0;
    int fail = 0;
    int skipped = 0;

    char** fileList = malloc(sizeof(char*) * capacity);
    for (int i = 0; i < capacity; i++) {
        fileList[i] = malloc(MAX_PATH_LEN);
    }

    CollectFilesRecursive(sourcePath, &fileList, &total, &capacity, g_appData.includeSubfolders);
    
    for (int i = 0; i < total; i++) {
        char fullPath[MAX_PATH_LEN];
        strcpy(fullPath, fileList[i]);
        
        char relPath[MAX_PATH_LEN];
        strcpy(relPath, fullPath + strlen(sourcePath) + 1);
        
        char fileName[MAX_PATH_LEN];
        char* lastBackslash = strrchr(relPath, '\\');
        if (lastBackslash) {
            strcpy(fileName, lastBackslash + 1);
        } else {
            strcpy(fileName, relPath);
        }
        
        if (!MatchFileName(fileName)) {
            skipped++;
        }
    }
    
    if (g_appData.listEnabled && skipped > 0) {
        char msg[128];
        sprintf(msg, "\u6587\u4ef6\u5217\u8868\u7b5b\u9009\u5c06\u8df3\u8fc7 %d \u4e2a\u6587\u4ef6", skipped);
        AddLog(hWnd, msg);
    }

    char startMsg[128];
    sprintf(startMsg, "\u5171\u627e\u5230 %d \u4e2a\u6587\u4ef6", total);
    if (g_appData.includeSubfolders) {
        AddLog(hWnd, "\u5df2\u542f\u7528\u5305\u542b\u5b50\u6587\u4ef6\u5939");
    }
    AddLog(hWnd, startMsg);

    for (int i = 0; i < total; i++) {
        if (g_bCancel) {
            AddLog(hWnd, "\u64cd\u4f5c\u5df2\u53d0\u6d88");
            break;
        }

        while (g_bPaused && !g_bCancel) {
            Sleep(100);
        }

        if (g_bCancel) {
            AddLog(hWnd, "\u64cd\u4f5c\u5df2\u53d6\u6d88");
            break;
        }

        char fullPath[MAX_PATH_LEN];
        strcpy(fullPath, fileList[i]);
        
        char relPath[MAX_PATH_LEN];
        strcpy(relPath, fullPath + strlen(sourcePath) + 1);
        
        char fileName[MAX_PATH_LEN];
        char subDirPath[MAX_PATH_LEN] = "";
        char* lastBackslash = strrchr(relPath, '\\');
        if (lastBackslash) {
            strcpy(fileName, lastBackslash + 1);
            strncpy(subDirPath, relPath, lastBackslash - relPath);
            subDirPath[lastBackslash - relPath] = '\0';
        } else {
            strcpy(fileName, relPath);
        }

        if (!MatchFileName(fileName)) {
            int percent = (int)((double)(i + 1) / total * 100);
            SetProgress(hWnd, percent);
            continue;
        }

        char statusMsg[MAX_PATH_LEN + 32];
        sprintf(statusMsg, "\u6b63\u5728%s: %s", g_appData.mode == 0 ? "\u590d\u5236" : "\u79fb\u52a8", fileName);
        SetWindowTextA(g_controls.hStatusText, statusMsg);

        char dstDir[MAX_PATH_LEN];
        sprintf(dstDir, "%s\\%s", targetPath, subDirPath);

        if (strlen(subDirPath) > 0) {
            char tempDir[MAX_PATH_LEN];
            strcpy(tempDir, dstDir);
            for (char* p = tempDir + strlen(targetPath) + 1; *p; p++) {
                if (*p == '\\' || *p == '/') {
                    *p = '\0';
                    CreateDirectoryA(tempDir, NULL);
                    *p = '\\';
                }
            }
            CreateDirectoryA(tempDir, NULL);
        }

        char dstPath[MAX_PATH_LEN];
        GetUniqueFileName(dstPath, dstDir, fileName);

        BOOL result;
        if (g_appData.mode == 0) {
            result = CopyFileA(fullPath, dstPath, FALSE);
        } else {
            result = MoveFileA(fullPath, dstPath);
        }

        if (result) {
            success++;
            char msg[MAX_PATH_LEN + 64];
            if (strcmp(dstPath, dstDir) != 0 && strcmp(fileName, dstPath + strlen(dstDir) + 1) != 0) {
                sprintf(msg, "\u6210\u529f%s: %s -> %s", g_appData.mode == 0 ? "\u590d\u5236" : "\u79fb\u52a8", fileName, dstPath + strlen(dstDir) + 1);
            } else {
                sprintf(msg, "\u6210\u529f%s: %s", g_appData.mode == 0 ? "\u590d\u5236" : "\u79fb\u52a8", fileName);
            }
            AddLog(hWnd, msg);
        } else {
            fail++;
            char msg[MAX_PATH_LEN + 64];
            sprintf(msg, "\u5931\u8d25: %s - \u9519\u8bef\u7801: %d", fileName, GetLastError());
            AddLog(hWnd, msg);
        }

        int percent = (int)((double)(i + 1) / total * 100);
        SetProgress(hWnd, percent);
    }

    for (int i = 0; i < total; i++) {
        free(fileList[i]);
    }
    free(fileList);

    char completeMsg[256];
    sprintf(completeMsg, "\u5b8c\u6210! \u6210\u529f: %d, \u5931\u8d25: %d, \u8df3\u8fc7: %d", success, fail, skipped);
    AddLog(hWnd, completeMsg);
    SetWindowTextA(g_controls.hProgressText, completeMsg);

    char resultMsg[256];
    sprintf(resultMsg, "\u64cd\u4f5c\u5b8c\u6210!\n\u6210\u529f: %d\n\u5931\u8d25: %d\n\u8df3\u8fc7: %d", success, fail, skipped);
    MessageBoxA(hWnd, resultMsg, "\u5b8c\u6210", MB_ICONINFORMATION);

    EnableControls(hWnd, TRUE);
    return 0;
}

DWORD WINAPI ThreadFuncTab2(LPVOID lpParam) {
    HWND hWnd = (HWND)lpParam;

    char targetPath[MAX_PATH_LEN];
    GetWindowTextA(g_controlsTab2.hTxtTarget, targetPath, MAX_PATH_LEN);

    int mode = IsDlgButtonChecked(hWnd, 7016) == BST_CHECKED ? 1 : 0;

    if (g_importedCount == 0) {
        MessageBoxA(hWnd, "\u8bf7\u5148\u5bfc\u5165\u6587\u4ef6\u5217\u8868", "\u63d0\u793a", MB_ICONWARNING);
        EnableControlsTab2(hWnd, TRUE);
        return 0;
    }

    if (strlen(targetPath) == 0) {
        MessageBoxA(hWnd, "\u8bf7\u9009\u62e9\u76ee\u6807\u6587\u4ef6\u5939", "\u63d0\u793a", MB_ICONWARNING);
        EnableControlsTab2(hWnd, TRUE);
        return 0;
    }

    if (!CreateDirectoryA(targetPath, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) {
        MessageBoxA(hWnd, "\u65e0\u6cd5\u521b\u5efa\u76ee\u6807\u6587\u4ef6\u5939", "\u9519\u8bef", MB_ICONERROR);
        EnableControlsTab2(hWnd, TRUE);
        return 0;
    }

    SYSTEMTIME st;
    GetLocalTime(&st);
    char logFilePath[MAX_PATH_LEN];
    sprintf(logFilePath, "%s\\%s_failed_%04d%02d%02d_%02d%02d%02d.log",
            targetPath, mode == 0 ? "copy" : "move",
            st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

    FILE* fpLog = fopen(logFilePath, "w");
    if (fpLog) {
        fprintf(fpLog, "%s failed log - %04d-%02d-%02d %02d:%02d:%02d\r\n",
                mode == 0 ? "Copy" : "Move",
                st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
        fprintf(fpLog, "Target folder: %s\r\n", targetPath);
        fprintf(fpLog, "=================================================\r\n\r\n");
    }

    int total = g_importedCount;
    int success = 0;
    int fail = 0;

    char startMsg[64];
    sprintf(startMsg, "\u5f00\u59cb%s %d \u4e2a\u6587\u4ef6...", mode == 0 ? "\u590d\u5236" : "\u79fb\u52a8", total);
    AddLogTab2(hWnd, startMsg);

    for (int i = 0; i < total; i++) {
        if (g_bCancelTab2) {
            AddLogTab2(hWnd, "\u64cd\u4f5c\u5df2\u53d6\u6d88");
            break;
        }

        while (g_bPausedTab2 && !g_bCancelTab2) {
            Sleep(100);
        }

        if (g_bCancelTab2) {
            AddLogTab2(hWnd, "\u64cd\u4f5c\u5df2\u53d6\u6d88");
            break;
        }

        const char* fullSrcPath = g_importedFiles[i];

        const char* fileName = strrchr(fullSrcPath, '\\');
        if (fileName) {
            fileName++;
        } else {
            fileName = fullSrcPath;
        }

        char statusMsg[MAX_PATH_LEN + 32];
        sprintf(statusMsg, "\u6b63\u5728%s: %s", mode == 0 ? "\u590d\u5236" : "\u79fb\u52a8", fileName);
        SetWindowTextA(g_controlsTab2.hStatusText, statusMsg);

        char dstPath[MAX_PATH_LEN];
        sprintf(dstPath, "%s\\%s", targetPath, fileName);

        BOOL result;
        if (mode == 0) {
            result = CopyFileA(fullSrcPath, dstPath, FALSE);
        } else {
            result = MoveFileA(fullSrcPath, dstPath);
        }

        if (result) {
            success++;
            char msg[MAX_PATH_LEN + 32];
            sprintf(msg, "\u6210\u529f%s: %s", mode == 0 ? "\u590d\u5236" : "\u79fb\u52a8", fileName);
            AddLogTab2(hWnd, msg);
        } else {
            fail++;
            char msg[MAX_PATH_LEN + 64];
            sprintf(msg, "\u5931\u8d25: %s - \u9519\u8bef\u7801: %d", fullSrcPath, GetLastError());
            AddLogTab2(hWnd, msg);

            if (fpLog) {
                fprintf(fpLog, "[ERROR %d] %s\r\n", GetLastError(), fullSrcPath);
            }
        }

        int percent = (int)((double)(i + 1) / total * 100);
        SetProgressTab2(hWnd, percent);
    }

    if (fpLog) {
        fprintf(fpLog, "\r\n=================================================\r\n");
        fprintf(fpLog, "Total: %d, Success: %d, Failed: %d\r\n", total, success, fail);
        fclose(fpLog);
    }

    char completeMsg[256];
    sprintf(completeMsg, "\u5b8c\u6210! \u6210\u529f: %d, \u5931\u8d25: %d", success, fail);
    AddLogTab2(hWnd, completeMsg);
    SetWindowTextA(g_controlsTab2.hProgressText, completeMsg);

    char resultMsg[256];
    sprintf(resultMsg, "\u64cd\u4f5c\u5b8c\u6210!\n\u6210\u529f: %d\n\u5931\u8d25: %d", success, fail);
    if (fail > 0 && fpLog) {
        sprintf(resultMsg + strlen(resultMsg), "\n\n\u5df2\u5c06\u5931\u8d25\u6587\u4ef6\u5199\u5165\u65e5\u5fd7:\n%s", logFilePath);
    }
    MessageBoxA(hWnd, resultMsg, "\u5b8c\u6210", MB_ICONINFORMATION);

    EnableControlsTab2(hWnd, TRUE);
    return 0;
}

void OnExecute(HWND hWnd) {
    g_bCancel = 0;
    g_bPaused = 0;
    EnableControls(hWnd, FALSE);
    SendMessage(g_controls.hListBox, LB_RESETCONTENT, 0, 0);
    SetProgress(hWnd, 0);
    SetWindowTextA(g_controls.hProgressText, "\u51c6\u5907\u4e2d...");
    SetWindowTextA(g_controls.hStatusText, "");
    SetWindowTextA(g_controls.hBtnPause, g_szPause);

    g_appData.mode = IsDlgButtonChecked(hWnd, 3003) == BST_CHECKED ? 1 : 0;
    g_appData.includeSubfolders = IsDlgButtonChecked(hWnd, 3004) == BST_CHECKED;

    if (g_appData.listEnabled) {
        if (g_appData.fileCount == 0) {
            ParseFilterPatterns(hWnd);
        }
        if (g_appData.fileCount == 0) {
            MessageBoxA(hWnd, "\u8bf7\u8f93\u5165\u6216\u5bfc\u5165\u7b5b\u9009\u6a21\u5f0f", "\u63d0\u793a", MB_ICONWARNING);
            EnableControls(hWnd, TRUE);
            return;
        }
    } else {
        g_appData.fileCount = 0;
    }

    char msg[64];
    sprintf(msg, "\u5f00\u59cb%s\u64cd\u4f5c...", g_appData.mode == 0 ? "\u590d\u5236" : "\u79fb\u52a8");
    AddLog(hWnd, msg);

    DWORD threadId;
    g_hThread = CreateThread(NULL, 0, ThreadFunc, hWnd, 0, &threadId);
}

void OnPause(HWND hWnd) {
    if (g_bPaused) {
        g_bPaused = 0;
        SetWindowTextA(g_controls.hBtnPause, g_szPause);
        AddLog(hWnd, "\u5df2\u7ee7\u7eed");
    } else {
        g_bPaused = 1;
        SetWindowTextA(g_controls.hBtnPause, g_szResume);
        AddLog(hWnd, "\u5df2\u6682\u505c");
    }
}

void OnStop(HWND hWnd) {
    g_bCancel = 1;
    g_bPaused = 0;
    AddLog(hWnd, "\u505c\u6b62\u4e2d...");
}

void OnCheckListEnabled(HWND hWnd) {
    if (IsDlgButtonChecked(hWnd, 3001) == BST_CHECKED) {
        ParseFilterPatterns(hWnd);
        if (g_appData.fileCount == 0) {
            CheckDlgButton(hWnd, 3001, BST_UNCHECKED);
            MessageBoxA(hWnd, "\u8bf7\u8f93\u5165\u6216\u5bfc\u5165\u7b5b\u9009\u6a21\u5f0f", "\u63d0\u793a", MB_ICONINFORMATION);
            return;
        }
        AddLog(hWnd, "\u5df2\u542f\u7528\u6587\u4ef6\u5217\u8868\u7b5b\u9009");
    } else {
        AddLog(hWnd, "\u5df2\u7981\u7528\u6587\u4ef6\u5217\u8868\u7b5b\u9009");
    }
}

void OnStartTab2(HWND hWnd) {
    g_bCancelTab2 = 0;
    g_bPausedTab2 = 0;
    EnableControlsTab2(hWnd, FALSE);
    SendMessage(g_controlsTab2.hListBox, LB_RESETCONTENT, 0, 0);
    SetProgressTab2(hWnd, 0);
    SetWindowTextA(g_controlsTab2.hProgressText, "\u51c6\u5907\u4e2d...");
    SetWindowTextA(g_controlsTab2.hStatusText, "");
    SetWindowTextA(g_controlsTab2.hBtnPause, g_szPause);

    AddLogTab2(hWnd, "\u5f00\u59cb\u590d\u5236\u64cd\u4f5c...");

    DWORD threadId;
    g_hThreadTab2 = CreateThread(NULL, 0, ThreadFuncTab2, hWnd, 0, &threadId);
}

void OnPauseTab2(HWND hWnd) {
    if (g_bPausedTab2) {
        g_bPausedTab2 = 0;
        SetWindowTextA(g_controlsTab2.hBtnPause, g_szPause);
        AddLogTab2(hWnd, "\u5df2\u7ee7\u7eed");
    } else {
        g_bPausedTab2 = 1;
        SetWindowTextA(g_controlsTab2.hBtnPause, g_szResume);
        AddLogTab2(hWnd, "\u5df2\u6682\u505c");
    }
}

void OnStopTab2(HWND hWnd) {
    g_bCancelTab2 = 1;
    g_bPausedTab2 = 0;
    AddLogTab2(hWnd, "\u505c\u6b62\u4e2d...");
}

#define IDC_BTN_SOURCE 1001
#define IDC_BTN_TARGET 1002
#define IDC_BTN_LIST 1003
#define IDC_BTN_EXECUTE 1004
#define IDC_BTN_PAUSE 1005
#define IDC_BTN_STOP 1006
#define IDC_TXT_SOURCE 2001
#define IDC_TXT_TARGET 2002
#define IDC_TXT_LIST 2003
#define IDC_CHK_LIST 3001
#define IDC_RADIO_COPY 3002
#define IDC_RADIO_MOVE 3003
#define IDC_CHK_INCLUDE_SUBFOLDERS 3004
#define IDC_LBL_SOURCE 4001
#define IDC_LBL_TARGET 4002
#define IDC_LBL_LIST 4003
#define IDC_LBL_MODE 4004
#define IDC_LBL_LOG 4005
#define IDC_LBL_LIST_INFO 4006
#define IDC_LIST_LOG 5001
#define IDC_PROGRESS 5002
#define IDC_PROGRESS_TEXT 5003
#define IDC_TAB_MAIN 6001

#define IDC_TAB2_BTN_IMPORT 7001
#define IDC_TAB2_BTN_TARGET 7002
#define IDC_TAB2_BTN_START 7003
#define IDC_TAB2_BTN_PAUSE 7004
#define IDC_TAB2_BTN_STOP 7005
#define IDC_TAB2_TXT_TARGET 7006
#define IDC_TAB2_LBL_FILE_COUNT 7007
#define IDC_TAB2_LIST_LOG 7008
#define IDC_TAB2_PROGRESS 7009
#define IDC_TAB2_PROGRESS_TEXT 7010
#define IDC_TAB2_LBL_TARGET 7011
#define IDC_TAB2_LBL_TARGET_FOLDER 7012
#define IDC_TAB2_STATUS 7013
#define IDC_TAB2_LBL_LOG 7014
#define IDC_TAB2_RADIO_COPY 7015
#define IDC_TAB2_RADIO_MOVE 7016
#define IDC_TAB2_LBL_MODE 7017

void CreateTab1Controls(HWND hWnd, HWND hTab) {
    RECT rc;
    GetWindowRect(hTab, &rc);
    MapWindowPoints(NULL, hWnd, (POINT*)&rc, 2);
    
    int tabTop = rc.top + 25;
    int tabLeft = rc.left + 5;
    int tabWidth = rc.right - rc.left - 10;
    int tabHeight = rc.bottom - rc.top - 30;

    HFONT hFont = CreateFont(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Microsoft YaHei UI");

    HFONT hBtnFont = CreateFont(-11, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Microsoft YaHei UI");

    CreateWindow("static", g_szSourceFolder,
        WS_VISIBLE | WS_CHILD, tabLeft + 5, tabTop + 10, 85, 18, hWnd, (HMENU)IDC_LBL_SOURCE, NULL, NULL);
    SendMessage(GetDlgItem(hWnd, IDC_LBL_SOURCE), WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controls.hTxtSource = CreateWindow("edit", "",
        WS_VISIBLE | WS_CHILD | ES_READONLY | WS_BORDER,
        tabLeft + 5, tabTop + 30, tabWidth - 60, 24, hWnd, (HMENU)IDC_TXT_SOURCE, NULL, NULL);
    SendMessage(g_controls.hTxtSource, WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controls.hBtnSource = CreateWindow("button", g_szBrowse,
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        tabLeft + tabWidth - 50, tabTop + 28, 45, 26, hWnd, (HMENU)IDC_BTN_SOURCE, NULL, NULL);
    SendMessage(g_controls.hBtnSource, WM_SETFONT, (WPARAM)hBtnFont, TRUE);

    CreateWindow("static", g_szTargetFolder,
        WS_VISIBLE | WS_CHILD, tabLeft + 5, tabTop + 65, 85, 18, hWnd, (HMENU)IDC_LBL_TARGET, NULL, NULL);
    SendMessage(GetDlgItem(hWnd, IDC_LBL_TARGET), WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controls.hTxtTarget = CreateWindow("edit", "",
        WS_VISIBLE | WS_CHILD | ES_READONLY | WS_BORDER,
        tabLeft + 5, tabTop + 85, tabWidth - 60, 24, hWnd, (HMENU)IDC_TXT_TARGET, NULL, NULL);
    SendMessage(g_controls.hTxtTarget, WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controls.hBtnTarget = CreateWindow("button", g_szBrowse,
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        tabLeft + tabWidth - 50, tabTop + 83, 45, 26, hWnd, (HMENU)IDC_BTN_TARGET, NULL, NULL);
    SendMessage(g_controls.hBtnTarget, WM_SETFONT, (WPARAM)hBtnFont, TRUE);

    CreateWindow("static", g_szFileList,
        WS_VISIBLE | WS_CHILD, tabLeft + 5, tabTop + 118, 60, 18, hWnd, (HMENU)IDC_LBL_LIST, NULL, NULL);
    SendMessage(GetDlgItem(hWnd, IDC_LBL_LIST), WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controls.hTxtList = CreateWindow("edit", "",
        WS_VISIBLE | WS_CHILD | WS_BORDER | ES_MULTILINE,
        tabLeft + 5, tabTop + 138, tabWidth - 60, 24, hWnd, (HMENU)IDC_TXT_LIST, NULL, NULL);
    SendMessage(g_controls.hTxtList, WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controls.hBtnList = CreateWindow("button", g_szImport,
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        tabLeft + tabWidth - 50, tabTop + 136, 45, 26, hWnd, (HMENU)IDC_BTN_LIST, NULL, NULL);
    SendMessage(g_controls.hBtnList, WM_SETFONT, (WPARAM)hBtnFont, TRUE);

    g_controls.hChkListEnabled = CreateWindow("button", g_szEnableFilter,
        WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX,
        tabLeft + 70, tabTop + 117, 140, 18, hWnd, (HMENU)IDC_CHK_LIST, NULL, NULL);
    SendMessage(g_controls.hChkListEnabled, WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controls.hLblListInfo = CreateWindow("static", "",
        WS_VISIBLE | WS_CHILD,
        tabLeft + 170, tabTop + 119, 150, 14, hWnd, (HMENU)IDC_LBL_LIST_INFO, NULL, NULL);
    SendMessage(GetDlgItem(hWnd, IDC_LBL_LIST_INFO), WM_SETFONT, (WPARAM)hFont, TRUE);

    CreateWindow("static", g_szMode,
        WS_VISIBLE | WS_CHILD, tabLeft + 5, tabTop + 175, 45, 18, hWnd, (HMENU)IDC_LBL_MODE, NULL, NULL);
    SendMessage(GetDlgItem(hWnd, IDC_LBL_MODE), WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controls.hRadioCopy = CreateWindow("button", g_szCopy,
        WS_VISIBLE | WS_CHILD | BS_AUTORADIOBUTTON | WS_GROUP,
        tabLeft + 50, tabTop + 174, 55, 20, hWnd, (HMENU)IDC_RADIO_COPY, NULL, NULL);
    SendMessage(g_controls.hRadioCopy, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(g_controls.hRadioCopy, BM_SETCHECK, BST_CHECKED, 0);

    g_controls.hRadioMove = CreateWindow("button", g_szMove,
        WS_VISIBLE | WS_CHILD | BS_AUTORADIOBUTTON,
        tabLeft + 110, tabTop + 174, 55, 20, hWnd, (HMENU)IDC_RADIO_MOVE, NULL, NULL);
    SendMessage(g_controls.hRadioMove, WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controls.hChkIncludeSubfolders = CreateWindow("button", g_szIncludeSubfolders,
        WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX,
        tabLeft + 175, tabTop + 174, 120, 18, hWnd, (HMENU)IDC_CHK_INCLUDE_SUBFOLDERS, NULL, NULL);
    SendMessage(g_controls.hChkIncludeSubfolders, WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controls.hBtnExecute = CreateWindow("button", g_szExecute,
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        tabLeft + 5, tabTop + 205, 110, 32, hWnd, (HMENU)IDC_BTN_EXECUTE, NULL, NULL);
    SendMessage(g_controls.hBtnExecute, WM_SETFONT, (WPARAM)hBtnFont, TRUE);

    g_controls.hBtnPause = CreateWindow("button", g_szPause,
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        tabLeft + 125, tabTop + 205, 110, 32, hWnd, (HMENU)IDC_BTN_PAUSE, NULL, NULL);
    SendMessage(g_controls.hBtnPause, WM_SETFONT, (WPARAM)hBtnFont, TRUE);
    EnableWindow(g_controls.hBtnPause, FALSE);

    g_controls.hBtnStop = CreateWindow("button", g_szStop,
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        tabLeft + 245, tabTop + 205, tabWidth - 250, 32, hWnd, (HMENU)IDC_BTN_STOP, NULL, NULL);
    SendMessage(g_controls.hBtnStop, WM_SETFONT, (WPARAM)hBtnFont, TRUE);
    EnableWindow(g_controls.hBtnStop, FALSE);

    g_controls.hProgressBar = CreateWindow(PROGRESS_CLASS, "",
        WS_VISIBLE | WS_CHILD | PBS_SMOOTH,
        tabLeft + 5, tabTop + 248, tabWidth - 10, 16, hWnd, (HMENU)IDC_PROGRESS, NULL, NULL);
    SendMessage(g_controls.hProgressBar, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
    SendMessage(g_controls.hProgressBar, PBM_SETPOS, 0, 0);

    g_controls.hProgressText = CreateWindow("static", g_szReady,
        WS_VISIBLE | WS_CHILD,
        tabLeft + 5, tabTop + 268, tabWidth - 10, 16, hWnd, (HMENU)IDC_PROGRESS_TEXT, NULL, NULL);
    SendMessage(GetDlgItem(hWnd, IDC_PROGRESS_TEXT), WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controls.hStatusText = CreateWindow("static", "",
        WS_VISIBLE | WS_CHILD,
        tabLeft + 5, tabTop + 288, tabWidth - 10, 16, hWnd, (HMENU)IDC_PROGRESS_TEXT + 1, NULL, NULL);
    SendMessage(GetDlgItem(hWnd, IDC_PROGRESS_TEXT + 1), WM_SETFONT, (WPARAM)hFont, TRUE);

    CreateWindow("static", g_szLog,
        WS_VISIBLE | WS_CHILD, tabLeft + 5, tabTop + 308, 30, 16, hWnd, (HMENU)IDC_LBL_LOG, NULL, NULL);
    SendMessage(GetDlgItem(hWnd, IDC_LBL_LOG), WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controls.hListBox = CreateWindow("listbox", "",
        WS_VISIBLE | WS_CHILD | WS_VSCROLL | WS_HSCROLL | LBS_DISABLENOSCROLL | WS_BORDER,
        tabLeft + 5, tabTop + 326, tabWidth - 10, tabHeight - 340, hWnd, (HMENU)IDC_LIST_LOG, NULL, NULL);
    SendMessage(g_controls.hListBox, WM_SETFONT, (WPARAM)hFont, TRUE);
}

void CreateTab2Controls(HWND hWnd, HWND hTab) {
    RECT rc;
    GetWindowRect(hTab, &rc);
    MapWindowPoints(NULL, hWnd, (POINT*)&rc, 2);
    
    int tabTop = rc.top + 25;
    int tabLeft = rc.left + 5;
    int tabWidth = rc.right - rc.left - 10;
    int tabHeight = rc.bottom - rc.top - 30;

    HFONT hFont = CreateFont(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Microsoft YaHei UI");

    HFONT hBtnFont = CreateFont(-11, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Microsoft YaHei UI");

    g_controlsTab2.hLblSelectFile = CreateWindow("static", g_szSelectFileList,
        WS_CHILD, tabLeft + 5, tabTop + 10, 85, 18, hWnd, (HMENU)IDC_TAB2_LBL_TARGET, NULL, NULL);
    SendMessage(GetDlgItem(hWnd, IDC_TAB2_LBL_TARGET), WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controlsTab2.hLblFileCount = CreateWindow("static", g_szFileCount,
        WS_CHILD, tabLeft + 5, tabTop + 30, 150, 16, hWnd, (HMENU)IDC_TAB2_LBL_FILE_COUNT, NULL, NULL);
    SendMessage(GetDlgItem(hWnd, IDC_TAB2_LBL_FILE_COUNT), WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controlsTab2.hBtnImport = CreateWindow("button", g_szImport,
        WS_CHILD | BS_PUSHBUTTON,
        tabLeft + 200, tabTop + 8, 50, 26, hWnd, (HMENU)IDC_TAB2_BTN_IMPORT, NULL, NULL);
    SendMessage(g_controlsTab2.hBtnImport, WM_SETFONT, (WPARAM)hBtnFont, TRUE);

    CreateWindow("static", g_szTargetFolder,
        WS_CHILD, tabLeft + 5, tabTop + 55, 85, 18, hWnd, (HMENU)IDC_TAB2_LBL_TARGET_FOLDER, NULL, NULL);
    SendMessage(GetDlgItem(hWnd, IDC_TAB2_LBL_TARGET_FOLDER), WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controlsTab2.hTxtTarget = CreateWindow("edit", "",
        WS_CHILD | ES_READONLY | WS_BORDER,
        tabLeft + 5, tabTop + 75, tabWidth - 60, 24, hWnd, (HMENU)IDC_TAB2_TXT_TARGET, NULL, NULL);
    SendMessage(g_controlsTab2.hTxtTarget, WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controlsTab2.hBtnTarget = CreateWindow("button", g_szBrowse,
        WS_CHILD | BS_PUSHBUTTON,
        tabLeft + tabWidth - 50, tabTop + 73, 45, 26, hWnd, (HMENU)IDC_TAB2_BTN_TARGET, NULL, NULL);
    SendMessage(g_controlsTab2.hBtnTarget, WM_SETFONT, (WPARAM)hBtnFont, TRUE);

    CreateWindow("static", g_szMode,
        WS_CHILD, tabLeft + 5, tabTop + 108, 45, 18, hWnd, (HMENU)IDC_TAB2_LBL_MODE, NULL, NULL);
    SendMessage(GetDlgItem(hWnd, IDC_TAB2_LBL_MODE), WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controlsTab2.hRadioCopyTab2 = CreateWindow("button", g_szCopy,
        WS_CHILD | BS_AUTORADIOBUTTON | WS_GROUP,
        tabLeft + 50, tabTop + 107, 55, 20, hWnd, (HMENU)IDC_TAB2_RADIO_COPY, NULL, NULL);
    SendMessage(g_controlsTab2.hRadioCopyTab2, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(g_controlsTab2.hRadioCopyTab2, BM_SETCHECK, BST_CHECKED, 0);

    g_controlsTab2.hRadioMoveTab2 = CreateWindow("button", g_szMove,
        WS_CHILD | BS_AUTORADIOBUTTON,
        tabLeft + 110, tabTop + 107, 55, 20, hWnd, (HMENU)IDC_TAB2_RADIO_MOVE, NULL, NULL);
    SendMessage(g_controlsTab2.hRadioMoveTab2, WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controlsTab2.hBtnStart = CreateWindow("button", g_szStart,
        WS_CHILD | BS_PUSHBUTTON,
        tabLeft + 5, tabTop + 155, 110, 32, hWnd, (HMENU)IDC_TAB2_BTN_START, NULL, NULL);
    SendMessage(g_controlsTab2.hBtnStart, WM_SETFONT, (WPARAM)hBtnFont, TRUE);

    g_controlsTab2.hBtnPause = CreateWindow("button", g_szPause,
        WS_CHILD | BS_PUSHBUTTON,
        tabLeft + 125, tabTop + 155, 110, 32, hWnd, (HMENU)IDC_TAB2_BTN_PAUSE, NULL, NULL);
    SendMessage(g_controlsTab2.hBtnPause, WM_SETFONT, (WPARAM)hBtnFont, TRUE);
    EnableWindow(g_controlsTab2.hBtnPause, FALSE);

    g_controlsTab2.hBtnStop = CreateWindow("button", g_szStop,
        WS_CHILD | BS_PUSHBUTTON,
        tabLeft + 245, tabTop + 155, tabWidth - 250, 32, hWnd, (HMENU)IDC_TAB2_BTN_STOP, NULL, NULL);
    SendMessage(g_controlsTab2.hBtnStop, WM_SETFONT, (WPARAM)hBtnFont, TRUE);
    EnableWindow(g_controlsTab2.hBtnStop, FALSE);

    g_controlsTab2.hProgressBar = CreateWindow(PROGRESS_CLASS, "",
        WS_CHILD | PBS_SMOOTH,
        tabLeft + 5, tabTop + 198, tabWidth - 10, 16, hWnd, (HMENU)IDC_TAB2_PROGRESS, NULL, NULL);
    SendMessage(g_controlsTab2.hProgressBar, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
    SendMessage(g_controlsTab2.hProgressBar, PBM_SETPOS, 0, 0);

    g_controlsTab2.hProgressText = CreateWindow("static", g_szReady,
        WS_CHILD,
        tabLeft + 5, tabTop + 218, tabWidth - 10, 16, hWnd, (HMENU)IDC_TAB2_PROGRESS_TEXT, NULL, NULL);
    SendMessage(GetDlgItem(hWnd, IDC_TAB2_PROGRESS_TEXT), WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controlsTab2.hStatusText = CreateWindow("static", "",
        WS_CHILD,
        tabLeft + 5, tabTop + 203, tabWidth - 10, 16, hWnd, (HMENU)IDC_TAB2_STATUS, NULL, NULL);
    SendMessage(GetDlgItem(hWnd, IDC_TAB2_STATUS), WM_SETFONT, (WPARAM)hFont, TRUE);

    CreateWindow("static", g_szLog,
        WS_CHILD, tabLeft + 5, tabTop + 223, 30, 16, hWnd, (HMENU)IDC_TAB2_LBL_LOG, NULL, NULL);
    SendMessage(GetDlgItem(hWnd, IDC_TAB2_LBL_LOG), WM_SETFONT, (WPARAM)hFont, TRUE);

    g_controlsTab2.hListBox = CreateWindow("listbox", "",
        WS_CHILD | WS_VSCROLL | WS_HSCROLL | LBS_DISABLENOSCROLL | WS_BORDER,
        tabLeft + 5, tabTop + 241, tabWidth - 10, tabHeight - 255, hWnd, (HMENU)IDC_TAB2_LIST_LOG, NULL, NULL);
    SendMessage(g_controlsTab2.hListBox, WM_SETFONT, (WPARAM)hFont, TRUE);
}

void ShowTab1Controls(HWND hWnd, BOOL show) {
    int style = show ? WS_VISIBLE : 0;
    int exStyle = 0;
    
    ShowWindow(g_controls.hTxtSource, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controls.hBtnSource, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controls.hTxtTarget, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controls.hBtnTarget, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controls.hTxtList, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controls.hBtnList, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controls.hChkListEnabled, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controls.hLblListInfo, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controls.hRadioCopy, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controls.hRadioMove, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controls.hBtnExecute, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controls.hBtnPause, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controls.hBtnStop, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controls.hProgressBar, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controls.hProgressText, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controls.hStatusText, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controls.hListBox, show ? SW_SHOW : SW_HIDE);
    
    ShowWindow(GetDlgItem(hWnd, IDC_LBL_SOURCE), show ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(hWnd, IDC_LBL_TARGET), show ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(hWnd, IDC_LBL_LIST), show ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(hWnd, IDC_LBL_MODE), show ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(hWnd, IDC_LBL_LOG), show ? SW_SHOW : SW_HIDE);
}

void ShowTab2Controls(HWND hWnd, BOOL show) {
    ShowWindow(g_controlsTab2.hBtnImport, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controlsTab2.hBtnTarget, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controlsTab2.hBtnStart, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controlsTab2.hBtnPause, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controlsTab2.hBtnStop, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controlsTab2.hTxtTarget, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controlsTab2.hLblFileCount, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controlsTab2.hLblSelectFile, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controlsTab2.hProgressBar, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controlsTab2.hProgressText, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controlsTab2.hStatusText, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controlsTab2.hListBox, show ? SW_SHOW : SW_HIDE);

    ShowWindow(GetDlgItem(hWnd, IDC_TAB2_LBL_TARGET_FOLDER), show ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(hWnd, IDC_TAB2_LBL_LOG), show ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(hWnd, IDC_TAB2_LBL_MODE), show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controlsTab2.hRadioCopyTab2, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_controlsTab2.hRadioMoveTab2, show ? SW_SHOW : SW_HIDE);

    ShowWindow(g_controls.hTxtSource, show ? SW_HIDE : SW_SHOW);
    ShowWindow(g_controls.hBtnSource, show ? SW_HIDE : SW_SHOW);
    ShowWindow(g_controls.hTxtTarget, show ? SW_HIDE : SW_SHOW);
    ShowWindow(g_controls.hBtnTarget, show ? SW_HIDE : SW_SHOW);
    ShowWindow(g_controls.hTxtList, show ? SW_HIDE : SW_SHOW);
    ShowWindow(g_controls.hBtnList, show ? SW_HIDE : SW_SHOW);
    ShowWindow(g_controls.hChkListEnabled, show ? SW_HIDE : SW_SHOW);
    ShowWindow(g_controls.hLblListInfo, show ? SW_HIDE : SW_SHOW);
    ShowWindow(g_controls.hRadioCopy, show ? SW_HIDE : SW_SHOW);
    ShowWindow(g_controls.hRadioMove, show ? SW_HIDE : SW_SHOW);
    ShowWindow(g_controls.hChkIncludeSubfolders, show ? SW_HIDE : SW_SHOW);
    ShowWindow(g_controls.hBtnExecute, show ? SW_HIDE : SW_SHOW);
    ShowWindow(g_controls.hBtnPause, show ? SW_HIDE : SW_SHOW);
    ShowWindow(g_controls.hBtnStop, show ? SW_HIDE : SW_SHOW);
    ShowWindow(g_controls.hProgressBar, show ? SW_HIDE : SW_SHOW);
    ShowWindow(g_controls.hProgressText, show ? SW_HIDE : SW_SHOW);
    ShowWindow(g_controls.hStatusText, show ? SW_HIDE : SW_SHOW);
    ShowWindow(GetDlgItem(hWnd, IDC_LBL_SOURCE), show ? SW_HIDE : SW_SHOW);
    ShowWindow(GetDlgItem(hWnd, IDC_LBL_TARGET), show ? SW_HIDE : SW_SHOW);
    ShowWindow(GetDlgItem(hWnd, IDC_LBL_LIST), show ? SW_HIDE : SW_SHOW);
}

int g_currentTab = 0;

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HFONT hFont = CreateFont(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Microsoft YaHei UI");

            INITCOMMONCONTROLSEX icex;
            icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
            icex.dwICC = ICC_TAB_CLASSES;
            InitCommonControlsEx(&icex);

            g_controlsTab2.hTabControl = CreateWindow(WC_TABCONTROL, "",
                WS_VISIBLE | WS_CHILD | TCS_MULTILINE,
                5, 5, 395, 440, hWnd, (HMENU)IDC_TAB_MAIN, NULL, NULL);
            SendMessage(g_controlsTab2.hTabControl, WM_SETFONT, (WPARAM)hFont, TRUE);

            TCITEM tie;
            tie.mask = TCIF_TEXT;
            tie.pszText = g_szTab1;
            SendMessage(g_controlsTab2.hTabControl, TCM_INSERTITEM, 0, (LPARAM)&tie);
            tie.pszText = g_szTab2;
            SendMessage(g_controlsTab2.hTabControl, TCM_INSERTITEM, 1, (LPARAM)&tie);

            CreateTab1Controls(hWnd, g_controlsTab2.hTabControl);
            CreateTab2Controls(hWnd, g_controlsTab2.hTabControl);

            ShowTab2Controls(hWnd, FALSE);

            CoInitialize(NULL);
            break;
        }

        case WM_COMMAND: {
            int wmId = LOWORD(wParam);

            if (wmId == IDC_BTN_SOURCE) {
                BrowseFolder(hWnd, g_appData.sourcePath, 1);
            }
            else if (wmId == IDC_BTN_TARGET) {
                BrowseFolder(hWnd, g_appData.targetPath, 0);
            }
            else if (wmId == IDC_BTN_LIST) {
                BrowseFileList(hWnd);
            }
            else if (wmId == IDC_CHK_LIST) {
                g_appData.listEnabled = (IsDlgButtonChecked(hWnd, IDC_CHK_LIST) == BST_CHECKED);
                OnCheckListEnabled(hWnd);
            }
            else if (wmId == IDC_CHK_INCLUDE_SUBFOLDERS) {
                g_appData.includeSubfolders = (IsDlgButtonChecked(hWnd, IDC_CHK_INCLUDE_SUBFOLDERS) == BST_CHECKED);
            }
            else if (wmId == IDC_BTN_EXECUTE) {
                OnExecute(hWnd);
            }
            else if (wmId == IDC_BTN_PAUSE) {
                OnPause(hWnd);
            }
            else if (wmId == IDC_BTN_STOP) {
                OnStop(hWnd);
            }
            else if (wmId == IDC_TAB2_BTN_IMPORT) {
                BrowseFileList(hWnd);
            }
            else if (wmId == IDC_TAB2_BTN_TARGET) {
                BrowseFolderTab2(hWnd);
            }
            else if (wmId == IDC_TAB2_BTN_START) {
                OnStartTab2(hWnd);
            }
            else if (wmId == IDC_TAB2_BTN_PAUSE) {
                OnPauseTab2(hWnd);
            }
            else if (wmId == IDC_TAB2_BTN_STOP) {
                OnStopTab2(hWnd);
            }
            break;
        }

        case WM_NOTIFY: {
            NMHDR* pnmh = (NMHDR*)lParam;
            if (pnmh->idFrom == IDC_TAB_MAIN && pnmh->code == TCN_SELCHANGE) {
                int sel = SendMessage(g_controlsTab2.hTabControl, TCM_GETCURSEL, 0, 0);
                
                if (sel == 0) {
                    ShowTab1Controls(hWnd, TRUE);
                    ShowTab2Controls(hWnd, FALSE);
                } else {
                    ShowTab1Controls(hWnd, FALSE);
                    ShowTab2Controls(hWnd, TRUE);
                }
            }
            break;
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            break;

        default:
            return DefWindowProc(hWnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    InitStrings();

    WNDCLASSEX wc = {0};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "FileMoverClass";
    wc.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(101));
    wc.hIconSm = LoadIcon(hInstance, MAKEINTRESOURCE(101));
    RegisterClassEx(&wc);

    HWND hWnd = CreateWindow(
        "FileMoverClass", "\u6587\u4ef6\u6279\u91cf\u590d\u5236/\u79fb\u52a8\u5de5\u5177",
        WS_VISIBLE | WS_OVERLAPPED | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 420, 490,
        NULL, NULL, hInstance, NULL
    );

    ShowWindow(hWnd, SW_SHOWNORMAL);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}