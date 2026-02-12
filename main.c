#include <Windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <stdint.h>
#include <stdio.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;
typedef size_t usize;

typedef struct app app;

app*
AppMake(HWND Hwnd);

void
AppTake(app* App);

void
AppOnMoved(app* App);

void
AppOnResize(app* App, i32 Width, i32 Height);

void
AppOnPaint(app* App, HDC Hdc);

void
AppOnEffectLoaded(app* App);

void
AppOnWallpaperChanged(app* App);

void
AppOnWorkAreaChanged(app* App);

void
AppDisableDpiScaling(void)
{
  HMODULE User32 = LoadLibraryA("user32.dll");
  
  typedef BOOL WINAPI
  set_process_dpi_aware(void);

  typedef BOOL WINAPI 
  set_process_dpi_awareness_context(DPI_AWARENESS_CONTEXT);

  set_process_dpi_aware* SetProcessDpiAware = (set_process_dpi_aware*)GetProcAddress(User32, "SetProcessDpiAware");
  set_process_dpi_awareness_context*SetProcessDPIAwarenessContext = (set_process_dpi_awareness_context *)GetProcAddress(User32, "SetProcessDPIAwarenessContext");
    

  if (SetProcessDPIAwarenessContext)
  {
    if (SetProcessDPIAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)) return;
    if (SetProcessDPIAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE)) return;
  };

  if (SetProcessDpiAware)
  {
    SetProcessDpiAware();
  };
};

void
AppEnableDarkCaption(HWND Hwnd, u32 Dark)
{
  HMODULE DwmApi = LoadLibraryA("dwmapi.dll");

  typedef HRESULT WINAPI
  dwm_set_window_attribute(HWND hwnd, DWORD dwAttribute, LPCVOID pvAttribute, DWORD cbAttribute);

  dwm_set_window_attribute* DwmSetWindowAttribute = (dwm_set_window_attribute*)GetProcAddress(DwmApi, "DwmSetWindowAttribute");

  if (DwmSetWindowAttribute)
  {
    BOOL DarkMode = Dark;
    DwmSetWindowAttribute(Hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &DarkMode, sizeof(DarkMode));
  };

};

LRESULT CALLBACK
AppWindowProc(HWND Hwnd, UINT Msg, WPARAM Wparam, LPARAM Lparam)
{
  app* App = (app*)GetWindowLongPtrW(Hwnd, GWLP_USERDATA);

#define WM_WALLPAPER_CHANGED (WM_USER + 0x10)
#define WM_EFFECT_LOADED (WM_USER + 0x11)

  switch (Msg)
  {
    case WM_CREATE:
    {
      App = AppMake(Hwnd);
      SetWindowLongPtrW(Hwnd, GWLP_USERDATA, (LONG_PTR)App);
      AppEnableDarkCaption(Hwnd, TRUE);      
    } return 0;
    case WM_DESTROY:
    {
      AppTake(App);
    } return 0;
    case WM_PAINT:
    {
      PAINTSTRUCT Ps;
      HDC Hdc = BeginPaint(Hwnd, &Ps);
      AppOnPaint(App, Hdc);
      EndPaint(Hwnd, &Ps);
    } return 0;
    case WM_MOVE:
    {
      AppOnMoved(App);
    } return 0;
    case WM_SIZE:
    {
      AppOnResize(App, LOWORD(Lparam), HIWORD(Lparam));
    } return 0;
    case WM_WALLPAPER_CHANGED:
    {
      AppOnWallpaperChanged(App);
    } return 0;
    case WM_EFFECT_LOADED:
    {
      AppOnEffectLoaded(App);
    } return 0;
    case WM_SETTINGCHANGE:
    {
      AppOnWorkAreaChanged(App);
    } return 0;
  };
  return DefWindowProcW(Hwnd, Msg, Wparam, Lparam);
};

