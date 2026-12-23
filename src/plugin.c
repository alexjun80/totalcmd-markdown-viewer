#define UNICODE
#define _UNICODE
#include <windows.h>
#include <wchar.h>
#include <stdio.h>
#include "position.h"

static HINSTANCE instance;
typedef struct { PROCESS_INFORMATION pi; HWND root; BOOL placed; } State;
static LRESULT CALLBACK HostProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    State *s = (State*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    if (msg == WM_TIMER && s && !s->placed && IsWindowVisible(s->root)) {
        PlaceLister(s->root); s->placed=TRUE;
    }
    if (msg == WM_TIMER || msg == WM_SIZE) {
        HWND child = GetWindow(hwnd, GW_CHILD); RECT r; GetClientRect(hwnd, &r);
        if (child) MoveWindow(child, 0, 0, r.right, r.bottom, TRUE);
    }
    if (msg == WM_DESTROY && s) {
        SaveLister(s->root);
        KillTimer(hwnd, 1);
        if (s->pi.hProcess) { TerminateProcess(s->pi.hProcess, 0); CloseHandle(s->pi.hProcess); CloseHandle(s->pi.hThread); }
        HeapFree(GetProcessHeap(), 0, s);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID reserved) { if (reason == DLL_PROCESS_ATTACH) { instance=h; DisableThreadLibraryCalls(h); } else if (reason == DLL_PROCESS_DETACH && position_data) { UnmapViewOfFile(position_data); position_data=NULL; } return TRUE; }
__declspec(dllexport) HWND __stdcall ListLoadW(HWND parent, wchar_t *file, int flags) {
    wchar_t path[32768], exe[32768], *slash, *command; STARTUPINFOW si={sizeof(si)}; PROCESS_INFORMATION pi={0};
    if (!GetModuleFileNameW(instance, path, 32768)) return NULL;
    slash=wcsrchr(path, L'\\'); if (!slash) return NULL; *slash=0;
#ifdef _WIN64
    if (swprintf(exe, 32768, L"%ls\\viewer64.exe", path)<0) return NULL;
#else
    if (swprintf(exe, 32768, L"%ls\\viewer32.exe", path)<0) return NULL;
#endif
    WNDCLASSW wc={0}; wc.lpfnWndProc=HostProc; wc.hInstance=instance; wc.lpszClassName=L"TotalMdHost"; wc.hCursor=LoadCursor(NULL, IDC_ARROW); wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1); RegisterClassW(&wc);
    HWND host=CreateWindowExW(0,wc.lpszClassName,L"",WS_CHILD|WS_VISIBLE|WS_CLIPCHILDREN,0,0,100,100,parent,NULL,instance,NULL);
    if (!host) return NULL;
    State *s=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(State));
    if (!s) { DestroyWindow(host); return NULL; }
    SetWindowLongPtrW(host,GWLP_USERDATA,(LONG_PTR)s);
    size_t n=wcslen(exe)+wcslen(file)+100; command=HeapAlloc(GetProcessHeap(),0,n*sizeof(wchar_t));
    if (!command) { DestroyWindow(host); return NULL; }
    swprintf(command,n,L"\"%ls\" %llu \"%ls\"",exe,(unsigned long long)(ULONG_PTR)host,file);
    BOOL ok=CreateProcessW(exe,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,path,&si,&pi); HeapFree(GetProcessHeap(),0,command);
    if (!ok) { DestroyWindow(host); return NULL; }
    s->pi=pi; s->root=GetAncestor(parent,GA_ROOT); SetTimer(host,1,200,NULL); return host;
}
__declspec(dllexport) HWND __stdcall ListLoad(HWND parent, char *file, int flags) {
    int n=MultiByteToWideChar(CP_ACP,0,file,-1,NULL,0); if (!n) return NULL;
    wchar_t *w=HeapAlloc(GetProcessHeap(),0,n*sizeof(wchar_t)); if (!w) return NULL;
    MultiByteToWideChar(CP_ACP,0,file,-1,w,n); HWND result=ListLoadW(parent,w,flags); HeapFree(GetProcessHeap(),0,w); return result;
}
__declspec(dllexport) void __stdcall ListCloseWindow(HWND hwnd) { DestroyWindow(hwnd); }
__declspec(dllexport) void __stdcall ListGetDetectString(char *s, int maxlen) { const char *v="EXT=\"MD\" | EXT=\"MARKDOWN\""; if(maxlen>0) { lstrcpynA(s,v,maxlen); } }


