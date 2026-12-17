/*
 * Clockwise & family -- desktop pets for Windows.
 * This file is only the Windows side: windows, drawing, the speech bubbles, menus, the tray icon, input, timing,
 * the blood layer and sounds. Everything the pets do lives in core.h (shared with the headless test).
 *
 *   Right-click a pet (or the tray icon) for the menu: friends, hanging out, accessories, gun, physics toys, size, bye.
 *   Click = poke, drag = pick up (throw by letting go mid-swing), rub over the head = pet, double-click = hop.
 *   Settings, outfits and physics toys are saved in %APPDATA%\ClockwiseFamily\settings.ini.
 */
#define _WIN32_WINNT 0x0A00
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <commdlg.h>
#include <mmsystem.h>
#include <shellscalingapi.h>
#include <stdint.h>
typedef HWND Window;
#define CW_CURSOR_GRAB 1
#define CW_ROPE 1
#define CW_ROPE_RASTER 1
#include "core.h"

#define WM_TRAY (WM_APP + 1)

/* ------------------------------------------------------------------ the art: built into the exe (resource 100) */
const unsigned char *cw_z;
static uint32_t crc32_of(const unsigned char *d, size_t n)
{
    static uint32_t t[256];
    if (!t[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; t[i] = c; }
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) c = t[(c ^ d[i]) & 255] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}
/* validates a "CWDAT1" blob (16-byte header + deflate data) and points cw_z at the data */
static int adopt_art(const unsigned char *d, size_t n, int copy)
{
    if (n < 16 || memcmp(d, "CWDAT1", 6)) return 0;
    uint32_t len, crc; memcpy(&len, d + 8, 4); memcpy(&crc, d + 12, 4);
    if (len != CW_Z_LEN || crc != CW_Z_CRC || n < 16 + (size_t)len || crc32_of(d + 16, len) != crc) return 0;
    if (copy) { unsigned char *b = (unsigned char *)malloc(len); if (!b) return 0; memcpy(b, d + 16, len); cw_z = b; }
    else cw_z = d + 16;
    return 1;
}
const unsigned char *cw_blob(int i, unsigned long *len)      /* the other characters' pixels: resources 101.. (app.rc) */
{
    HRSRC r = FindResourceW(NULL, MAKEINTRESOURCEW(101 + i), MAKEINTRESOURCEW(10));
    HGLOBAL g = r ? LoadResource(NULL, r) : NULL;
    if (!g) return NULL;
    *len = SizeofResource(NULL, r);
    return (const unsigned char *)LockResource(g);
}
static int load_art(void)
{
    /* 1: the art is built into the exe as resource 100 (RCDATA) - the normal case */
    HRSRC r = FindResourceW(NULL, MAKEINTRESOURCEW(100), MAKEINTRESOURCEW(10));
    if (r) {
        HGLOBAL g = LoadResource(NULL, r); DWORD sz = SizeofResource(NULL, r);
        if (g && adopt_art((const unsigned char *)LockResource(g), sz, 0)) return 1;
    }
    /* 2: otherwise a Clockwise.dat next to the exe (older builds) */
    wchar_t path[MAX_PATH + 32];
    DWORD n = GetModuleFileNameW(NULL, path, MAX_PATH);
    if (!n || n >= MAX_PATH) return 0;
    wchar_t *slash = wcsrchr(path, L'\\');
    wcscpy(slash ? slash + 1 : path, L"Clockwise.dat");
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    DWORD sz = GetFileSize(f, NULL), got = 0; int ok = 0;
    unsigned char *buf = sz != INVALID_FILE_SIZE && sz < (64u << 20) ? (unsigned char *)malloc(sz) : NULL;
    if (buf && ReadFile(f, buf, sz, &got, NULL) && got == sz && adopt_art(buf, sz, 0)) ok = 1; else free(buf);
    CloseHandle(f);
    return ok;
}
#define TIMER_ID 1

typedef struct {
    HWND wnd, bub;
    HDC dc; HBITMAP dib, old; uint32_t *bits; int dw, dh;       /* the pet's picture */
    HDC b_dc; HBITMAP b_dib, b_old;                             /* its speech bubble */
    UINT dpi;
} PetWin;
#define PW(p) ((PetWin *)(p)->pdat)

static HINSTANCE g_inst;
static HWND g_ctl;
static UINT g_taskbar_created;
static NOTIFYICONDATAW g_nid;
static DWORD g_pid;
static int g_quit;
static int g_firing, g_fire_t; static HWND g_fire_wnd;

/* ------------------------------------------------------------------ settings.ini */
static wchar_t g_ini[MAX_PATH];
static void settings_init(void)
{
    wchar_t dir[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"APPDATA", dir, MAX_PATH);
    if (!n || n >= MAX_PATH - 40) { g_ini[0] = 0; return; }
    wcscat(dir, L"\\ClockwiseFamily");
    CreateDirectoryW(dir, NULL);
    wcscpy(g_ini, dir); wcscat(g_ini, L"\\settings.ini");
}
static int ini_get(const wchar_t *sec, const wchar_t *key, int def) { return g_ini[0] ? (int)GetPrivateProfileIntW(sec, key, def, g_ini) : def; }
static void ini_put(const wchar_t *sec, const wchar_t *key, int v)
{
    if (!g_ini[0]) return;
    wchar_t b[32]; swprintf(b, 32, L"%d", v);
    WritePrivateProfileStringW(sec, key, b, g_ini);
}
static void ini_gets(const wchar_t *sec, const wchar_t *key, wchar_t *out, int cap)
{
    out[0] = 0;
    if (g_ini[0]) GetPrivateProfileStringW(sec, key, L"", out, cap, g_ini);
}
static void ini_puts(const wchar_t *sec, const wchar_t *key, const wchar_t *v) { if (g_ini[0]) WritePrivateProfileStringW(sec, key, v, g_ini); }