HWND
WindowMake(const char* Title, i32 Width, i32 Height)
{
  wchar_t* ClassName = L"BlurEsque.MainWindow";
  wchar_t WindowName[0x100];
  MultiByteToWideChar(CP_UTF8, 0, Title, -1, WindowName, 0x100);
  WindowName[0xFF] = 0;

  HINSTANCE ModuleHandle = GetModuleHandleA(0);

  WNDCLASSEXW Wc = {0};
  Wc.cbSize = sizeof(Wc);
  Wc.lpszClassName = ClassName;
  Wc.lpfnWndProc = AppWindowProc;
  Wc.hInstance = ModuleHandle;
  Wc.hCursor = LoadCursorA(0, (char*)IDC_ARROW);
  Wc.style = CS_HREDRAW | CS_VREDRAW;
  RegisterClassExW(&Wc);

  RECT Client = {0, 0, Width, Height};
  AdjustWindowRect(&Client, WS_OVERLAPPEDWINDOW, TRUE);
  Width = Client.right - Client.left;
  Height = Client.bottom - Client.top;

  HWND Hwnd = CreateWindowExW(
    WS_EX_APPWINDOW | WS_EX_COMPOSITED, ClassName, WindowName, WS_OVERLAPPEDWINDOW,
    CW_USEDEFAULT, CW_USEDEFAULT, Width, Height,
    NULL, NULL, ModuleHandle, NULL
  );

  return Hwnd;
};

void
AppFatalF(const char* Format, ...)
{
  va_list Args;
  va_start(Args, Format);

  char Out[0x1000];
  vsnprintf(Out, sizeof(Out), Format, Args);
  va_end(Args);

  Out[0xFFF] = 0;

  MessageBoxA(NULL, "Fatal!", Out, MB_OK | MB_ICONEXCLAMATION);

  abort();
};

#ifdef _DEBUG
#define AppAssert(Cond, Msg) \
if (!(Cond)) AppFatalF("%f(%d) %s", __FILE__, __LINE__, (Msg));
#else
#define AppAssert(Cond, Msg) \
if (!(Cond)) AppFatalF(Msg);
#endif

int wWinMain(HINSTANCE a, HINSTANCE b, LPWSTR c, int d)
{
  AppDisableDpiScaling();
  HWND Hwnd = WindowMake("Blur-Esque effect", 1200, 600);

  AppAssert(IsWindow(Hwnd), "Could not initialize the window");

  ShowWindow(Hwnd, SW_SHOWDEFAULT);

  MSG Msg;
  while (GetMessageW(&Msg, 0, 0, 0))
  {
    TranslateMessage(&Msg);
    DispatchMessageW(&Msg);
  };

  return (int)Msg.wParam;
};

typedef struct wallpaper_watcher wallpaper_watcher;
struct wallpaper_watcher
{
  CRITICAL_SECTION CriticalSection;
  u32 Stop;
  HWND Listener;
  DWORD PollTime;
  HANDLE Thread;
};

DWORD WINAPI
WallpaperWatcherThread(void* User)
{
  wallpaper_watcher* Watcher = User;

  WCHAR Paths[2][MAX_PATH];
  usize Index = 0;
  SystemParametersInfoW(SPI_GETDESKWALLPAPER, MAX_PATH, Paths[Index++], 0);

  SetThreadDescription(GetCurrentThread(), L"WallpaperWatcherThread");
  while (1)
  {
    EnterCriticalSection(&Watcher->CriticalSection);
    u32 Stop = Watcher->Stop;
    LeaveCriticalSection(&Watcher->CriticalSection);
    if (Stop) break;

    Sleep(Watcher->PollTime);

    SystemParametersInfoW(SPI_GETDESKWALLPAPER, MAX_PATH, Paths[Index], 0);

    if (wcscmp(Paths[Index], Paths[(Index + 1) % 2]) != 0)
    {
      PostMessageW(Watcher->Listener, WM_WALLPAPER_CHANGED, 0, 0);
    };

    Index = (Index + 1) % 2;
  };
  return 0;
};

wallpaper_watcher*
WallpaperWatcherMake(HWND Listener, DWORD PollTime)
{
  wallpaper_watcher* Watcher = calloc(1, sizeof(*Watcher));

  if (Watcher)
  {
    Watcher->Listener = Listener;
    Watcher->PollTime = PollTime ? PollTime : 500;
    InitializeCriticalSection(&Watcher->CriticalSection);
    Watcher->Thread = CreateThread(NULL, 0, WallpaperWatcherThread, Watcher, 0, 0);
  };
  return Watcher;
};

void
WallpaperWatcherTake(wallpaper_watcher* Watcher)
{
  if (Watcher)
  {
    EnterCriticalSection(&Watcher->CriticalSection);
    Watcher->Stop = 1;
    LeaveCriticalSection(&Watcher->CriticalSection);
    WaitForSingleObject(Watcher->Thread, INFINITE);
    CloseHandle(Watcher->Thread);
    DeleteCriticalSection(&Watcher->CriticalSection);
    free(Watcher);
  };
};

typedef struct p4 p4;

typedef struct p4_worker p4_worker;
struct p4_worker
{
  p4* Parent;
  usize Start, End, Index;
};

