/* Minimal Win32 declarations (x64) for a CRT-free build without the Windows SDK. */
#ifndef W32_MIN_H
#define W32_MIN_H
#include <stdint.h>

#define WINAPI
typedef int BOOL; typedef unsigned int UINT; typedef uint32_t DWORD; typedef uint16_t WORD; typedef uint8_t BYTE;
typedef int32_t LONG; typedef long long LONG_PTR; typedef unsigned long long UINT_PTR;
typedef LONG_PTR LPARAM, LRESULT; typedef UINT_PTR WPARAM;
typedef void *HANDLE, *HWND, *HINSTANCE, *HDC, *HICON, *HCURSOR, *HBRUSH, *HMENU, *HGDIOBJ, *HFONT, *HDROP, *HMODULE;
typedef const char *LPCSTR; typedef char *LPSTR;
typedef LRESULT (*WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef DWORD (*LPTHREAD_START_ROUTINE)(void *);

typedef struct { LONG left, top, right, bottom; } RECT;
typedef struct { LONG x, y; } POINT;
typedef struct { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; DWORD lPrivate; } MSG;
typedef struct { UINT cbSize, style; WNDPROC lpfnWndProc; int cbClsExtra, cbWndExtra; HINSTANCE hInstance; HICON hIcon;
                 HCURSOR hCursor; HBRUSH hbrBackground; LPCSTR lpszMenuName, lpszClassName; HICON hIconSm; } WNDCLASSEXA;
typedef struct { HDC hdc; BOOL fErase; RECT rcPaint; BOOL fRestore, fIncUpdate; BYTE rgbReserved[32]; } PAINTSTRUCT;
typedef struct { DWORD biSize; LONG biWidth, biHeight; WORD biPlanes, biBitCount; DWORD biCompression, biSizeImage;
                 LONG biXPelsPerMeter, biYPelsPerMeter; DWORD biClrUsed, biClrImportant; } BITMAPINFOHEADER;
typedef struct { BITMAPINFOHEADER bmiHeader; DWORD bmiColors[1]; } BITMAPINFO;
typedef struct { DWORD lStructSize; HWND hwndOwner; HINSTANCE hInstance; LPCSTR lpstrFilter; LPSTR lpstrCustomFilter;
                 DWORD nMaxCustFilter, nFilterIndex; LPSTR lpstrFile; DWORD nMaxFile; LPSTR lpstrFileTitle; DWORD nMaxFileTitle;
                 LPCSTR lpstrInitialDir, lpstrTitle; DWORD Flags; WORD nFileOffset, nFileExtension; LPCSTR lpstrDefExt;
                 LPARAM lCustData; void *lpfnHook; LPCSTR lpTemplateName; void *pvReserved; DWORD dwReserved, FlagsEx; } OPENFILENAMEA;
typedef union { struct { DWORD LowPart; LONG HighPart; } u; long long QuadPart; } LARGE_INTEGER;

#define WS_OVERLAPPEDWINDOW 0x00CF0000u
#define CW_USEDEFAULT ((int)0x80000000)
#define WM_DESTROY 0x0002
#define WM_CLOSE 0x0010
#define WM_PAINT 0x000F
#define WM_ERASEBKGND 0x0014
#define WM_KEYDOWN 0x0100
#define WM_QUIT 0x0012
#define WM_DROPFILES 0x0233
#define PM_REMOVE 1
#define SW_SHOW 5
#define DIB_RGB_COLORS 0
#define SRCCOPY 0x00CC0020u
#define BI_RGB 0
#define HALFTONE 4
#define IDC_ARROW ((LPCSTR)(UINT_PTR)32512)
#define IDI_APPLICATION ((LPCSTR)(UINT_PTR)32512)
#define MB_OK 0
#define MB_ICONERROR 0x10
#define MB_ICONINFORMATION 0x40
#define GENERIC_READ 0x80000000u
#define GENERIC_WRITE 0x40000000u
#define OPEN_EXISTING 3
#define CREATE_ALWAYS 2
#define FILE_ATTRIBUTE_NORMAL 0x80
#define INVALID_HANDLE_VALUE ((HANDLE)(LONG_PTR)-1)
#define OFN_FILEMUSTEXIST 0x1000
#define OFN_PATHMUSTEXIST 0x0800
#define VK_ESCAPE 0x1B
#define VK_SPACE 0x20
#define VK_F1 0x70
#define VK_F2 0x71
#define VK_F3 0x72
#define VK_F4 0x73
#define VK_F5 0x74

/* kernel32 */
HMODULE GetModuleHandleA(LPCSTR);
void ExitProcess(UINT);
LPSTR GetCommandLineA(void);
DWORD GetModuleFileNameA(HMODULE, LPSTR, DWORD);
HANDLE CreateFileA(LPCSTR, DWORD, DWORD, void *, DWORD, DWORD, HANDLE);
BOOL ReadFile(HANDLE, void *, DWORD, DWORD *, void *);
BOOL WriteFile(HANDLE, const void *, DWORD, DWORD *, void *);
BOOL CloseHandle(HANDLE);
BOOL QueryPerformanceCounter(LARGE_INTEGER *);
BOOL QueryPerformanceFrequency(LARGE_INTEGER *);
void Sleep(DWORD);
BOOL Beep(DWORD, DWORD);
HANDLE CreateThread(void *, UINT_PTR, LPTHREAD_START_ROUTINE, void *, DWORD, DWORD *);
/* user32 */
unsigned short RegisterClassExA(const WNDCLASSEXA *);
HWND CreateWindowExA(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, void *);
BOOL ShowWindow(HWND, int);
BOOL UpdateWindow(HWND);
BOOL PeekMessageA(MSG *, HWND, UINT, UINT, UINT);
BOOL TranslateMessage(const MSG *);
LRESULT DispatchMessageA(const MSG *);
LRESULT DefWindowProcA(HWND, UINT, WPARAM, LPARAM);
void PostQuitMessage(int);
HCURSOR LoadCursorA(HINSTANCE, LPCSTR);
HICON LoadIconA(HINSTANCE, LPCSTR);
BOOL InvalidateRect(HWND, const RECT *, BOOL);
HDC BeginPaint(HWND, PAINTSTRUCT *);
BOOL EndPaint(HWND, const PAINTSTRUCT *);
HDC GetDC(HWND);
int ReleaseDC(HWND, HDC);
BOOL GetClientRect(HWND, RECT *);
BOOL AdjustWindowRect(RECT *, DWORD, BOOL);
BOOL SetWindowTextA(HWND, LPCSTR);
int MessageBoxA(HWND, LPCSTR, LPCSTR, UINT);
int wsprintfA(LPSTR, LPCSTR, ...);
/* gdi32 */
int StretchDIBits(HDC, int, int, int, int, int, int, int, int, const void *, const BITMAPINFO *, UINT, DWORD);
int SetStretchBltMode(HDC, int);
BOOL PatBlt(HDC, int, int, int, int, DWORD);
HGDIOBJ GetStockObject(int);
HGDIOBJ SelectObject(HDC, HGDIOBJ);
#define BLACK_BRUSH 4
#define PATCOPY 0x00F00021u
/* comdlg32 */
BOOL GetOpenFileNameA(OPENFILENAMEA *);
/* shell32 */
void DragAcceptFiles(HWND, BOOL);
UINT DragQueryFileA(HDROP, UINT, LPSTR, UINT);
void DragFinish(HDROP);
/* winmm */
UINT timeBeginPeriod(UINT);
#endif