/* ------------------------------------------------------------------ screens */
static UINT monitor_dpi(HMONITOR m)
{
    UINT x = 96, y = 96;
    if (SUCCEEDED(GetDpiForMonitor(m, MDT_EFFECTIVE_DPI, &x, &y)) && x >= 48) return x;   /* per-monitor DPI awareness comes from app.manifest */
    HDC dc = GetDC(NULL); x = (UINT)GetDeviceCaps(dc, LOGPIXELSX); ReleaseDC(NULL, dc);
    return x ? x : 96;
}
/* his screen: work area (without the taskbar), its whole rectangle and its scale */
static void plat_pet_monitor(Pet *p)
{
    POINT c = { (LONG)p->px, (LONG)(p->py - 60 * p->s) };
    HMONITOR m = MonitorFromPoint(c, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi; mi.cbSize = sizeof(mi);
    if (GetMonitorInfoW(m, &mi)) {
        p->work_l = mi.rcWork.left; p->work_t = mi.rcWork.top; p->work_r = mi.rcWork.right; p->work_b = mi.rcWork.bottom;
        p->mon_l = mi.rcMonitor.left; p->mon_t = mi.rcMonitor.top; p->mon_r = mi.rcMonitor.right; p->mon_b = mi.rcMonitor.bottom;
    }
    UINT d = monitor_dpi(m);
    if (!p->pdat) { p->dpi_k = d / 96.0; return; }                 /* spawning: rescale() follows */
    if (d != PW(p)->dpi) { PW(p)->dpi = d; p->dpi_k = d / 96.0; rescale(p); }
}

/* ------------------------------------------------------------------ other apps' windows */
static int win_bounds(HWND h, RECT *r)
{
    if (SUCCEEDED(DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, r, sizeof(*r)))) return 1;
    return GetWindowRect(h, r) != 0;
}
static int win_usable(HWND h)
{
    if (!IsWindow(h) || !IsWindowVisible(h) || IsIconic(h)) return 0;
    DWORD cloaked = 0;
    if (SUCCEEDED(DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked) return 0;
    return 1;
}
static int win_rect(Window w, int *x0, int *yt, int *x1, int *yb)
{
    RECT r;
    if (!w || !win_usable(w) || !win_bounds(w, &r)) return 0;
    *x0 = r.left; *yt = r.top; *x1 = r.right; *yb = r.bottom;
    return 1;
}
static BOOL CALLBACK enum_wins(HWND h, LPARAM lp)             /* EnumWindows goes top to bottom */
{
    (void)lp;
    if (!win_usable(h)) return TRUE;
    DWORD pid = 0; GetWindowThreadProcessId(h, &pid);
    if (pid == g_pid) return TRUE;
    wchar_t cls[64]; cls[0] = 0; GetClassNameW(h, cls, 64);
    if (!wcscmp(cls, L"Progman") || !wcscmp(cls, L"WorkerW") || !wcscmp(cls, L"Shell_TrayWnd") || !wcscmp(cls, L"Shell_SecondaryTrayWnd"))
        return TRUE;
    LONG ex = GetWindowLongW(h, GWL_EXSTYLE);
    if ((ex & WS_EX_LAYERED) && (ex & WS_EX_TRANSPARENT)) return TRUE;      /* click-through overlays */
    RECT r;
    if (!win_bounds(h, &r) || r.right - r.left < 40 || r.bottom - r.top < 30) return TRUE;
    int is_plat = !(ex & WS_EX_TOOLWINDOW) && GetWindowTextLengthW(h) > 0;
    /* a maximised/fullscreen window covers the whole screen: never a platform (he would stand on the screen top) */
    plats_window(h, r.left, r.top, r.right, r.bottom, is_plat);
    return TRUE;
}
static void plat_win_nudge(Window w, int dx, int dy, int dw, int dh)
{
    RECT r;
    if (!win_usable(w) || IsZoomed(w) || !GetWindowRect(w, &r)) return;
    SetWindowPos(w, NULL, r.left + dx, r.top + dy, r.right - r.left + dw, r.bottom - r.top + dh,
                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS | ((dw || dh) ? 0 : SWP_NOSIZE));
}
static void refresh_plats(void)
{
    plats_begin();
    EnumWindows(enum_wins, 0);
    RECT wa; if (SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0)) { work_l = wa.left; work_t = wa.top; work_r = wa.right; work_b = wa.bottom; }
}
static void pointer_pos(int *x, int *y) { POINT c; GetCursorPos(&c); *x = c.x; *y = c.y; }
/* cursor grab (a friend leaps at the pointer and hangs from it / runs off with it) */
static void cursor_warp(int x, int y) { SetCursorPos(x, y); }
static int mouse_buttons(void) { return ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) ? 1 : 0) | ((GetAsyncKeyState(VK_RBUTTON) & 0x8000) ? 2 : 0); }

/* ------------------------------------------------------------------ drawing a pet */
static void ensure_dib(PetWin *w, int W, int H)
{
    if (w->dib && W <= w->dw && H <= w->dh) return;
    int nw = W > w->dw ? W + 64 : w->dw, nh = H > w->dh ? H + 64 : w->dh;
    if (w->dib) { SelectObject(w->dc, w->old); DeleteObject(w->dib); w->dib = NULL; }
    BITMAPINFO bi; memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); bi.bmiHeader.biWidth = nw; bi.bmiHeader.biHeight = -nh;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    w->dib = CreateDIBSection(w->dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!w->dib) { w->bits = NULL; w->dw = w->dh = 0; return; }
    w->old = (HBITMAP)SelectObject(w->dc, w->dib);
    w->bits = (uint32_t *)bits; w->dw = nw; w->dh = nh;
}
static void plat_present(Pet *p, const uint32_t *bits, int W, int H, int x, int y, int alpha)
{
    PetWin *w = PW(p);
    if (!w || W <= 0 || H <= 0) return;
    ensure_dib(w, W, H);
    if (!w->bits) return;
    for (int r = 0; r < H; r++) memcpy(w->bits + (size_t)r * w->dw, bits + (size_t)r * W, (size_t)W * 4);
    GdiFlush();
    POINT dst = { x, y }, src = { 0, 0 }; SIZE sz = { W, H };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, (BYTE)(alpha < 0 ? 0 : alpha > 255 ? 255 : alpha), AC_SRC_ALPHA };
    UpdateLayeredWindow(w->wnd, NULL, &dst, &sz, w->dc, &src, 0, &bf, ULW_ALPHA);
}
static void plat_move(Pet *p, int x, int y)
{
    PetWin *w = PW(p);
    if (!w) return;
    POINT dst = { x, y };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, (BYTE)p->alpha, AC_SRC_ALPHA };
    UpdateLayeredWindow(w->wnd, NULL, &dst, NULL, NULL, NULL, 0, &bf, ULW_ALPHA);
}

