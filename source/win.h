typedef void *P;
typedef long long L;
typedef struct {int x,y;} Point;
typedef struct {int l,t,r,b;} Rect;
typedef struct {U size;int w,h;unsigned short planes,bpp;U comp,len,x,y,used,important;} Info;
typedef struct {U style;L (*proc)(P,U,Q,L);int cb,extra;P inst,icon,cursor,brush;W *menu,*name;} Class;
typedef struct {P hwnd;U msg;Q wp;L lp;U time;Point pt;U private;} Message;
typedef struct {P dc;int erase;Rect r;int restore,inc;Byte reserved[32];} Paint;
typedef struct {U size;P owner,inst;W *filter,*custom;U ncustom,index;W *file;U max;W *title;U mtitle;W *dir,*caption;U flags;unsigned short offset,ext;W *def;L data;P hook;W *tmpl;P reserved;U pad,flagsEx;} FileDlg;
typedef struct {U size;P window;U id,flags,message;P icon; W tip[128];U state,mask;W info[256];U timeout;W title[64];U infoFlags;Byte guid[16];P icon2;} Notify;
_Static_assert(sizeof(FileDlg)==152&&sizeof(Notify)==976&&sizeof(Message)==48&&sizeof(Class)==72&&sizeof(Paint)==72&&sizeof(Info)==40,"Win64 ABI mismatch");
// DLL kernel32
U GetLastError(void);void SetLastError(U);void Sleep(U);
P GetModuleHandleW(W*);void ExitProcess(U);Q GetTickCount64(void);
P VirtualAlloc(P,Q,U,U);int VirtualFree(P,Q,U);void GetLocalTime(unsigned short*);
int GetSystemPowerStatus(Byte*);P LoadLibraryExW(W*,P,U);P GetProcAddress(P,char*);
W *lstrcpynW(W*,W*,int);int lstrcmpiW(W*,W*);
P CreateFileW(W*,U,U,P,U,U,P);int ReadFile(P,P,U,U*,P);int WriteFile(P,P,U,U*,P);int CloseHandle(P);
// DLL user32
P SetParent(P,P);int SetWindowLongW(P,int,int);P GetAncestor(P,U);U GetWindowThreadProcessId(P,U*);
P CreateWindowExW(U,W*,W*,U,int,int,int,int,P,P,P,P);
U RegisterClassW(Class*);int DestroyWindow(P);int IsWindow(P);int IsWindowVisible(P);int IsIconic(P);
int ShowWindow(P,int);int UpdateWindow(P);int InvalidateRect(P,Rect*,int);
P LoadIconW(P,P);P LoadCursorW(P,P);P SetCursor(P);P CreateIcon(P,int,int,Byte,Byte,Byte*,Byte*);
int GetMessageW(Message*,P,U,U);int TranslateMessage(Message*);L DispatchMessageW(Message*);
L DefWindowProcW(P,U,Q,L);void PostQuitMessage(int);int PostMessageW(P,U,Q,L);
int MessageBoxW(P,W*,W*,U);Q SetTimer(P,Q,U,P);int KillTimer(P,Q);
int GetSystemMetrics(int);int AdjustWindowRectEx(Rect*,U,int,U);
int GetClientRect(P,Rect*);int GetWindowRect(P,Rect*);int SetWindowPos(P,P,int,int,int,int,U);
int SetLayeredWindowAttributes(P,U,Byte,U);int GetWindowLongW(P,int);
P GetForegroundWindow(void);int SetForegroundWindow(P);P FindWindowW(W*,W*);
P FindWindowExW(P,P,W*,W*);int EnumWindows(int (*)(P,L),L);
L SendMessageTimeoutW(P,U,Q,L,U,U,Q*);int ClientToScreen(P,Point*);int ScreenToClient(P,Point*);
int GetCursorPos(Point*);P BeginPaint(P,Paint*);int EndPaint(P,Paint*);
int DrawTextW(P,W*,int,Rect*,U);int GetClassNameW(P,W*,int);int SetProcessDPIAware(void);
P CreatePopupMenu(void);int AppendMenuW(P,U,Q,W*);U TrackPopupMenu(P,U,int,int,int,P,P);
int DestroyMenu(P);U RegisterWindowMessageW(W*);int SystemParametersInfoW(U,U,P,U);
// DLL gdi32
P CreateCompatibleDC(P);P CreateDIBSection(P,Info*,U,P*,P,U);P SelectObject(P,P);
int DeleteObject(P);int DeleteDC(P);int GdiFlush(void);
P CreateFontW(int,int,int,int,int,U,U,U,U,U,U,U,U,W*);
int SetBkMode(P,int);U SetTextColor(P,U);int SetStretchBltMode(P,int);
int StretchDIBits(P,int,int,int,int,int,int,int,int,P,Info*,U,U);
int StretchBlt(P,int,int,int,int,P,int,int,int,int,U);
// DLL shell32
int Shell_NotifyIconW(U,Notify*);int SHGetFolderPathW(P,int,P,U,W*);
// DLL comdlg32
int GetOpenFileNameW(FileDlg*);
// DLL ole32
int CoInitializeEx(P,U);void CoUninitialize(void);
// DLL gdiplus
int GdiplusStartup(Q*,P,P);void GdiplusShutdown(Q);int GdipLoadImageFromFile(W*,P*);
int GdipGetImageWidth(P,U*);int GdipGetImageHeight(P,U*);int GdipDisposeImage(P);
int GdipCreateBitmapFromScan0(int,int,int,int,Byte*,P*);int GdipGetImageGraphicsContext(P,P*);
int GdipDrawImageRectI(P,P,int,int,int,int);int GdipDeleteGraphics(P);
int GdipSetInterpolationMode(P,int);
// DLL end
