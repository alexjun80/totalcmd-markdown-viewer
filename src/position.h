#ifndef TOTALMD_POSITION_H
#define TOTALMD_POSITION_H
#include <windows.h>

typedef struct { LONG valid; RECT rect; BOOL maximized; } SavedPosition;
static HANDLE position_mapping;
static SavedPosition *position_data;

/* The first handle is intentionally retained until the host process exits. This
   keeps the mapping alive even if Total Commander unloads the plugin DLL. */
static void OpenPositionStore(void) {
    wchar_t name[96];
    if (position_data) return;
    wsprintfW(name, L"Local\\TotalMdPosition_%lu", GetCurrentProcessId());
    HANDLE h = CreateFileMappingW(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, sizeof(SavedPosition), name);
    if (!h) return;
    DWORD existing = GetLastError();
    position_data = (SavedPosition*)MapViewOfFile(h, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(SavedPosition));
    if (!position_data || existing == ERROR_ALREADY_EXISTS) CloseHandle(h);
    else position_mapping = h;
}
static BOOL CALLBACK FindCommander(HWND hwnd, LPARAM result) {
    DWORD pid; wchar_t name[64];
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid != GetCurrentProcessId()) return TRUE;
    GetClassNameW(hwnd, name, 64);
    if (lstrcmpW(name, L"TTOTAL_CMD") != 0) return TRUE;
    *(HWND*)result = hwnd;
    return FALSE;
}
static BOOL IsLister(HWND hwnd) {
    wchar_t name[64];
    return hwnd && GetClassNameW(hwnd, name, 64) && lstrcmpW(name, L"TLister") == 0;
}
static RECT CenterInWorkArea(RECT rect, RECT work) {
    int width=rect.right-rect.left, height=rect.bottom-rect.top;
    int maxwidth=work.right-work.left, maxheight=work.bottom-work.top;
    if (width < 1 || width > maxwidth) width=maxwidth;
    if (height < 1 || height > maxheight) height=maxheight;
    rect.left=work.left+(maxwidth-width)/2; rect.top=work.top+(maxheight-height)/2;
    rect.right=rect.left+width; rect.bottom=rect.top+height;
    return rect;
}
static void PlaceLister(HWND lister) {
    if (!IsLister(lister) || GetPropW(lister,L"TotalMdPositioned")) return;
    OpenPositionStore();
    RECT rect; BOOL maximize=FALSE; BOOL restore=position_data && position_data->valid;
    if (restore) {
        rect=position_data->rect;
        maximize=position_data->maximized;
        if (!MonitorFromRect(&rect, MONITOR_DEFAULTTONULL)) restore=FALSE;
    }
    if (!restore) {
        HWND commander=NULL; MONITORINFO mi={sizeof(mi)};
        EnumWindows(FindCommander,(LPARAM)&commander);
        if (!commander || !GetWindowRect(lister,&rect) ||
            !GetMonitorInfoW(MonitorFromWindow(commander,MONITOR_DEFAULTTONEAREST),&mi)) return;
        rect=CenterInWorkArea(rect,mi.rcWork);
        maximize=IsZoomed(lister);
    }
    if (IsZoomed(lister)) ShowWindow(lister, SW_RESTORE);
    SetWindowPos(lister,NULL,rect.left,rect.top,rect.right-rect.left,rect.bottom-rect.top,SWP_NOZORDER|SWP_NOACTIVATE);
    if (maximize) ShowWindow(lister,SW_MAXIMIZE);
    SetPropW(lister,L"TotalMdPositioned",(HANDLE)1);
}
static void SaveLister(HWND lister) {
    if (!IsLister(lister) || !GetPropW(lister,L"TotalMdPositioned")) return;
    OpenPositionStore();
    if (!position_data) return;
    RECT rect;
    if (GetWindowRect(lister,&rect)) {
        position_data->rect=rect;
        position_data->maximized=IsZoomed(lister);
        position_data->valid=1;
    }
}
#endif