/* ------------------------------------------------------------------ speech bubbles */
static void plat_bubble_place(Pet *p)
{
    PetWin *w = PW(p);
    if (!w || p->b_life <= 0 || !w->b_dib) return;
    double hx, hy; head_center(p, &hx, &hy);
    hy -= FS(p)->head_top10 * 0.1 * p->s;
    int x = (int)lround(hx - p->b_w / 2.0), y = (int)lround(hy - p->b_h - 2 * p->s);
    if (x < p->work_l) x = p->work_l;
    if (x + p->b_w > p->work_r) x = p->work_r - p->b_w;
    if (y < p->work_t) y = p->work_t;
    POINT dst = { x, y }, sp = { 0, 0 }; SIZE sz = { p->b_w, p->b_h };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, (BYTE)p->alpha, AC_SRC_ALPHA };
    UpdateLayeredWindow(w->bub, NULL, &dst, &sz, w->b_dc, &sp, 0, &bf, ULW_ALPHA);
}
static void plat_bubble_hide(Pet *p) { if (PW(p)) ShowWindow(PW(p)->bub, SW_HIDE); }
static void plat_say(Pet *p, const wchar_t *text, int ticks)
{
    PetWin *w = PW(p);
    if (!w) return;
    double k = w->dpi / 96.0, fs = g_size < 0.9 ? 0.9 : (g_size > 1.2 ? 1.2 : g_size);
    HFONT font = CreateFontW(-(int)lround(13.0 * k * fs), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    if (!w->b_dc) w->b_dc = CreateCompatibleDC(NULL);
    HFONT of = (HFONT)SelectObject(w->b_dc, font);
    RECT tr = { 0, 0, (LONG)(190 * k), 0 };
    DrawTextW(w->b_dc, text, -1, &tr, DT_CALCRECT | DT_WORDBREAK | DT_CENTER | DT_NOPREFIX);
    int padx = (int)lround(10 * k), pady = (int)lround(5 * k), tail = (int)lround(9 * k), m = 2;
    int bw = tr.right + 2 * padx, bh = tr.bottom + 2 * pady;
    if (bw < (int)(34 * k)) bw = (int)(34 * k);
    int W = bw + 2 * m, H = bh + tail + 2 * m;
    if (w->b_dib) { SelectObject(w->b_dc, w->b_old); DeleteObject(w->b_dib); w->b_dib = NULL; }
    BITMAPINFO bi; memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); bi.bmiHeader.biWidth = W; bi.bmiHeader.biHeight = -H;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    uint32_t *bits;
    w->b_dib = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, (void **)&bits, NULL, 0);
    if (!w->b_dib) { SelectObject(w->b_dc, of); DeleteObject(font); return; }
    w->b_old = (HBITMAP)SelectObject(w->b_dc, w->b_dib);
    for (int i = 0; i < W * H; i++) bits[i] = 0x00FFFFFFu;
    SetBkMode(w->b_dc, TRANSPARENT);
    SetTextColor(w->b_dc, RGB(34, 30, 42));
    RECT dr = { m + padx, m + pady, m + padx + tr.right, m + pady + tr.bottom };
    if (bw > tr.right + 2 * padx) { dr.left = m + (bw - tr.right) / 2; dr.right = dr.left + tr.right; }
    DrawTextW(w->b_dc, text, -1, &dr, DT_WORDBREAK | DT_CENTER | DT_NOPREFIX);
    GdiFlush();
    SelectObject(w->b_dc, of); DeleteObject(font);
    bubble_shape(bits, W, H, m, bw, bh, k);
    p->b_w = W; p->b_h = H; p->b_life = ticks * 3;     /* bubbles stay three times as long */
    plat_bubble_place(p);
    ShowWindow(w->bub, SW_SHOWNOACTIVATE);
}

/* ------------------------------------------------------------------ pet windows */
static LRESULT CALLBACK pet_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp);
static void plat_pet_create(Pet *p)
{
    PetWin *w = (PetWin *)calloc(1, sizeof(PetWin));
    p->pdat = w;
    POINT c = { (LONG)p->px, (LONG)p->py };
    w->dpi = monitor_dpi(MonitorFromPoint(c, MONITOR_DEFAULTTOPRIMARY));
    HDC sdc = GetDC(NULL); w->dc = CreateCompatibleDC(sdc); ReleaseDC(NULL, sdc);
    w->wnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                             L"ClockwiseFamilyPet", CHARS[p->who].name, WS_POPUP, 0, 0, 10, 10, NULL, NULL, g_inst, p);
    w->bub = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
                             L"ClockwiseFamilyBubble", L"", WS_POPUP, 0, 0, 10, 10, w->wnd, NULL, g_inst, NULL);
    p->wnd = w->wnd; p->bub = w->bub;
    ShowWindow(w->wnd, SW_SHOWNOACTIVATE);
}
static void plat_pet_destroy(Pet *p)
{
    PetWin *w = PW(p);
    if (!w) return;
    if (g_fire_wnd == w->wnd) { g_firing = 0; g_fire_wnd = NULL; }
    if (GetCapture() == w->wnd) ReleaseCapture();
    DestroyWindow(w->bub); DestroyWindow(w->wnd);
    if (w->dib) { SelectObject(w->dc, w->old); DeleteObject(w->dib); }
    DeleteDC(w->dc);
    if (w->b_dib) { SelectObject(w->b_dc, w->b_old); DeleteObject(w->b_dib); }
    if (w->b_dc) DeleteDC(w->b_dc);
    free(w); p->pdat = NULL;
}
static Pet *pet_of(HWND h)
{
    for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive && g_pets[i].pdat && PW(&g_pets[i])->wnd == h) return &g_pets[i];
    return NULL;
}
static void plat_quit(void) { g_quit = 1; PostQuitMessage(0); }

/* ------------------------------------------------------------------ blood layer: a click-through window per screen */
typedef struct { int used, idle; RECT rc; HWND wnd; HDC dc; HBITMAP dib, old; uint32_t *bits; Blood *b; } Gore;
#define MAX_GORE 6
static Gore g_gore[MAX_GORE];

