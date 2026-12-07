/*
 * CC784 standalone emulator - Win32 front end (no C runtime required).
 *
 *   cc784emu.exe [rom.bin] [-rs232] [-normalserial] [-tick HZ] [-cpu HZ]
 *
 * Keys: F1 help, F2 reset, F3 cold start (clear RAM), F4 toggle keypad/RS232 cable,
 *       F5 open ROM, Space pause, Esc quit.  Drop a text file on the window to send it
 *       to the sign's serial port (RS232 mode).
 */
#include "w32.h"
#include "cc784.h"
#include "render.h"

int _fltused = 0;
void *memset(void *d, int c, unsigned long long n) { uint8_t *p = d; while (n--) *p++ = (uint8_t)c; return d; }
void *memcpy(void *d, const void *s, unsigned long long n) { uint8_t *p = d; const uint8_t *q = s; while (n--) *p++ = *q++; return d; }

static cc784 M;
static uint8_t rom[0x4000];
static uint32_t romlen;
static char rom_path[512], nv_path[520];
static float FR[CC_ROWS][CC_COLS], FG[CC_ROWS][CC_COLS], SR[CC_ROWS][CC_COLS], SG[CC_ROWS][CC_COLS];
static uint32_t frame[RENDER_W * RENDER_H];
static HWND hwnd;
static int paused, rs232_mode, normal_serial;
static uint32_t opt_tick = 1300, opt_cpu = 4000000;
static uint8_t serial_buf[65536];
static volatile int beeping;

static int slen(const char *s) { int n = 0; while (s[n]) n++; return n; }
static void scpy(char *d, const char *s, int max) { int i = 0; for (; s[i] && i < max - 1; i++) d[i] = s[i]; d[i] = 0; }
static int seq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static uint32_t satoi(const char *s) { uint32_t v = 0; while (*s >= '0' && *s <= '9') v = v * 10 + (uint32_t)(*s++ - '0'); return v; }

