#include <Windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include "deps/stb_image.h"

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
  Wc.hIcon = LoadIconA(ModuleHandle, MAKEINTRESOURCEA(101));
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

#define PARALLEL_FOR_PROC(Name) \
void Name(usize i, void* User)

struct p4
{
  CRITICAL_SECTION CriticalSection;
  HANDLE* Threads;
  p4_worker* Workers;
  HANDLE* Waiting;
  HANDLE* Done;
  usize Length;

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
    WaitForSingleObject(Parent->Waiting[Worker->Index], INFINITE);
    EnterCriticalSection(&Parent->CriticalSection);
    u32 Stop = Parent->Stop;
    LeaveCriticalSection(&Parent->CriticalSection);
    if (Stop) break;

    for (usize i = Worker->Start; i < Worker->End; i++)
    {
      Parent->Function(i, Parent->User);
    };

    SetEvent(Parent->Done[Worker->Index]);
  };
  return 0;
};

p4*
P4Make(usize Threads)
{
  if (!Threads) Threads = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);

  usize BlockSize = sizeof(p4) + (sizeof(p4_worker) + sizeof(HANDLE) * 3) * Threads;

  p4* P4 = (p4*)malloc(BlockSize);


  if (P4)
  {
    memset(P4, 0, sizeof(*P4));
    P4->Threads = (HANDLE*)(P4 + 1);
    P4->Waiting = (HANDLE*)(P4->Threads + Threads);
    P4->Done = (HANDLE*)(P4->Waiting + Threads);
    P4->Workers = (p4_worker*)(P4->Done + Threads);
    P4->Length = Threads;
    InitializeCriticalSection(&P4->CriticalSection);

    for (usize i = 0; i < Threads; i++)
    {
      p4_worker* Worker = P4->Workers + i;
      P4->Waiting[i] = CreateEventA(0, FALSE, FALSE, 0);
      P4->Done[i] = CreateEventA(0, FALSE, FALSE, 0);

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
    EnterCriticalSection(&P4->CriticalSection);
    P4->Stop = 1;
    for (usize i = 0; i < P4->Length; i++)
    {
      SetEvent(P4->Waiting[i]);
    };    
    LeaveCriticalSection(&P4->CriticalSection);
    WaitForMultipleObjects(P4->Length, P4->Threads, TRUE, INFINITE);

    for (usize i = 0; i < P4->Length; i++) 
    {
      CloseHandle(P4->Threads[i]);
      CloseHandle(P4->Waiting[i]);
      CloseHandle(P4->Done[i]);
    };
    
    DeleteCriticalSection(&P4->CriticalSection);
    free(P4);
  };
};


void
ParallelFor(p4* P4, usize Count, p4_function* Function, void* User)
{
  if (P4 && Function && Count)
  {
    EnterCriticalSection(&P4->CriticalSection);
    
    usize ChunkSize = (Count + P4->Length - 1) / P4->Length;
    for (usize i = 0; i < P4->Length; i++)
    {
      p4_worker* Worker = P4->Workers + i;
      usize Start = ChunkSize * i;
      usize End = ChunkSize * (i + 1);
      Worker->Start = Start < Count ? Start : Count;
      Worker->End = End < Count ? End : Count;
      SetEvent(P4->Waiting[i]);
    };
    P4->Function = Function;
    P4->User = User;
    LeaveCriticalSection(&P4->CriticalSection);

    WaitForMultipleObjects(P4->Length, P4->Done, TRUE, INFINITE);
  };
};


typedef struct color color;
struct color
{
  u8 r, g, b, a;
};

#define rgba(r, g, b, a) ((color){(r), (g), (b), (a) * 255})
#define rgb(r, g, b) rgba(r, g, b, 1)

inline color
ColorUnpack(u32 c)
{
  color cc = {
    ((u8)(c >> 16)),
    ((u8)(c >> 8 )),
    ((u8)(c >> 0)),
    ((u8)(c >> 24)),
  };
  return cc;
};

inline u32
ColorPack(color c)
{
  return (
    ((u32)(u8)(c.r) << 16) |
    ((u32)(u8)(c.g) << 8 ) |
    ((u32)(u8)(c.b) << 0)  |
    ((u32)(u8)(c.a) << 24) 
  );
};

inline color
ColorBlend(color a, color b, float t)
{
  color c = 
  {
    (u8)((float)a.r + (float)(b.r - a.r) * t),
    (u8)((float)a.g + (float)(b.g - a.g) * t),
    (u8)((float)a.b + (float)(b.b - a.b) * t),
    (u8)((float)a.a + (float)(b.a - a.a) * t),
  };
  return c;
};