static void gore_present(Gore *g, const int r[4])
{
    POINT dst = { g->rc.left, g->rc.top }, src = { 0, 0 };
    SIZE sz = { g->rc.right - g->rc.left, g->rc.bottom - g->rc.top };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    RECT dirty = { r[0], r[1], r[2], r[3] };
    UPDATELAYEREDWINDOWINFO info;
    memset(&info, 0, sizeof(info));
    info.cbSize = sizeof(info); info.pptDst = &dst; info.psize = &sz; info.hdcSrc = g->dc; info.pptSrc = &src;
    info.pblend = &bf; info.dwFlags = ULW_ALPHA; info.prcDirty = &dirty;
    GdiFlush();
    if (!UpdateLayeredWindowIndirect(g->wnd, &info)) UpdateLayeredWindow(g->wnd, NULL, &dst, &sz, g->dc, &src, 0, &bf, ULW_ALPHA);
}
static void gore_free(Gore *g)
{
    if (!g->used) return;
    DestroyWindow(g->wnd);
    SelectObject(g->dc, g->old); DeleteObject(g->dib); DeleteDC(g->dc);
    free(g->b);
    memset(g, 0, sizeof(*g));
}
static Gore *gore_for(Pet *p)
{
    RECT wr = { p->work_l, p->work_t, p->work_r, p->work_b };
    for (int i = 0; i < MAX_GORE; i++) if (g_gore[i].used && EqualRect(&g_gore[i].rc, &wr)) { g_gore[i].idle = 0; return &g_gore[i]; }
    for (int i = 0; i < MAX_GORE; i++) {
        Gore *g = &g_gore[i];
        if (g->used) continue;
        int w = wr.right - wr.left, h = wr.bottom - wr.top;
        if (w <= 0 || h <= 0) return NULL;
        BITMAPINFO bi; memset(&bi, 0, sizeof(bi));
        bi.bmiHeader.biSize = sizeof(bi.bmiHeader); bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h;
        bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
        HDC sdc = GetDC(NULL); g->dc = CreateCompatibleDC(sdc); ReleaseDC(NULL, sdc);
        void *bits = NULL;
        g->dib = CreateDIBSection(g->dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
        g->b = (Blood *)malloc(sizeof(Blood));
        if (!g->dib || !bits || !g->b) { if (g->dib) DeleteObject(g->dib); DeleteDC(g->dc); free(g->b); memset(g, 0, sizeof(*g)); return NULL; }
        g->bits = (uint32_t *)bits; memset(bits, 0, (size_t)w * h * 4);
        g->old = (HBITMAP)SelectObject(g->dc, g->dib);
        bl_init(g->b, w, h, (float)p->s);
        g->rc = wr;
        g->wnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
                                 L"ClockwiseFamilyBlood", L"", WS_POPUP, wr.left, wr.top, w, h, NULL, NULL, g_inst, NULL);
        if (!g->wnd) { SelectObject(g->dc, g->old); DeleteObject(g->dib); DeleteDC(g->dc); free(g->b); memset(g, 0, sizeof(*g)); return NULL; }
        g->used = 1;
        int r[4] = { 0, 0, w, h };
        g->b->dirty = 0;
        gore_present(g, r);
        ShowWindow(g->wnd, SW_SHOWNOACTIVATE);
        for (int k = 0; k < WHO_COUNT; k++)          /* the pets stay in front of the blood */
            if (g_pets[k].alive && g_pets[k].pdat) SetWindowPos(PW(&g_pets[k])->wnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        return g;
    }
    return NULL;
}
static Blood *plat_blood(Pet *p, float *ox, float *oy)
{
    Gore *g = gore_for(p);
    if (!g) return NULL;
    *ox = (float)g->rc.left; *oy = (float)g->rc.top;
    return g->b;
}
static void plat_blood_release(Pet *p) { for (int i = 0; i < MAX_GORE; i++) if (g_gore[i].used) bl_release(g_gore[i].b, p); }
static void plat_blood_clear(void) { for (int i = 0; i < MAX_GORE; i++) if (g_gore[i].used) bl_clear(g_gore[i].b); }

/* stains on a window move with it; if its top edge is gone (closed, minimised, covered) they go too */
static void gore_track(Gore *g)
{
    Blood *b = g->b;
    HWND done[48]; int nd = 0;
    for (int i = 0; i < BL_MAXS; i++) {
        BSplat *sp = &b->sp[i];
        if (!sp->used || !sp->tag) continue;
        HWND h = (HWND)sp->tag;
        int seen = 0;
        for (int k = 0; k < nd; k++) if (done[k] == h) seen = 1;
        if (seen) continue;
        if (nd < 48) done[nd++] = h;
        RECT r;
        if (!win_usable(h) || !win_bounds(h, &r)) { bl_drop_tag(b, h); continue; }
        float cx = (float)(r.left - g->rc.left), cy = (float)(r.top - g->rc.top), dx = 0, dy = 0;
        int have = 0;
        for (int k = 0; k < BL_MAXS && !have; k++)
            if (b->sp[k].used && b->sp[k].tag == h && !isnan(b->sp[k].refx)) { dx = cx - b->sp[k].refx; dy = cy - b->sp[k].refy; have = 1; }
        if (have && (fabsf(dx) > 0.5f || fabsf(dy) > 0.5f)) bl_move_tag(b, h, dx, dy);
        for (int k = 0; k < BL_MAXS; k++) {
            BSplat *q = &b->sp[k];
            if (!q->used || q->tag != h) continue;
            if (isnan(q->refx)) { q->refx = cx; q->refy = cy; }
            float X = q->x + g->rc.left, Y = q->y + g->rc.top;
            int on = 0;
            for (int j = 0; j < g_nplats && !on; j++)
                if (g_plats[j].win == h && g_plats[j].x0 - 2 <= X && X <= g_plats[j].x1 + 2 && fabsf((float)g_plats[j].y - Y) < 3) on = 1;
            if (!on) bl_kill_splat(b, q);
        }
    }
}
static void gore_tick(int refreshed)
{
    static RPlat rp[MAX_PLATS];
    for (int i = 0; i < MAX_GORE; i++) {
        Gore *g = &g_gore[i];
        if (!g->used) continue;
        int n = 0;
        for (int k = 0; k < g_nplats; k++) {
            Plat *q = &g_plats[k];
            if (q->y <= g->rc.top + 2 || q->y >= g->rc.bottom - 2 || q->x1 < g->rc.left || q->x0 > g->rc.right) continue;
            rp[n].x0 = (float)(q->x0 - g->rc.left); rp[n].x1 = (float)(q->x1 - g->rc.left); rp[n].y = (float)(q->y - g->rc.top); rp[n].tag = q->win;
            n++;
        }
        bl_step(g->b, rp, n);
        if (refreshed) gore_track(g);
        int r[4];
        if (bl_draw(g->b, g->bits, r)) gore_present(g, r);
        if (bl_busy(g->b)) g->idle = 0;
        else if (++g->idle > 400) gore_free(g);       /* all dried up: give the memory back */
    }
}

/* ------------------------------------------------------------------ gunshots (made up on the spot, no sound files) */
static BYTE *g_snd[GUN_COUNT];
static void put16(BYTE *b, int v) { b[0] = (BYTE)v; b[1] = (BYTE)(v >> 8); }
static void put32(BYTE *b, DWORD v) { b[0] = (BYTE)v; b[1] = (BYTE)(v >> 8); b[2] = (BYTE)(v >> 16); b[3] = (BYTE)(v >> 24); }
static BYTE *make_bang(int kind)
{
    const int sr = 22050;
    float dur = kind == GUN_SHOTGUN ? 0.6f : kind == GUN_MACHINE ? 0.12f : 0.36f;
    float body = kind == GUN_SHOTGUN ? 7.5f : kind == GUN_MACHINE ? 34.0f : 13.0f;
    int n = (int)(sr * dur);
    BYTE *buf = (BYTE *)malloc(44 + (size_t)n * 2);
    if (!buf) return NULL;
    memcpy(buf, "RIFF", 4); put32(buf + 4, 36 + n * 2); memcpy(buf + 8, "WAVEfmt ", 8);
    put32(buf + 16, 16); put16(buf + 20, 1); put16(buf + 22, 1); put32(buf + 24, sr); put32(buf + 28, sr * 2);
    put16(buf + 32, 2); put16(buf + 34, 16); memcpy(buf + 36, "data", 4); put32(buf + 40, n * 2);
    uint32_t seed = 12345u + kind * 777u;
    float lp = 0, lp2 = 0;
    for (int i = 0; i < n; i++) {
        float t = i / (float)sr;
        seed = seed * 1664525u + 1013904223u;
        float nz = (float)((seed >> 9) & 0xFFFF) / 32768.0f - 1.0f;
        lp += (nz - lp) * 0.12f; lp2 += (lp - lp2) * 0.05f;
        float crack = nz * expf(-t * 140.0f);
        float boom = lp * expf(-t * body) * 1.6f + lp2 * expf(-t * body * 0.6f) * 3.0f;
        float thump = sinf(6.2832f * 58.0f * t) * expf(-t * 22.0f) * (kind == GUN_SHOTGUN ? 0.9f : 0.6f);
        float v = tanhf((0.7f * crack + boom + thump) * 1.4f) * 0.8f;
        if (i < 22) v *= i / 22.0f;
        if (i > n - 200) v *= (n - i) / 200.0f;
        put16(buf + 44 + i * 2, (int)(v * 32000));
    }
    return buf;
}
static void plat_evil_sound(int which) { PlaySoundW((LPCWSTR)(which ? EVIL_LASER : EVIL_VOICE), NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT); }
static void plat_shot_sound(int weapon)
{
    if (g_gun_sound && g_snd[weapon]) PlaySoundW((LPCWSTR)g_snd[weapon], NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}
/* bang: whoever is under the cursor gets hit */
static void fire(void)
{
    POINT c; GetCursorPos(&c);
    plat_shot_sound(g_weapon);
    Pet *p = pet_of(WindowFromPoint(c));
    if (p) shoot_pet(p, c.x, c.y);
}
static void stop_firing(void)
{
    HWND w = g_fire_wnd;
    g_firing = 0; g_fire_wnd = NULL;
    if (w && GetCapture() == w) ReleaseCapture();
}

/* ------------------------------------------------------------------ custom accessory pictures (GDI+, loaded on first use) */
typedef struct { UINT32 ver; void *dbg; BOOL nothread, nocodecs; } GpStartupIn;
typedef struct { UINT w, h; INT stride; INT fmt; void *scan0; UINT_PTR rsv; } GpBits;
typedef struct { INT x, y, w, h; } GpRectI;
int WINAPI GdiplusStartup(ULONG_PTR *token, const GpStartupIn *in, void *out);
int WINAPI GdipCreateBitmapFromFile(const WCHAR *file, void **bmp);
int WINAPI GdipGetImageWidth(void *img, UINT *w);
int WINAPI GdipGetImageHeight(void *img, UINT *h);
int WINAPI GdipBitmapLockBits(void *bmp, const GpRectI *rc, UINT flags, INT fmt, GpBits *d);
int WINAPI GdipBitmapUnlockBits(void *bmp, GpBits *d);
int WINAPI GdipDisposeImage(void *img);
static uint32_t *plat_load_image(const wchar_t *path, int *ow, int *oh)
{
    static int started, ok;
    if (!started) {
        started = 1;
        ULONG_PTR tok = 0; GpStartupIn in = { 1, NULL, FALSE, FALSE };
        ok = GdiplusStartup(&tok, &in, NULL) == 0;
    }
    if (!ok) return NULL;
    void *bmp = NULL;
    if (GdipCreateBitmapFromFile(path, &bmp) != 0 || !bmp) return NULL;
    UINT w = 0, h = 0; GdipGetImageWidth(bmp, &w); GdipGetImageHeight(bmp, &h);
    uint32_t *out = NULL;
    if (w > 0 && h > 0 && w <= 8192 && h <= 8192) {
        GpRectI rc = { 0, 0, (INT)w, (INT)h }; GpBits d;
        if (GdipBitmapLockBits(bmp, &rc, 1 /* read */, 0x000E200B /* 32bpp premultiplied ARGB */, &d) == 0) {
            out = (uint32_t *)malloc((size_t)w * h * 4);
            for (UINT y = 0; y < h; y++) memcpy(out + (size_t)y * w, (char *)d.scan0 + (ptrdiff_t)y * d.stride, (size_t)w * 4);
            GdipBitmapUnlockBits(bmp, &d);
        }
    }
    GdipDisposeImage(bmp);
    if (!out) return NULL;
    int W = (int)w, H = (int)h;
    if (W > 512 || H > 512) {                        /* keep it reasonable: longest side at most 512 px */
        double k = 512.0 / (W > H ? W : H);
        int dw = (int)(W * k + 0.5), dh = (int)(H * k + 0.5);
        if (dw < 1) dw = 1;
        if (dh < 1) dh = 1;
        Taps *tx = (Taps *)malloc(sizeof(Taps) * dw), *ty = (Taps *)malloc(sizeof(Taps) * dh);
        make_taps(W, dw, tx); make_taps(H, dh, ty);
        uint32_t *small = scale_img(out, W, H, dw, dh, tx, ty);
        free(out); free(tx); free(ty);
        out = small; W = dw; H = dh;
    }
    *ow = W; *oh = H;
    return out;
}
static void choose_custom_image(Pet *p)
{
    wchar_t file[MAX_PATH]; file[0] = 0;
    OPENFILENAMEW of; memset(&of, 0, sizeof(of));
    of.lStructSize = sizeof(of);
    of.lpstrFilter = L"Pictures (PNG, JPG, GIF, BMP)\0*.png;*.jpg;*.jpeg;*.gif;*.bmp\0All files\0*.*\0";
    of.lpstrFile = file; of.nMaxFile = MAX_PATH;
    of.lpstrTitle = L"Pick an accessory picture (a PNG with a transparent background looks best)";
    of.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&of)) return;
    if (!p->alive) return;
    if (!custom_set(p, file)) MessageBoxW(NULL, L"Couldn't open that picture.", L"Clockwise & family", MB_OK | MB_ICONWARNING);
}