typedef void
p4_function(usize i, void* User);

#define p4_PROC(Name) \
void Name(usize i, void* User)

struct p4
{
  CRITICAL_SECTION CriticalSection;
  HANDLE* Threads;
  p4_worker* Workers;
  usize Length;
  usize Active;
  HANDLE WorkDone;
  HANDLE WaitingForWork;
  void* User;
  p4_function* Function;
  u32 Stop;
};

DWORD WINAPI
P4ThreadProc(void* User)
{
  p4_worker* Worker = User;
  p4* Parent = Worker->Parent;

  wchar_t Buffer[0x100];
  swprintf(Buffer, 0x100, L"ParallelForThread_%zu", Worker->Index + 1);
  Buffer[0xFF] = 0;
  SetThreadDescription(GetCurrentThread(), Buffer);

  while (1)
  {
    WaitForSingleObject(Parent->WaitingForWork, INFINITE);
    EnterCriticalSection(&Parent->CriticalSection);
    u32 Stop = Parent->Stop;
    LeaveCriticalSection(&Parent->CriticalSection);
    if (Stop) break;

    for (usize i = Worker->Start; i < Worker->End; i++)
    {
      Parent->Function(i, Parent->User);
    };
    
    EnterCriticalSection(&Parent->CriticalSection);
    AppAssert(Parent->Active, "Something went wrong"); 
    Parent->Active--;
    if (Parent->Active == 0)
    {
      ResetEvent(Parent->WaitingForWork);
      SetEvent(Parent->WorkDone);
    };
    LeaveCriticalSection(&Parent->CriticalSection);
    WaitForSingleObject(Parent->WorkDone, INFINITE);
  };
  return 0;
};

p4*
P4Make(usize Threads)
{
  if (!Threads) Threads = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);

  usize BlockSize = sizeof(p4) + (sizeof(p4_worker) + sizeof(HANDLE)) * Threads;

  p4* P4 = (p4*)malloc(BlockSize);


  if (P4)
  {
    memset(P4, 0, sizeof(*P4));
    P4->Threads = (HANDLE*)(P4 + 1);
    P4->Workers = (p4_worker*)(P4->Threads + Threads);
    P4->Length = Threads;
    P4->WaitingForWork = CreateEventA(NULL, TRUE, FALSE, NULL);
    P4->WorkDone = CreateEventA(NULL, TRUE, TRUE, NULL);
    InitializeCriticalSection(&P4->CriticalSection);

    for (usize i = 0; i < Threads; i++)
    {
      p4_worker* Worker = P4->Workers + i;
      Worker->Index = i;
      Worker->Start = Worker->End = 0;
      Worker->Parent = P4;
      P4->Threads[i] = CreateThread(NULL, 0, P4ThreadProc, Worker, 0, 0);
    };
  };
  return P4;
};

void
P4Take(p4* P4)
{
  if (P4)
  {
    WaitForSingleObject(P4->WorkDone, INFINITE);
    EnterCriticalSection(&P4->CriticalSection);
    P4->Active = P4->Length;
    P4->Stop = 1;
    SetEvent(P4->WaitingForWork);
    LeaveCriticalSection(&P4->CriticalSection);
    WaitForMultipleObjects(P4->Length, P4->Threads, TRUE, INFINITE);

    for (usize i = 0; i < P4->Length; i++) CloseHandle(P4->Threads[i]);
    CloseHandle(P4->WaitingForWork);
    CloseHandle(P4->WorkDone);
    DeleteCriticalSection(&P4->CriticalSection);
    free(P4);
  };
};

void
ParallelFor(p4* P4, usize Count, p4_function* Function, void* User)
{
  if (P4 && Function && Count)
  {
    WaitForSingleObject(P4->WorkDone, INFINITE);
    EnterCriticalSection(&P4->CriticalSection);
    
    usize ChunkSize = (Count + P4->Length - 1) / P4->Length;
    for (usize i = 0; i < P4->Length; i++)
    {
      p4_worker* Worker = P4->Workers + i;
      usize Start = ChunkSize * i;
      usize End = ChunkSize * (i + 1);
      Worker->Start = Start < Count ? Start : Count;
      Worker->End = End < Count ? End : Count;
    };
    P4->Function = Function;
    P4->User = User;
    P4->Active = P4->Length;
    
    ResetEvent(P4->WorkDone);
    SetEvent(P4->WaitingForWork);
    LeaveCriticalSection(&P4->CriticalSection);

    WaitForSingleObject(P4->WorkDone, INFINITE);
  };
};