inline color
ColorTint(color a, color b)
{
  color c = 
  {
    (u8)((float)a.r * (float)b.r / 255.f),
    (u8)((float)a.g * (float)b.g / 255.f),
    (u8)((float)a.b * (float)b.b / 255.f),
    (u8)((float)a.a * (float)b.a / 255.f),
  };
  return c;
};

typedef struct image_sample image_sample;
struct image_sample
{
  color Color;
  float x, y; // 0-1 position
};

typedef struct image_kernel image_kernel;
struct image_kernel
{
  image_sample* Value;
  u32 Columns, Rows;
};

inline i32
Mini32(i32 x, i32 y)
{
  return x < y ? x : y;
};

inline i32
Maxi32(i32 x, i32 y)
{
  return y < x ? x : y;
};

inline i32
Clampi32(i32 v, i32 x, i32 y)
{
  return v < x ? x : y < v ? y : v;
};

image_kernel
ImageKernelMake(u32 Columns, u32 Rows)
{
  image_kernel Kernel = {0};
  Kernel.Value = (image_sample*)malloc(sizeof(image_sample) * Columns * Rows);
  
  if (Kernel.Value)
  {
    Kernel.Columns = Columns;
    Kernel.Rows = Rows;
  };
  return Kernel;
};

void
ImageKernelTake(image_kernel Kernel)
{
  if (Kernel.Value) free(Kernel.Value);
};

typedef struct image image;
struct image
{
  u32* Pixels;
  i32 Width, Height;
};

image
ImageMake(i32 Width, i32 Height)
{
  image Image = {0};
  Image.Pixels = (u32*)malloc(sizeof(u32) * Width * Height);
  if (Image.Pixels)
  {
    Image.Width = Width;
    Image.Height = Height;
  };
  return Image;
};

void
ImageTake(image Image)
{
  if (Image.Pixels) free(Image.Pixels);
};

void
SampleImageSync(image Image, image_kernel Kernel)
{
  if (Kernel.Value && Image.Pixels)
  {
    i32 TileWidth = Image.Width / Kernel.Columns;
    i32 TileHeight = Image.Height / Kernel.Rows;
    usize NumberOfSamples = Kernel.Columns * Kernel.Rows;
    
    for (usize i = 0; i < NumberOfSamples; i++)
    {
      u32 c = i % Kernel.Columns;
      u32 r = i / Kernel.Columns;
      
      i32 x = Clampi32(c * TileWidth + TileWidth / 2, 0, Image.Width - 1);
      i32 y = Clampi32(r * TileHeight + TileHeight / 2, 0, Image.Height - 1);
      
      image_sample* Sample = Kernel.Value + i;
      Sample->Color = ColorUnpack(Image.Pixels[x + y * Image.Width]);
      Sample->x = (float)x / (float)Image.Width;
      Sample->y = (float)y / (float)Image.Height;
    };
  };
};

typedef struct _sample_image_args _sample_image_args;
struct _sample_image_args
{
  image_kernel Kernel;
  image Image;
};

PARALLEL_FOR_PROC(_SampleImageProc)
{
  _sample_image_args* Args = User;
  image_kernel Kernel = Args->Kernel;
  image Image = Args->Image;
  
  u32 c = i % Kernel.Columns;
  u32 r = i / Kernel.Columns;
  i32 TileWidth = Image.Width / Kernel.Columns;
  i32 TileHeight = Image.Height / Kernel.Rows;
  
  i32 x = Clampi32(c * TileWidth + TileWidth / 2, 0, Image.Width - 1);
  i32 y = Clampi32(r * TileHeight + TileHeight / 2, 0, Image.Height - 1);
  
  image_sample* Sample = Kernel.Value + i;
  Sample->Color = ColorUnpack(Image.Pixels[x + y * Image.Width]);
  Sample->x = (float)x / (float)Image.Width;
  Sample->y = (float)y / (float)Image.Height;
};

void
SamplesFromImageParallel(p4* P4, image Image, image_kernel Kernel)
{
  if (P4 && Kernel.Value && Image.Pixels)
  {
    usize NumberOfSamples = Kernel.Columns * Kernel.Rows;
    _sample_image_args Args = 
    {
      .Image = Image,
      .Kernel = Kernel
    };
    ParallelFor(P4, NumberOfSamples, _SampleImageProc, &Args);
  };
};