/* ------------------------------------------------------------------ the right-click menu */
#define IDM_BRING_ALL 700
static HMENU gun_menu(void)
{
    HMENU g = CreatePopupMenu();
    AppendMenuW(g, MF_STRING | (g_gun ? MF_CHECKED : 0), IDM_GUN, L"Gun mode (click them to shoot)");
    AppendMenuW(g, MF_SEPARATOR, 0, NULL);
    for (int w = 0; w < GUN_COUNT; w++)
        AppendMenuW(g, MF_STRING | (g_weapon == w ? MF_CHECKED : 0), IDM_WEAPON + w, w == GUN_MACHINE ? L"Machine gun (hold the button)" : WEAPONS[w].name);
    AppendMenuW(g, MF_SEPARATOR, 0, NULL);
    AppendMenuW(g, MF_STRING | (g_gun_sound ? MF_CHECKED : 0), IDM_GUNSND, L"Gunshot sound");
    AppendMenuW(g, MF_STRING, IDM_CLEAN, L"Clean up the blood");
    AppendMenuW(g, MF_STRING, IDM_REVIVE_ALL, L"Revive and patch up everyone");
    return g;
}
/* ------------------------------------------------------------------ rope overlay: a click-through layered window sized to the ropes */
static HWND g_rope_wnd; static HDC g_rope_dc; static HBITMAP g_rope_dib, g_rope_old; static uint32_t *g_rope_bits; static int g_rope_cw, g_rope_ch;
static void plat_rope(int id, const int *xy, int n)
{
    if (id >= 0) { rope_store(id, xy, n); return; }
    int x0, y0, x1, y1;
    if (!rope_bbox(&x0, &y0, &x1, &y1)) { if (g_rope_wnd && IsWindowVisible(g_rope_wnd)) ShowWindow(g_rope_wnd, SW_HIDE); return; }
    int W = x1 - x0 + 1, H = y1 - y0 + 1;
    if (W < 1 || H < 1 || W > 8000 || H > 8000) return;
    if (!g_rope_wnd) {
        g_rope_wnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
                                     L"ClockwiseFamilyBlood", L"", WS_POPUP, x0, y0, W, H, NULL, NULL, g_inst, NULL);
        if (!g_rope_wnd) return;
        HDC sdc = GetDC(NULL); g_rope_dc = CreateCompatibleDC(sdc); ReleaseDC(NULL, sdc);
    }
    if (W > g_rope_cw || H > g_rope_ch) {                                 /* grow the picture */
        if (g_rope_dib) { SelectObject(g_rope_dc, g_rope_old); DeleteObject(g_rope_dib); }
        g_rope_cw = W + 64 > 1 ? W + 64 : W; g_rope_ch = H + 64;
        BITMAPINFO bi; memset(&bi, 0, sizeof(bi));
        bi.bmiHeader.biSize = sizeof(bi.bmiHeader); bi.bmiHeader.biWidth = g_rope_cw; bi.bmiHeader.biHeight = -g_rope_ch;
        bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
        void *bits = NULL; g_rope_dib = CreateDIBSection(g_rope_dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
        if (!g_rope_dib || !bits) { g_rope_dib = NULL; g_rope_cw = g_rope_ch = 0; return; }
        g_rope_bits = (uint32_t *)bits; g_rope_old = (HBITMAP)SelectObject(g_rope_dc, g_rope_dib);
    }
    memset(g_rope_bits, 0, (size_t)g_rope_cw * g_rope_ch * 4);
    for (int i = 0; i < ROPE_IDS; i++) if (g_rd[i].n > 0) rope_paint(g_rope_bits, g_rope_cw, g_rope_ch, x0, y0, g_rd[i].xy, g_rd[i].n, i);
    POINT dst = { x0, y0 }, src = { 0, 0 }; SIZE sz = { W, H };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    GdiFlush();
    UpdateLayeredWindow(g_rope_wnd, NULL, &dst, &sz, g_rope_dc, &src, 0, &bf, ULW_ALPHA);
    if (!IsWindowVisible(g_rope_wnd)) ShowWindow(g_rope_wnd, SW_SHOWNOACTIVATE);
}
static HMENU rope_menu(void)
{
    rope_note_click();
    HMENU m = CreatePopupMenu(); int any = 0;
    for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive && !g_pets[i].dead) { AppendMenuW(m, MF_STRING | (g_pets[i].rope ? MF_CHECKED : 0), IDM_ROPE + i, CHARS[i].name); any = 1; }
    if (!any) AppendMenuW(m, MF_STRING | MF_GRAYED, 0, L"Nobody is here");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    { HMENU ls = CreatePopupMenu(); for (int k = 0; k < ROPE_LENS; k++) AppendMenuW(ls, MF_STRING | (k == g_rope_k ? MF_CHECKED : 0), IDM_ROPE_LEN + k, ROPE_LEN_NAME[k]); AppendMenuW(m, MF_POPUP, (UINT_PTR)ls, L"Rope length"); }
    AppendMenuW(m, MF_STRING, IDM_ROPE_CLEAR, L"Untie everyone");
    return m;
}
static HMENU physics_menu(void)
{
    HMENU m = CreatePopupMenu();
    for (int g = 0; g < 5; g++) {
        HMENU s = CreatePopupMenu();
        for (int o = 0; o < 5 && SET_OPT[g][o]; o++) AppendMenuW(s, MF_STRING | (o == g_set_sel[g] ? MF_CHECKED : 0), IDM_SET + g * 10 + o, SET_OPT[g][o]);
        AppendMenuW(m, MF_POPUP, (UINT_PTR)s, SET_NAME[g]);
    }
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING | (g_cgrab ? MF_CHECKED : 0), IDM_CGRAB, L"Friends may grab the cursor");
    AppendMenuW(m, MF_STRING | (g_winmove ? MF_CHECKED : 0), IDM_WINMOVE, L"Friends may move windows");
    return m;
}
static HMENU accessories_menu(Pet *p)
{
    HMENU am = CreatePopupMenu(), cm = CreatePopupMenu();
    static const wchar_t *slot_title[SLOT_COUNT] = { L"Head", L"Face", L"Neck" };
    for (int sl = 0; sl < SLOT_COUNT; sl++) {
        if (sl) AppendMenuW(am, MF_SEPARATOR, 0, NULL);
        AppendMenuW(am, MF_STRING | MF_GRAYED, 0, slot_title[sl]);
        for (int i = 0; i < ACC_COUNT; i++)
            if (cw_acc[i].slot == sl)
                AppendMenuW(am, MF_STRING | (p->acc[sl] == i && !(p->cworn && p->cslot == sl) ? MF_CHECKED : 0), IDM_ACC + i, cw_acc[i].name);
    }
    AppendMenuW(am, MF_SEPARATOR, 0, NULL);
    AppendMenuW(cm, MF_STRING, IDM_CUSTOM_LOAD, p->cimg ? L"Choose a different image..." : L"Choose an image...");
    if (p->cimg) {
        AppendMenuW(cm, MF_SEPARATOR, 0, NULL);
        AppendMenuW(cm, MF_STRING | (p->cworn && p->cslot == SLOT_HEAD ? MF_CHECKED : 0), IDM_CSLOT + SLOT_HEAD, L"Wear it on the head");
        AppendMenuW(cm, MF_STRING | (p->cworn && p->cslot == SLOT_FACE ? MF_CHECKED : 0), IDM_CSLOT + SLOT_FACE, L"Wear it on the face");
        AppendMenuW(cm, MF_STRING | (p->cworn && p->cslot == SLOT_NECK ? MF_CHECKED : 0), IDM_CSLOT + SLOT_NECK, L"Wear it on the neck");
        AppendMenuW(cm, MF_SEPARATOR, 0, NULL);
        AppendMenuW(cm, MF_STRING | (p->csize == 0 ? MF_CHECKED : 0), IDM_CSIZE + 0, L"Small");
        AppendMenuW(cm, MF_STRING | (p->csize == 1 ? MF_CHECKED : 0), IDM_CSIZE + 1, L"Medium");
        AppendMenuW(cm, MF_STRING | (p->csize == 2 ? MF_CHECKED : 0), IDM_CSIZE + 2, L"Big");
        AppendMenuW(cm, MF_SEPARATOR, 0, NULL);
        AppendMenuW(cm, MF_STRING, IDM_CUSTOM_DEL, L"Remove custom image");
    }
    AppendMenuW(am, MF_POPUP, (UINT_PTR)cm, L"Custom image");
    AppendMenuW(am, MF_STRING | (p->evil ? MF_CHECKED : 0), IDM_EVIL, L"Evil Gotham");
    AppendMenuW(am, MF_STRING, IDM_ACC_CLEAR, L"Take everything off");
    return am;
}
static void show_menu(Pet *p)
{
    POINT pt; GetCursorPos(&pt);
    HMENU m = CreatePopupMenu(), sz = CreatePopupMenu(), fr = CreatePopupMenu();
    wchar_t buf[128];
    if (p && p->dead) {
        swprintf(buf, 128, L"%ls (down)", CHARS[p->who].name);
        AppendMenuW(m, MF_STRING | MF_GRAYED, 0, buf);
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        swprintf(buf, 128, L"Revive %ls", CHARS[p->who].name);
        AppendMenuW(m, MF_STRING | MF_DEFAULT, IDM_REVIVE, buf);
        AppendMenuW(m, MF_POPUP, (UINT_PTR)accessories_menu(p), L"Accessories");
    } else if (p) {
        AppendMenuW(m, MF_STRING | MF_GRAYED, 0, CHARS[p->who].name);
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        if (p->nwounds) { swprintf(buf, 128, L"Patch up %ls", CHARS[p->who].name); AppendMenuW(m, MF_STRING, IDM_PATCH, buf); }
        AppendMenuW(m, MF_STRING, IDM_SAY, L"Say something");
        AppendMenuW(m, MF_STRING, IDM_WAVE, L"Wave");
        AppendMenuW(m, MF_STRING, IDM_SIT, L"Sit down");
        AppendMenuW(m, MF_STRING, IDM_FOLLOW, L"Follow my cursor");
        AppendMenuW(m, MF_STRING, IDM_JUMP, L"Jump onto a window");
        AppendMenuW(m, MF_STRING, IDM_HANG, L"Hang from a window");
        AppendMenuW(m, MF_STRING, IDM_EDGE, L"Sit on a ledge");
        AppendMenuW(m, MF_STRING, IDM_CLIMB_UP, L"Climb a wall");
        AppendMenuW(m, MF_STRING, IDM_CLIMB_DOWN, L"Climb down and hang underneath");
        if (p->who == WHO_CLOCKWISE)
            AppendMenuW(m, MF_STRING, IDM_HEAD, p->set == SET_CLOCK ? L"Switch to teen head" : L"Switch to clock head");
        HMENU hm = CreatePopupMenu();
        int anyone = 0;
        for (int i = 0; i < WHO_COUNT; i++) {
            if (i == p->who || !g_pets[i].alive) continue;
            AppendMenuW(hm, MF_STRING, IDM_WITH + i, CHARS[i].name);
            anyone = 1;
        }
        if (!anyone) AppendMenuW(hm, MF_STRING | MF_GRAYED, 0, L"Nobody else is here (Bring a friend)");
        AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
        AppendMenuW(hm, MF_STRING, IDM_WITH_N + 2, L"With 2 people"); AppendMenuW(hm, MF_STRING, IDM_WITH_N + 3, L"With 3 people");
        AppendMenuW(hm, MF_STRING, IDM_WITH_N + 4, L"With 4 people"); AppendMenuW(hm, MF_STRING, IDM_WITH_N, L"With a lot of people");
        AppendMenuW(m, MF_POPUP, (UINT_PTR)hm, L"Hang out with");
        AppendMenuW(m, MF_POPUP, (UINT_PTR)accessories_menu(p), L"Accessories");
    }
    AppendMenuW(m, MF_POPUP, (UINT_PTR)gun_menu(), L"Gun");
    AppendMenuW(m, MF_POPUP, (UINT_PTR)rope_menu(), L"Rope on my cursor");
    AppendMenuW(m, MF_POPUP, (UINT_PTR)physics_menu(), L"Physics toys");
    int any = 0;
    for (int i = 0; i < WHO_COUNT; i++)
        if (!g_pets[i].alive) { AppendMenuW(fr, MF_STRING, IDM_BRING + i, CHARS[i].name); any = 1; }
    if (!any) AppendMenuW(fr, MF_STRING | MF_GRAYED, 0, L"Everyone's here");
    if (any) AppendMenuW(fr, MF_STRING, IDM_BRING_ALL, L"Bring all friends");
    AppendMenuW(m, MF_POPUP, (UINT_PTR)fr, L"Bring a friend");
    AppendMenuW(sz, MF_STRING | (g_size == SIZE_TINY ? MF_CHECKED : 0), IDM_TINY, L"Tiny");
    AppendMenuW(sz, MF_STRING | (g_size == SIZE_MEDIUM ? MF_CHECKED : 0), IDM_MEDIUM, L"Medium");
    AppendMenuW(sz, MF_STRING | (g_size == SIZE_BIG ? MF_CHECKED : 0), IDM_BIG, L"Big");
    AppendMenuW(m, MF_POPUP, (UINT_PTR)sz, L"Size");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    if (p) { swprintf(buf, 128, L"Bye %ls", CHARS[p->who].name); AppendMenuW(m, MF_STRING, IDM_BYE_ONE, buf); }
    if (p) AppendMenuW(m, MF_STRING | (default_who() == p->who ? MF_CHECKED : 0), IDM_MAKE_DEFAULT, L"Make default");
    if (p) AppendMenuW(m, MF_STRING, IDM_BYE_OTHERS, L"Bye friends (everyone but this one)");
    AppendMenuW(m, MF_STRING, IDM_BYE_ALL, L"Bye everyone (exit)");
    HWND owner = p ? PW(p)->wnd : g_ctl;
    SetForegroundWindow(owner);
    int cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY, pt.x, pt.y, 0, owner, NULL);
    PostMessageW(owner, WM_NULL, 0, 0);
    DestroyMenu(m);
    if (!cmd) return;
    if (cmd == IDM_CUSTOM_LOAD) { if (p) choose_custom_image(p); return; }
    if (cmd == IDM_BRING_ALL) { g_bring = 1; return; }
    handle_cmd(p, cmd);
}

