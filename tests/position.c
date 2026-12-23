#define UNICODE
#define _UNICODE
#include <windows.h>
#include <stdio.h>
#include "../src/position.h"
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) { return DefWindowProcW(h,m,w,l); }
static int check(BOOL value, const char *message) { if (!value) fprintf(stderr,"FAIL: %s\n",message); return value; }
int main(void) {
    RECT input={20,30,420,330}, work={-1920,0,0,1080};
    RECT center=CenterInWorkArea(input,work);
    if (!check(center.left==-1160 && center.top==390 && center.right==-760 && center.bottom==690,"center on negative-coordinate monitor")) return 1;
    HINSTANCE instance=GetModuleHandleW(NULL);
    WNDCLASSW wc={0}; wc.lpfnWndProc=proc; wc.hInstance=instance;
    wc.lpszClassName=L"TTOTAL_CMD"; RegisterClassW(&wc);
    wc.lpszClassName=L"TLister"; RegisterClassW(&wc);
    HWND commander=CreateWindowW(L"TTOTAL_CMD",L"",WS_OVERLAPPEDWINDOW,20,20,500,400,NULL,NULL,instance,NULL);
    HWND first=CreateWindowW(L"TLister",L"",WS_OVERLAPPEDWINDOW,20,20,400,300,NULL,NULL,instance,NULL);
    if (!check(commander && first,"create test windows")) return 1;
    PlaceLister(first);
    MONITORINFO info={sizeof(info)}; RECT got;
    GetMonitorInfoW(MonitorFromWindow(commander,MONITOR_DEFAULTTONEAREST),&info);
    GetWindowRect(first,&got); RECT expected=CenterInWorkArea((RECT){20,20,420,320},info.rcWork);
    if (!check(EqualRect(&got,&expected),"first Lister centered on Commander monitor")) return 1;
    SetWindowPos(first,NULL,info.rcWork.left+20,info.rcWork.top+30,400,300,SWP_NOZORDER|SWP_NOACTIVATE);
    SaveLister(first); GetWindowRect(first,&expected);
    UnmapViewOfFile(position_data); position_data=NULL; /* simulate DLL unload */
    HWND second=CreateWindowW(L"TLister",L"",WS_OVERLAPPEDWINDOW,100,100,200,200,NULL,NULL,instance,NULL);
    PlaceLister(second); GetWindowRect(second,&got);
    if (!check(EqualRect(&got,&expected),"restore last closed position after reload")) return 1;
    DestroyWindow(second); DestroyWindow(first); DestroyWindow(commander);
    puts("Window positioning checks passed"); return 0;
}