void
ImageFromKernelSync(image Image, image_kernel Kernel)
{
  if (Kernel.Value && Image.Pixels)
  {
    i32 TileWidth = Image.Width / Kernel.Columns;
    i32 TileHeight = Image.Height / Kernel.Rows;
    const i32 SampleRadius = 3;
    
    for (i32 y = 0; y < Image.Height; y++)
    {
      for (i32 x = 0; x < Image.Width; x++)
      {
        float or = 0, og = 0, ob = 0, oa = 0;
        float w = 0;
        
        i32 LocalCol = x / TileWidth;
        i32 LocalRow = y / TileHeight;
        
        i32 Left = Clampi32(LocalCol - SampleRadius, 0, Kernel.Columns);
        i32 Right = Clampi32(LocalCol + SampleRadius + 1, 0, Kernel.Columns);
        i32 Top = Clampi32(LocalRow - SampleRadius, 0, Kernel.Rows);
        i32 Bottom = Clampi32(LocalRow + SampleRadius + 1, 0, Kernel.Rows);
        
        for (i32 r = Top; r < Bottom; r++)
        {
          for (i32 c = Left; c < Right; c++)
          {
            image_sample* Sample = Kernel.Value + (c + r * Kernel.Columns);
            float sx = Sample->x * Image.Width;
            float sy = Sample->y * Image.Height;
            float dx = (sx - x) / (float)TileWidth;
            float dy = (sy - y) / (float)TileHeight;
            float k = expf(-(dx * dx + dy * dy));
            
            or += ((float)Sample->Color.r / 255.f * k);
            og += ((float)Sample->Color.g / 255.f * k);
            ob += ((float)Sample->Color.b / 255.f * k);
            oa += ((float)Sample->Color.a / 255.f * k);
            w += k;
          };
        };
        
        or /= w;
        og /= w;
        ob /= w;
        oa /= w;
        color Out = {(u8)(or * 255.f), (u8)(og * 255.f), (u8)(ob * 255.f), (u8)(ob * 255.f)};
        
        Image.Pixels[x + y * Image.Width] = ColorPack(Out);
      };
    };
  };
};

typedef struct _image_from_kernel_args _image_from_kernel_args;
struct _image_from_kernel_args
{
  image Image;
  image_kernel Kernel;
  i32 Radius;
};

PARALLEL_FOR_PROC(_ImageFromKernelProc)
{
  _image_from_kernel_args* Args = User;
  image Image = Args->Image;
  image_kernel Kernel = Args->Kernel;
  i32 SampleRadius = Args->Radius;

  i32 x = i % Image.Width;
  i32 y = i / Image.Width;
  i32 TileWidth = Image.Width / Kernel.Columns;
  i32 TileHeight = Image.Height / Kernel.Rows;
  
  float or = 0, og = 0, ob = 0, oa = 0;
  float w = 0;
  
  i32 LocalCol = x / TileWidth;
  i32 LocalRow = y / TileHeight;
  
  i32 Left = Clampi32(LocalCol - SampleRadius, 0, Kernel.Columns);
  i32 Right = Clampi32(LocalCol + SampleRadius + 1, 0, Kernel.Columns);
  i32 Top = Clampi32(LocalRow - SampleRadius, 0, Kernel.Rows);
  i32 Bottom = Clampi32(LocalRow + SampleRadius + 1, 0, Kernel.Rows);
  
  for (i32 r = Top; r < Bottom; r++)
  {
    for (i32 c = Left; c < Right; c++)
    {
      image_sample* Sample = Kernel.Value + (c + r * Kernel.Columns);
      float sx = Sample->x * Image.Width;
      float sy = Sample->y * Image.Height;
      float dx = (sx - x) / (float)TileWidth;
      float dy = (sy - y) / (float)TileHeight;
      float k = expf(-(dx * dx + dy * dy));
      
      or += ((float)Sample->Color.r / 255.f * k);
      og += ((float)Sample->Color.g / 255.f * k);
      ob += ((float)Sample->Color.b / 255.f * k);
      oa += ((float)Sample->Color.a / 255.f * k);
      w += k;
    };
  };
  
  or /= w;
  og /= w;
  ob /= w;
  oa /= w;
  u8 r = (u8)(or * 255), g = (u8)(og * 255), b = (u8)(ob * 255), a = (u8)(oa * 255);
  color Out = {r, g, b, a};
  
  Image.Pixels[i] = ColorPack(Out);
};

void
ImageFromKernelParallel(p4* P4, image Image, image_kernel Kernel)
{
  if (P4 && Image.Pixels && Kernel.Value)
  {
    const i32 SampleRadius = 2; // Could be an argument
    _image_from_kernel_args Args = 
    {
      .Image = Image,
      .Kernel = Kernel,
      .Radius = SampleRadius
    };
    ParallelFor(P4, Image.Width * Image.Height, _ImageFromKernelProc, &Args);
  };
};