/* ------------------------------------------------------------------ timing: physics at a fixed 60 Hz, behaviour every 30 ms */
static LARGE_INTEGER g_qpf;
static long long g_next, g_frame_q;
static double g_acc_tick;
static void run_frames(void)
{
    static int busy;
    if (busy) return;
    busy = 1;
    { static int r_was; int r = (GetAsyncKeyState('R') & 0x8000) ? 1 : 0; if (r && !r_was) rope_key(); r_was = r; }      /* R while holding a friend: tie him to a rope */
    LARGE_INTEGER now; QueryPerformanceCounter(&now);
    int guard = 0;
    while (now.QuadPart >= g_next && guard++ < 4 && !g_quit) {
        g_next += g_frame_q;
        g_acc_tick += FRAME_DT * 1000.0;
        int legacy = 0, refreshed = 0;
        if (g_acc_tick >= TICK_MS) { g_acc_tick -= TICK_MS; legacy = 1; }
        if (legacy) { refreshed = (++g_tick % 2) == 0; if (refreshed) refresh_plats(); }
        core_frame(legacy, refreshed);
        if (legacy) {
            gore_tick(refreshed);
            if (g_firing) {
                if (!g_gun || GetCapture() != g_fire_wnd) stop_firing();     /* button-up / lost capture also stop it */
                else if (WEAPONS[g_weapon].rate && ++g_fire_t % WEAPONS[g_weapon].rate == 0) fire();
            }
            if (g_tick % 70 == 0)                    /* stay on top of other always-on-top windows */
                for (int i = 0; i < WHO_COUNT; i++)
                    if (g_pets[i].alive && g_pets[i].pdat) SetWindowPos(PW(&g_pets[i])->wnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
    }
    if (now.QuadPart >= g_next) g_next = now.QuadPart + g_frame_q;     /* fell behind (sleep, heavy load): skip, don't spiral */
    busy = 0;
}

/* ------------------------------------------------------------------ input */
static LRESULT CALLBACK pet_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_NCCREATE) {
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW *)lp)->lpCreateParams);
        return DefWindowProcW(h, msg, wp, lp);
    }
    Pet *p = (Pet *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (!p || !p->alive) return DefWindowProcW(h, msg, wp, lp);
    POINT c; GetCursorPos(&c);
    switch (msg) {
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
        if (p->st == ST_BYE) return 0;
        if (g_gun) { g_firing = 1; g_fire_t = 0; g_fire_wnd = h; SetCapture(h); fire(); return 0; }
        if (msg == WM_LBUTTONDBLCLK && on_ground(p) && !p->rb_on) { pet_hop(p); return 0; }
        p->pressed = 1; p->down_x = c.x; p->down_y = c.y;
        SetCapture(h);
        if (p->rb_on && (p->st == ST_FALL || p->st == ST_RAGDOLL || p->st == ST_WHANG || p->st == ST_EDGE)) begin_drag(p);   /* caught in mid-air */
        return 0;
    case WM_MOUSEMOVE:
        if (p->pressed && !p->dragging) { if (abs(c.x - p->down_x) + abs(c.y - p->down_y) > 6) begin_drag(p); }
        else if (!p->pressed) rub(p, c.x, c.y);
        return 0;
    case WM_LBUTTONUP:
        if (g_firing) { stop_firing(); return 0; }
        if (p->dragging) end_drag(p);
        else if (p->pressed) poke(p);
        p->pressed = 0;
        if (GetCapture() == h) ReleaseCapture();
        return 0;
    case WM_CAPTURECHANGED:
        if (g_fire_wnd == h) { g_firing = 0; g_fire_wnd = NULL; }
        if (p->dragging) end_drag(p);
        p->pressed = 0;
        return 0;
    case WM_RBUTTONUP:
        if (p->st != ST_BYE) show_menu(p);
        return 0;
    case WM_SETCURSOR:
        SetCursor(LoadCursor(NULL, g_gun ? IDC_CROSS : p->dragging ? IDC_SIZEALL : IDC_HAND));
        return TRUE;
    case WM_DPICHANGED:
        return 0;
    case WM_CLOSE:
        begin_bye(p);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static void tray_add(void)
{
    memset(&g_nid, 0, sizeof(g_nid));
    g_nid.cbSize = sizeof(g_nid);
    g_nid.hWnd = g_ctl; g_nid.uID = 1;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAY;
    g_nid.hIcon = (HICON)LoadImageW(g_inst, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    wcscpy(g_nid.szTip, L"Clockwise & family - right-click for friends or to say bye");
    Shell_NotifyIconW(NIM_ADD, &g_nid);
}

static LRESULT CALLBACK ctl_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_TIMER:
        if (wp == TIMER_ID) run_frames();           /* keeps them moving while a menu or a dialog is open */
        return 0;
    case WM_TRAY:
        if (lp == WM_RBUTTONUP || lp == WM_CONTEXTMENU) show_menu(NULL);
        else if (lp == WM_LBUTTONUP)
            for (int i = 0; i < WHO_COUNT; i++)
                if (g_pets[i].alive && on_ground(&g_pets[i])) { end_inter(&g_pets[i]); set_state(&g_pets[i], ST_WAVE, 54); }
        return 0;
    case WM_QUERYENDSESSION:
        return TRUE;
    case WM_ENDSESSION:
        if (wp) Shell_NotifyIconW(NIM_DELETE, &g_nid);
        return 0;
    case WM_DESTROY:
        KillTimer(h, TIMER_ID);
        Shell_NotifyIconW(NIM_DELETE, &g_nid);
        PostQuitMessage(0);
        return 0;
    default:
        if (msg == g_taskbar_created && g_taskbar_created) { tray_add(); return 0; }
    }
    return DefWindowProcW(h, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE prev, LPSTR cmd, int show)
{
    (void)prev; (void)cmd; (void)show;
    g_inst = hi;
    g_pid = GetCurrentProcessId();
    srand((unsigned)(GetTickCount() ^ (GetCurrentProcessId() << 8)));
    bl_seed_state ^= GetTickCount() * 2654435761u;
    settings_init();
    timeBeginPeriod(1);
    for (int k = 0; k < GUN_COUNT; k++) g_snd[k] = make_bang(k);

    WNDCLASSEXW wc; memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = pet_proc;
    wc.style = CS_DBLCLKS;
    wc.hInstance = hi;
    wc.hCursor = LoadCursor(NULL, IDC_HAND);
    wc.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(1));
    wc.lpszClassName = L"ClockwiseFamilyPet";
    RegisterClassExW(&wc);
    WNDCLASSEXW wb = wc;
    wb.lpfnWndProc = DefWindowProcW; wb.style = 0; wb.lpszClassName = L"ClockwiseFamilyBubble";
    RegisterClassExW(&wb);
    WNDCLASSEXW wg = wb;
    wg.lpszClassName = L"ClockwiseFamilyBlood";
    RegisterClassExW(&wg);
    WNDCLASSEXW wk = wb;
    wk.lpfnWndProc = ctl_proc; wk.lpszClassName = L"ClockwiseFamilyCtl";
    RegisterClassExW(&wk);

    g_ctl = CreateWindowExW(WS_EX_TOOLWINDOW, wk.lpszClassName, L"Clockwise & family", WS_POPUP, 0, 0, 0, 0, NULL, NULL, hi, NULL);
    if (!g_ctl) return 1;
    g_taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");
    tray_add();

    if (!load_art()) {
        MessageBoxW(NULL, L"The built-in art is missing or damaged. Please download Clockwise.exe again.", L"Clockwise & family", MB_OK | MB_ICONINFORMATION);
        return 0;
    }
    core_init();
    if (ini_get(L"General", L"size", -1) < 0) g_size = SIZE_BIG;    /* Big until another size is picked */
    refresh_plats();
    spawn(default_who(), NULL);

    QueryPerformanceFrequency(&g_qpf);
    g_frame_q = g_qpf.QuadPart / 60;
    LARGE_INTEGER now; QueryPerformanceCounter(&now); g_next = now.QuadPart;
    SetTimer(g_ctl, TIMER_ID, 15, NULL);

    MSG msg;
    while (!g_quit) {
        QueryPerformanceCounter(&now);
        long long wait = g_next - now.QuadPart;
        DWORD ms = wait > 0 ? (DWORD)((wait * 1000 + g_qpf.QuadPart - 1) / g_qpf.QuadPart) : 0;
        MsgWaitForMultipleObjectsEx(0, NULL, ms, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { g_quit = 1; break; }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!g_quit) run_frames();
    }
    for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive) despawn(&g_pets[i]);
    Shell_NotifyIconW(NIM_DELETE, &g_nid);
    timeEndPeriod(1);
    return 0;
}
