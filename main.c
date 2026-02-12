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