void
ImageBlendSync(image A, image B, image C, float t)
{
  if (A.Pixels && B.Pixels && C.Pixels)
  {
    for (i32 y = 0; y < C.Height; y++)
    {
      for (i32 x = 0; x < C.Width; x++)
      {
        i32 xa = Clampi32(x, 0, A.Width - 1);
        i32 ya = Clampi32(y, 0, A.Height - 1);
        i32 xb = Clampi32(x, 0, B.Width - 1);
        i32 yb = Clampi32(y, 0, B.Height - 1);
        color ca = ColorUnpack(A.Pixels[xa + ya * A.Width]);
        color cb = ColorUnpack(B.Pixels[xb + yb * B.Height]);
        C.Pixels[x + y * C.Width] = ColorPack(ColorBlend(ca, cb, t));
      };
    };
  };
};

typedef struct _image_blend_args _image_blend_args;
struct _image_blend_args
{
  image A, B, C;
  float t;
};

PARALLEL_FOR_PROC(_ImageBlendProc)
{
  _image_blend_args* Args = User;
  image A = Args->A, B = Args->B, C = Args->C;
  float t = Args->t;

  i32 x = i % C.Width;
  i32 y = i / C.Width;

  i32 xa = Clampi32(x, 0, A.Width - 1);
  i32 ya = Clampi32(y, 0, A.Height - 1);
  i32 xb = Clampi32(x, 0, B.Width - 1);
  i32 yb = Clampi32(y, 0, B.Height - 1);
  color ca = ColorUnpack(A.Pixels[xa + ya * A.Width]);
  color cb = ColorUnpack(B.Pixels[xb + yb * B.Height]);
  C.Pixels[i] = ColorPack(ColorBlend(ca, cb, t));
};

void
ImageBlendParallel(p4* P4, image A, image B, image C, float t)
{ 
  if (P4 && A.Pixels && B.Pixels && C.Pixels)
  {
    _image_blend_args Args =
    {
      .A = A, .B = B,
      .C = C, .t = t
    };
    ParallelFor(P4, C.Width * C.Height, _ImageBlendProc, &Args);
  };
};

void
ImageBlendSrcOverSync(image A, image B, image C)
{
  if (A.Pixels && B.Pixels && C.Pixels)
  {
    for (i32 y = 0; y < C.Height; y++)
    {
      for (i32 x = 0; x < C.Width; x++)
      {
        i32 xa = Clampi32(x, 0, A.Width - 1);
        i32 ya = Clampi32(y, 0, A.Height - 1);
        i32 xb = Clampi32(x, 0, B.Width - 1);
        i32 yb = Clampi32(y, 0, B.Height - 1);
        color ca = ColorUnpack(A.Pixels[xa + ya * A.Width]);
        color cb = ColorUnpack(B.Pixels[xb + yb * B.Height]);
        float t = (float)cb.a / 255.f;
        C.Pixels[x + y * C.Width] = ColorPack(ColorBlend(ca, cb, t));
      };
    };
  };
};


PARALLEL_FOR_PROC(_ImageBlendSrcOverProc)
{
  _image_blend_args* Args = User;
  image A = Args->A, B = Args->B, C = Args->C;

  i32 x = i % C.Width;
  i32 y = i / C.Width;

  i32 xa = Clampi32(x, 0, A.Width - 1);
  i32 ya = Clampi32(y, 0, A.Height - 1);
  i32 xb = Clampi32(x, 0, B.Width - 1);
  i32 yb = Clampi32(y, 0, B.Height - 1);
  color ca = ColorUnpack(A.Pixels[xa + ya * A.Width]);
  color cb = ColorUnpack(B.Pixels[xb + yb * B.Height]);
  float t = (float)cb.a / 255.f;
  C.Pixels[i] = ColorPack(ColorBlend(ca, cb, t));
};

void
ImageBlendSrcOverParallel(p4* P4, image A, image B, image C)
{ 
  if (P4 && A.Pixels && B.Pixels && C.Pixels)
  {
    _image_blend_args Args =
    {
      .A = A, .B = B,
      .C = C,
    };
    ParallelFor(P4, C.Width * C.Height, _ImageBlendSrcOverProc, &Args);
  };
};

image
AppLoadDesktopWallpaper(void)
{
  WCHAR Path[MAX_PATH];
  SystemParametersInfoW(SPI_GETDESKWALLPAPER, MAX_PATH, Path, 0);
  Path[MAX_PATH-1] = 0;

  FILE* File = _wfopen(Path, L"rb");
  image Image = {0};

  if (File)
  {
    int Width, Height, Channels;
    Image.Pixels = (u32*)stbi_load_from_file(File, &Width, &Height, &Channels, 4);
    fclose(File);

    if (Image.Pixels)
    {
      Image.Width = Width;
      Image.Height = Height;
      usize Cap = Width * Height;
      for (usize i = 0; i < Cap; i++)
      {
        u32 c = Image.Pixels[i];
        Image.Pixels[i] = ( // convert to argb from abgr
          ((u32)(u8)(c >> 0) << 16) |
          ((u32)(u8)(c >> 8) << 8) |
          ((u32)(u8)(c >> 16) << 0) |
          ((u32)(u8)(c >> 24) << 24)
        );
      };
    };
  };
  return Image;
};