static uint32_t load_file(const char *path, uint8_t *buf, uint32_t max) {
  HANDLE h = CreateFileA(path, GENERIC_READ, 1, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
  if (h == INVALID_HANDLE_VALUE) return 0;
  DWORD got = 0, total = 0;
  while (total < max && ReadFile(h, buf + total, max - total, &got, 0) && got) total += got;
  CloseHandle(h);
  return total;
}

static void save_file(const char *path, const uint8_t *buf, uint32_t len) {
  HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
  if (h == INVALID_HANDLE_VALUE) return;
  DWORD put; WriteFile(h, buf, len, &put, 0); CloseHandle(h);
}

static void update_title(void) {
  char t[700];
  const char *name = rom_path;
  for (const char *p = rom_path; *p; p++) if (*p == '\\' || *p == '/') name = p + 1;
  wsprintfA(t, "CC784 Color Cells emulator - %s - %s%s%s  [F1 help]", name,
            rs232_mode ? "RS232 cable" : "keypad socket open",
            normal_serial ? ", normal serial" : "", paused ? " - PAUSED" : "");
  SetWindowTextA(hwnd, t);
}

static void machine_start(int cold) {
  uint8_t keep[0x800];
  for (int i = 0; i < 0x800; i++) keep[i] = M.ram[i];
  cc784_init(&M, rom, romlen);
  M.cpu_hz = opt_cpu; M.int_hz = opt_tick;
  M.next_int = M.cpu_hz / M.int_hz; M.next_nmi = M.cpu_hz / M.nmi_hz;
  M.in_detect = rs232_mode ? 0 : 1;     /* RS232 cable ties socket pin 9 (input b0) to GND */
  M.in_b1 = rs232_mode ? 1 : 0;         /* b1 low: format memory at power-up (keypad mode); high: RX enabled */
  cc784_set_serial_sense(&M, normal_serial);
  if (!cold) for (int i = 0; i < 0x800; i++) M.ram[i] = keep[i];
  update_title();
}

static int choose_rom(void) {
  char file[512]; file[0] = 0;
  OPENFILENAMEA o; memset(&o, 0, sizeof o);
  o.lStructSize = sizeof o; o.hwndOwner = hwnd;
  o.lpstrFilter = "EPROM images (*.bin;*.rom;*.u2)\0*.bin;*.rom;*.u2\0All files\0*.*\0";
  o.lpstrFile = file; o.nMaxFile = sizeof file;
  o.lpstrTitle = "Select CC784 27128 EPROM image (16 KB)";
  o.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
  if (!GetOpenFileNameA(&o)) return 0;
  scpy(rom_path, file, sizeof rom_path);
  return 1;
}

static int load_rom(void) {
  romlen = load_file(rom_path, rom, sizeof rom);
  if (!romlen) { MessageBoxA(hwnd, "Could not read the ROM image.", "CC784", MB_ICONERROR); return 0; }
  wsprintfA(nv_path, "%s.nv", rom_path);
  machine_start(1);
  uint8_t nv[0x800];
  if (load_file(nv_path, nv, sizeof nv) == sizeof nv) for (int i = 0; i < 0x800; i++) M.ram[i] = nv[i];
  return 1;
}

static DWORD beep_thread(void *p) { (void)p; Beep(2400, 120); beeping = 0; return 0; }

static void present(HDC dc) {
  RECT rc; GetClientRect(hwnd, &rc);
  int cw = rc.right - rc.left, ch = rc.bottom - rc.top;
  int w = cw, h = (int)((long long)cw * RENDER_H / RENDER_W);
  if (h > ch) { h = ch; w = (int)((long long)ch * RENDER_W / RENDER_H); }
  int x = (cw - w) / 2, y = (ch - h) / 2;
  SelectObject(dc, GetStockObject(BLACK_BRUSH));
  if (y > 0) { PatBlt(dc, 0, 0, cw, y, PATCOPY); PatBlt(dc, 0, y + h, cw, ch - y - h, PATCOPY); }
  if (x > 0) { PatBlt(dc, 0, 0, x, ch, PATCOPY); PatBlt(dc, x + w, 0, cw - x - w, ch, PATCOPY); }
  BITMAPINFO bi; memset(&bi, 0, sizeof bi);
  bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = RENDER_W; bi.bmiHeader.biHeight = -RENDER_H;
  bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
  SetStretchBltMode(dc, HALFTONE);
  StretchDIBits(dc, x, y, w, h, 0, 0, RENDER_W, RENDER_H, frame, &bi, DIB_RGB_COLORS, SRCCOPY);
}

static const char help_text[] =
  "CC784 Color Cells LED sign emulator\n\n"
  "Emulates the Z80 board: 27128 EPROM, 2K battery-backed RAM, row latch, column\n"
  "serial chain, 1300 Hz tick / 60 Hz NMI, bit-banged 300 baud serial port.\n\n"
  "F1  this help\nF2  reset (RAM kept)\nF3  cold start (RAM cleared)\n"
  "F4  toggle rear socket: open (keypad mode, plays demo) / RS232 cable (cold start)\n"
  "F5  open another ROM image\nSpace  pause\nEsc  quit\n\n"
  "Drop a file on the window to send it to the sign's serial input at 300 baud\n"
  "(switches to RS232 mode; each byte waits for the sign's echo). Byte 01h enters\n"
  "programming, 0Eh clears, 15h+letter sets colour, 0Dh runs - see\n"
  "sample_message.bin.\n\n"
  "Command line: cc784emu.exe [rom] [-rs232] [-normalserial] [-tick HZ] [-cpu HZ]\n"
  "  -normalserial  use with the inverted-serial patched ROM\n\n"
  "Battery-backed RAM is saved next to the ROM as <rom>.nv on exit.\n"
  "Z80 core: superzazu/z80 (MIT licence).";

static LRESULT wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
  switch (msg) {
  case WM_PAINT: { PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); present(dc); EndPaint(h, &ps); return 0; }
  case WM_ERASEBKGND: return 1;
  case WM_KEYDOWN:
    switch (wp) {
    case VK_ESCAPE: PostQuitMessage(0); break;
    case VK_SPACE: paused ^= 1; update_title(); break;
    case VK_F1: MessageBoxA(h, help_text, "CC784 emulator", MB_ICONINFORMATION); break;
    case VK_F2: machine_start(0); break;
    case VK_F3: for (int i = 0; i < 0x800; i++) M.ram[i] = 0; machine_start(1); break;
    case VK_F4: rs232_mode ^= 1; for (int i = 0; i < 0x800; i++) M.ram[i] = 0; machine_start(1); break;   /* like a power cycle with the other plug */
    case VK_F5: if (choose_rom()) load_rom(); break;
    }
    return 0;
  case WM_DROPFILES: {
    char f[512];
    if (DragQueryFileA((HDROP)wp, 0, f, sizeof f)) {
      uint32_t n = load_file(f, serial_buf, sizeof serial_buf);
      if (n) {
        int fresh = 0;
        if (!rs232_mode) { rs232_mode = 1; for (int i = 0; i < 0x800; i++) M.ram[i] = 0; machine_start(1); fresh = 1; }
        cc784_send_serial(&M, serial_buf, n);
        if (fresh || M.cpu.cyc < 3ull * M.cpu_hz) M.tx_next = M.cpu.cyc + 3ull * M.cpu_hz;   /* firmware needs ~3 s after power-up */
      }
    }
    DragFinish((HDROP)wp);
    return 0;
  }
  case WM_DESTROY: PostQuitMessage(0); return 0;
  }
  return DefWindowProcA(h, msg, wp, lp);
}