typedef struct paint_buffer paint_buffer;
struct paint_buffer
{
  HBITMAP Bitmap;
  image Image;
};

paint_buffer
PaintBufferMake(HDC Hdc, i32 Width, i32 Height)
{
  BITMAPINFO Bmi = {0};
  Bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  Bmi.bmiHeader.biWidth = Width;
  Bmi.bmiHeader.biHeight = -Height;
  Bmi.bmiHeader.biPlanes = 1;
  Bmi.bmiHeader.biBitCount = 32;
  Bmi.bmiHeader.biCompression = BI_RGB;
  paint_buffer Buffer = {0};
  Buffer.Bitmap =  CreateDIBSection(Hdc, &Bmi, DIB_RGB_COLORS, (void**)&Buffer.Image.Pixels, NULL, 0);

  if (Buffer.Image.Pixels)
  {
    Buffer.Image.Width = Width;
    Buffer.Image.Height = Height;
  };
  return Buffer;
};

void
PaintBufferTake(paint_buffer Buffer)
{
  if (Buffer.Image.Pixels)
  {
    DeleteBitmap(Buffer.Bitmap);
  };
};

typedef struct paint paint;
struct paint
{
  HDC Hdc;
  paint_buffer Content; // Normal stuff could be renderered here with gdi e.g. text
  paint_buffer Output; // Apply the effect by blending the content src with the texture
  // If we move the window, we don't have to re-draw the content, we just have to re-blend the 
  // content with the blur-esque image
  p4* P4; // To speed up the parts we can
};

paint
PaintMake(HWND Hwnd)
{
  HDC WindowDC = GetDC(Hwnd);
  HDC Hdc = CreateCompatibleDC(WindowDC);
  ReleaseDC(Hwnd, WindowDC);

  RECT Client;
  GetClientRect(Hwnd, &Client);
  i32 Width = Client.right, Height = Client.bottom;

  paint Paint = {0};
  Paint.Content = PaintBufferMake(Hdc, Width, Height);
  Paint.Output = PaintBufferMake(Hdc, Width, Height);
  Paint.P4 = P4Make(0);
  Paint.Hdc = Hdc;

  return Paint;
};

void
PaintTake(paint Paint)
{
  PaintBufferTake(Paint.Content);
  PaintBufferTake(Paint.Output);
  if (Paint.Hdc) DeleteDC(Paint.Hdc);
};

void
PaintResize(paint* Paint, i32 Width, i32 Height)
{
  Width = max(Width, 0), Height = max(Height, 0);

  if (Paint && (Paint->Output.Image.Width != Width || Paint->Output.Image.Height != Height))
  {
    PaintBufferTake(Paint->Content);
    PaintBufferTake(Paint->Output);
    Paint->Content = PaintBufferMake(Paint->Hdc, Width, Height);
    Paint->Output = PaintBufferMake(Paint->Hdc, Width, Height);
  };
};

typedef struct _image_clear_args _image_clear_args;
struct _image_clear_args
{
  image Image;
  color Color;
};

PARALLEL_FOR_PROC(_ImageClearProc)
{
  _image_clear_args* Args = User;

  Args->Image.Pixels[i] = ColorPack(Args->Color);
};

void
ImageClearParallel(p4* P4, image Image, color Color)
{
  if (P4 && Image.Pixels)
  {
    _image_clear_args Args =
    {
      .Image = Image,
      .Color = Color
    };
    ParallelFor(P4, Image.Width * Image.Height, _ImageClearProc, &Args);
  };
};

void
PaintClear(paint Paint, color Color)
{
  ImageClearParallel(Paint.P4, Paint.Content.Image, Color);
};

typedef struct _paint_solid_rect_args _paint_solid_rect_args;
struct _paint_solid_rect_args
{
  image Image;
  i32 x, y, Width;
  color Color;
};

PARALLEL_FOR_PROC(_PaintSolidRectProc)
{
  _paint_solid_rect_args* Args = User;
  image Image = Args->Image;
  i32 x = Args->x + i % Args->Width;
  i32 y = Args->y + i / Args->Width;
  usize n = x + y * Image.Width;
  color In = Args->Color;
  Image.Pixels[n] = ColorPack(ColorBlend(ColorUnpack(Image.Pixels[n]), In, (float)In.a / 255.f));
};

void
PaintSolidRect(paint Paint, i32 x, i32 y, i32 Width, i32 Height, color Color)
{
  if (Paint.P4 && Paint.Content.Image.Pixels)
  {
    i32 Left = Clampi32(x, 0, Paint.Content.Image.Width);
    i32 Right = Clampi32(x + Width, 0, Paint.Content.Image.Width);
    i32 Top = Clampi32(y, 0, Paint.Content.Image.Height);
    i32 Bottom = Clampi32(y + Height, 0, Paint.Content.Image.Height);
    i32 Width = Maxi32(0, Right - Left), Height = Maxi32(0, Bottom - Top);

    _paint_solid_rect_args Args =
    {
      .Image = Paint.Content.Image,
      .x = Left, .y = Top, 
      .Width = Width,
      .Color = Color
    };

    ParallelFor(Paint.P4, Width * Height, _PaintSolidRectProc, &Args);
  };
};

void
PaintExampleContent(paint Paint)
{
  for (usize i = 0; i < 10; i++)
  {
    const i32 Height = 50, Gap = 10;
    i32 dy = (Height + Gap) * i;
    u8 g = 255 - i * 15;
    color Fill = {44, 44, 44, g};
    PaintSolidRect(Paint, 10, 10 + dy, 300, Height, Fill);
  };
};

typedef struct _image_composite_args _image_composite_args;
struct _image_composite_args
{
  paint Paint;
  image Image;
  i32 OffsetX, OffsetY;
};

PARALLEL_FOR_PROC(_PaintCompositeProc)
{
  _image_composite_args* Args = User;
  paint Paint = Args->Paint;
  image Image = Args->Image;
  i32 OffsetX = Args->OffsetX, OffsetY = Args->OffsetY;

  i32 x = i % Paint.Output.Image.Width;
  i32 y = i / Paint.Output.Image.Width;
  i32 sx = Clampi32(x + OffsetX, 0, Image.Width - 1);
  i32 sy = Clampi32(y + OffsetY, 0, Image.Height - 1);

  color cc = ColorUnpack(Paint.Content.Image.Pixels[i]);
  color tc = ColorUnpack(Image.Pixels[sx + sy * Image.Width]);
  Paint.Output.Image.Pixels[i] = ColorPack(ColorBlend(tc, cc, (float)cc.a / 255.f));
};

typedef struct _image_composite_fallback_args _image_composite_fallback_args;
struct _image_composite_fallback_args
{
  paint Paint;
  color Fallback;
};

PARALLEL_FOR_PROC(_PaintCompositeFallbackProc)
{
  _image_composite_fallback_args* Args = User;
  paint Paint = Args->Paint;
  color Fallback = Args->Fallback;
  color cc = ColorUnpack(Paint.Content.Image.Pixels[i]);
  Paint.Output.Image.Pixels[i] = ColorPack(ColorBlend(Fallback, cc, (float)cc.a / 255.f));
};

void
PaintComposite(paint Paint, i32 OffsetX, i32 OffsetY, image Image, color Fallback)
{
  if (Image.Pixels)
  {
    _image_composite_args Args = 
    {
      .Paint = Paint,
      .Image = Image,
      .OffsetX = OffsetX,
      .OffsetY = OffsetY,
    };
    ParallelFor(Paint.P4, Paint.Output.Image.Width * Paint.Output.Image.Height, _PaintCompositeProc, &Args);
  } else
  {
    _image_composite_fallback_args Args =
    {
      .Paint = Paint,
      .Fallback = Fallback
    };
    ParallelFor(Paint.P4, Paint.Output.Image.Width * Paint.Output.Image.Height, _PaintCompositeFallbackProc, &Args);
  };
};

void
PaintPresent(paint Paint, HDC Hdc)
{
  SelectBitmap(Paint.Hdc, Paint.Output.Bitmap);
  BitBlt(Hdc, 0, 0, Paint.Output.Image.Width, Paint.Output.Image.Height, Paint.Hdc, 0, 0, SRCCOPY),
  SelectBitmap(Paint.Hdc, NULL);
};


typedef void
async_function(void* User);

#define ASYNC_DEF(Name) \
void Name(void* User)

typedef struct async_runner async_runner;
struct async_runner
{
  CRITICAL_SECTION CriticalSection;
  HANDLE WaitForWork;
  HANDLE WorkDone;
  HANDLE Thread;
  async_function* Function;
  void* User;

  HWND Window;
  WPARAM Wparam;
  UINT Message;
  u32 Stop;
};