/* split the command line into tokens (handles quotes) */
static int next_token(const char **pp, char *out, int max) {
  const char *p = *pp; int n = 0;
  while (*p == ' ' || *p == '\t') p++;
  if (!*p) return 0;
  int q = 0;
  while (*p && (q || (*p != ' ' && *p != '\t'))) {
    if (*p == '"') { q ^= 1; p++; continue; }
    if (n < max - 1) out[n++] = *p;
    p++;
  }
  out[n] = 0; *pp = p; return 1;
}

static int app_main(void) {
  HINSTANCE inst = GetModuleHandleA(0);
  const char *cl = GetCommandLineA();
  char tok[512];
  next_token(&cl, tok, sizeof tok);                    /* program name */
  rom_path[0] = 0;
  while (next_token(&cl, tok, sizeof tok)) {
    if (seq(tok, "-rs232")) rs232_mode = 1;
    else if (seq(tok, "-normalserial")) normal_serial = 1;
    else if (seq(tok, "-tick") && next_token(&cl, tok, sizeof tok)) opt_tick = satoi(tok);
    else if (seq(tok, "-cpu") && next_token(&cl, tok, sizeof tok)) opt_cpu = satoi(tok);
    else scpy(rom_path, tok, sizeof rom_path);
  }
  if (opt_tick < 100) opt_tick = 1300;
  if (opt_cpu < 500000) opt_cpu = 4000000;

  WNDCLASSEXA wc; memset(&wc, 0, sizeof wc);
  wc.cbSize = sizeof wc; wc.lpfnWndProc = wndproc; wc.hInstance = inst;
  wc.hCursor = LoadCursorA(0, IDC_ARROW); wc.hIcon = LoadIconA(0, IDI_APPLICATION);
  wc.lpszClassName = "CC784Emu";
  RegisterClassExA(&wc);
  RECT r = { 0, 0, RENDER_W, RENDER_H };
  AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, 0);
  hwnd = CreateWindowExA(0x10 /* WS_EX_ACCEPTFILES */, "CC784Emu", "CC784", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                         r.right - r.left, r.bottom - r.top, 0, 0, inst, 0);
  DragAcceptFiles(hwnd, 1);

  if (!rom_path[0]) {                                   /* default: cc784.bin next to the exe */
    char exe[512]; DWORD n = GetModuleFileNameA(0, exe, sizeof exe);
    while (n && exe[n - 1] != '\\' && exe[n - 1] != '/') n--;
    exe[n] = 0;
    wsprintfA(rom_path, "%scc784.bin", exe);
    uint8_t probe[16];
    if (!load_file(rom_path, probe, sizeof probe) && !choose_rom()) ExitProcess(0);
  }
  if (!load_rom()) ExitProcess(1);
  ShowWindow(hwnd, SW_SHOW);
  UpdateWindow(hwnd);
  timeBeginPeriod(1);

  LARGE_INTEGER freq, last, now;
  QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&last);
  long long next_frame = last.QuadPart, frame_ticks = freq.QuadPart / 60;
  int running = 1;
  while (running) {
    MSG msg;
    while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) {
      if (msg.message == WM_QUIT) { running = 0; break; }
      TranslateMessage(&msg); DispatchMessageA(&msg);
    }
    if (!running) break;
    QueryPerformanceCounter(&now);
    if (now.QuadPart < next_frame) { Sleep(1); continue; }
    long long behind = now.QuadPart - next_frame;
    next_frame += frame_ticks;
    if (behind > freq.QuadPart / 4) next_frame = now.QuadPart + frame_ticks;   /* do not try to catch up long stalls */
    if (!paused) {
      cc784_run_cycles(&M, M.cpu_hz / 60);
      cc784_take_frame(&M, FR, FG);
      for (int y = 0; y < CC_ROWS; y++)
        for (int x = 0; x < CC_COLS; x++) {
          SR[y][x] = 0.3f * SR[y][x] + 0.7f * FR[y][x];
          SG[y][x] = 0.3f * SG[y][x] + 0.7f * FG[y][x];
        }
      int beep = M.cpu.cyc < M.buzz_until;
      if (beep && !beeping) { beeping = 1; DWORD tid; CloseHandle(CreateThread(0, 0, beep_thread, 0, 0, &tid)); }
      render_sign(frame, SR, SG, beep);
    }
    HDC dc = GetDC(hwnd); present(dc); ReleaseDC(hwnd, dc);
  }
  save_file(nv_path, M.ram, sizeof M.ram);
  return 0;
}

void WinMainCRTStartup(void) { ExitProcess((UINT)app_main()); }