static DWORD CALLBACK
AsyncRunnerThreadProc(void* User)
{
  async_runner* Runner = User;

  while (1)
  {
    WaitForSingleObject(Runner->WaitForWork, INFINITE);
    EnterCriticalSection(&Runner->CriticalSection);
    u32 Stop = Runner->Stop;
    LeaveCriticalSection(&Runner->CriticalSection);
    if (Stop) break;

    Runner->Function(Runner->User);
    SetEvent(Runner->WorkDone);
    ResetEvent(Runner->WaitForWork);

    EnterCriticalSection(&Runner->CriticalSection);
    if (Runner->Message)  PostMessageW(Runner->Window, Runner->Message, Runner->Wparam, (LPARAM)Runner);
    LeaveCriticalSection(&Runner->CriticalSection);
  };
  return 0;
};

async_runner*
AsyncRunnerMake(void)
{
  async_runner* Runner = calloc(1, sizeof(*Runner));

  if (Runner)
  {
    Runner->WaitForWork = CreateEventA(0, TRUE, FALSE, 0);
    Runner->WorkDone = CreateEventA(0, FALSE, TRUE, 0);
    InitializeCriticalSection(&Runner->CriticalSection);
    Runner->Thread = CreateThread(0, 0, AsyncRunnerThreadProc, Runner, 0, 0);
  };
  return Runner;
};

void
AsyncRunnerTake(async_runner* Runner)
{
  if (Runner)
  {
    WaitForSingleObject(Runner->WorkDone, INFINITE);
    EnterCriticalSection(&Runner->CriticalSection);
    Runner->Stop = 1;
    SetEvent(Runner->WaitForWork);
    LeaveCriticalSection(&Runner->CriticalSection);
    WaitForSingleObject(Runner->Thread, INFINITE);
    CloseHandle(Runner->Thread);
    CloseHandle(Runner->WaitForWork);
    CloseHandle(Runner->WorkDone);
    DeleteCriticalSection(&Runner->CriticalSection);
    free(Runner);
  };
};

u32
AsyncRunnerIsRunning(async_runner* Runner)
{
  u32 Running = 0;
  if (Runner)
  {
    Running = WaitForSingleObject(Runner->WaitForWork, 0) == WAIT_OBJECT_0;
  };
  return Running;
};

void
AsyncRunnerAwait(async_runner* Runner)
{
  if (AsyncRunnerIsRunning(Runner))
  {
    WaitForSingleObject(Runner->WorkDone, INFINITE);
    ResetEvent(Runner->WorkDone);
  };
};

void
AsyncRunnerRun(async_runner* Runner, async_function* Function, void* User)
{
  if (Runner)
  {
    WaitForSingleObject(Runner->WorkDone, INFINITE);
    ResetEvent(Runner->WorkDone);
    EnterCriticalSection(&Runner->CriticalSection);
    Runner->Function = Function;
    Runner->User = User;
    SetEvent(Runner->WaitForWork);
    LeaveCriticalSection(&Runner->CriticalSection);
  };
};

void
AsyncRunnerBindWindow(async_runner* Runner, HWND Hwnd, UINT Message, WPARAM Wparam)
{
  if (Runner)
  {
    EnterCriticalSection(&Runner->CriticalSection);
    Runner->Message = Message;
    Runner->Wparam = Wparam;
    Runner->Window = Hwnd;
    LeaveCriticalSection(&Runner->CriticalSection);
  };
};

typedef struct wallpaper_manager wallpaper_manager;
struct wallpaper_manager
{
  wallpaper_watcher* Watcher;
  async_runner* Loader;
  p4* P4;
  image Image;
  image_kernel Kernel;
  image PendingImage;
  image_kernel PendingKernel;
  u32 PendingAll;
};

ASYNC_DEF(_WallpaperManagerReloadAll)
{
  wallpaper_manager* Manager = User;
  image DesktopWallpaper = AppLoadDesktopWallpaper();
  image_kernel Kernel = ImageKernelMake(10, 10);
  SamplesFromImageParallel(Manager->P4, DesktopWallpaper, Kernel);
  ImageTake(DesktopWallpaper);

  RECT WorkArea = {0};
  
  SystemParametersInfoW(SPI_GETWORKAREA, 0, &WorkArea, 0);
  i32 Width = WorkArea.right - WorkArea.left;
  i32 Height = WorkArea.bottom - WorkArea.top;

  image Image = ImageMake(Width, Height);

  ImageFromKernelParallel(Manager->P4, Image, Kernel);
  Manager->PendingImage = Image;
  Manager->PendingKernel = Kernel;
};

ASYNC_DEF(_WallpaperManagerResizeImage)
{
  wallpaper_manager* Manager = User;
  image DesktopWallpaper = AppLoadDesktopWallpaper();
  image_kernel Kernel = Manager->Kernel;

  RECT WorkArea = {0};
  
  SystemParametersInfoW(SPI_GETWORKAREA, 0, &WorkArea, 0);
  i32 Width = WorkArea.right - WorkArea.left;
  i32 Height = WorkArea.bottom - WorkArea.top;

  image Image = ImageMake(Width, Height);

  ImageFromKernelParallel(Manager->P4, Image, Kernel);
  Manager->PendingImage = Image;
};

void
WallpaperManagerReloadAll(wallpaper_manager* Manager)
{
  if (Manager && !AsyncRunnerIsRunning(Manager->Loader))
  {
    Manager->PendingAll = 1;
    AsyncRunnerRun(Manager->Loader, _WallpaperManagerReloadAll, Manager);
  };
};

void
WallpaperManagerResizeImage(wallpaper_manager* Manager)
{
  if (Manager && !AsyncRunnerIsRunning(Manager->Loader))
  {
    Manager->PendingAll = 0;
    AsyncRunnerRun(Manager->Loader, _WallpaperManagerResizeImage, Manager);
  };
};

void
WallpapeManagerOnFinish(wallpaper_manager* Manager)
{
  if (Manager)
  {
    ImageTake(Manager->Image);
    Manager->Image = Manager->PendingImage;
    Manager->PendingImage = (image){0};

    if (Manager->PendingAll)
    {
      ImageKernelTake(Manager->Kernel);
      Manager->Kernel = Manager->PendingKernel;
      Manager->PendingKernel = (image_kernel){0};
    };
  };
};

wallpaper_manager
WallpaperManagerMake(HWND Hwnd)
{
  wallpaper_manager Manager = {0};
  Manager.Loader = AsyncRunnerMake();
  Manager.Watcher = WallpaperWatcherMake(Hwnd, 500);
  Manager.P4 = P4Make(0);
  AsyncRunnerBindWindow(Manager.Loader, Hwnd, WM_EFFECT_LOADED, 0);
  return Manager;
};

void
WallpaperManagerTake(wallpaper_manager Manager)
{
  AsyncRunnerTake(Manager.Loader);
  WallpaperWatcherTake(Manager.Watcher);
  P4Take(Manager.P4);
  ImageTake(Manager.Image);
  ImageTake(Manager.PendingImage);
  ImageKernelTake(Manager.Kernel);
  ImageKernelTake(Manager.PendingKernel);
};


struct app
{
  HWND Hwnd;
  wallpaper_manager WallpaperManager;
  paint Paint;
};

POINT
WindowGetOffset(HWND Hwnd)
{
  POINT TopLeft = {0};
  ClientToScreen(Hwnd, &TopLeft);
  RECT WorkArea = {0};
  SystemParametersInfoW(SPI_GETWORKAREA, 0, &WorkArea, 0);

  POINT Offset = {TopLeft.x - WorkArea.left, TopLeft.y - WorkArea.top};
  return Offset;
};


app*
AppMake(HWND Hwnd)
{
  app* App = calloc(1, sizeof(*App));
  if (App)
  {
    App->Hwnd = Hwnd;
    App->WallpaperManager = WallpaperManagerMake(Hwnd);
    App->Paint = PaintMake(Hwnd);
    WallpaperManagerReloadAll(&App->WallpaperManager);
  };
  return App;
};

void
AppTake(app* App)
{
  if (App)
  {
    WallpaperManagerTake(App->WallpaperManager);
    PaintTake(App->Paint);
    free(App);
    PostQuitMessage(0);
  };
};

void
AppOnMoved(app* App)
{
  if (App)
  {
    InvalidateRect(App->Hwnd, 0, 0);
  };
};

void
AppOnResize(app* App, i32 Width, i32 Height)
{
  if (App)
  {
    PaintResize(&App->Paint, Width, Height);
    InvalidateRect(App->Hwnd, 0, 0);
  };
};

void
AppOnPaint(app* App, HDC Hdc)
{
  if (!App) return;
  
  POINT Offset = WindowGetOffset(App->Hwnd);
  PaintClear(App->Paint, rgba(33, 33, 33, 0.84));
  PaintExampleContent(App->Paint);

  PaintComposite(App->Paint, Offset.x, Offset.y, App->WallpaperManager.Image, rgb(33, 33, 33));
  PaintPresent(App->Paint, Hdc);
};

void
AppOnEffectLoaded(app* App)
{
  if (App)
  {
    WallpapeManagerOnFinish(&App->WallpaperManager);
    InvalidateRect(App->Hwnd, 0, 0);
  };
};

void
AppOnWallpaperChanged(app* App)
{
  if (App)
  {
    WallpaperManagerReloadAll(&App->WallpaperManager);
  };
};

void
AppOnWorkAreaChanged(app* App)
{
  if (App)
  {
    WallpaperManagerResizeImage(&App->WallpaperManager);
  };
};


#define STB_IMAGE_IMPLEMENTATION
#include "deps/stb_image.h"
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "kernel32.lib")
#pragma comment(lib, "dwmapi.lib")