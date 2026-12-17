/*
 * Clockwise & family -- desktop pets for Linux (X11, and Wayland through XWayland).
 * This file is only the Linux side: windows, drawing, speech bubbles, menus, input, timing, the blood layer.
 * Everything the pets DO lives in src/core.h, shared with the Windows and macOS builds -- so Linux now has the same
 * friends (including Trey), behaviour, physics, gun mode and cursor grabbing as the other two.
 *
 *   Right-click a pet for the menu. Click = poke, drag = pick up (throw by letting go mid-swing),
 *   rub over the head = pet, double-click = hop.
 *   Settings are saved in ~/.config/clockwise-family/settings.ini.
 *   Usage: ./Clockwise [tiny|medium|big] [--scale=F]
 *
 * Needs a compositor (almost every desktop has one) for smooth edges; without one the pets are drawn with
 * hard-edged shaped windows instead.
 * Gunshots play through paplay / pw-play / aplay; "Custom image" takes a PNG (file dialog from zenity or kdialog).
 * Not supported here (yet): the tray icon (use the right-click menu on a pet).
 */
#define _GNU_SOURCE
#include <stdint.h>
#include <unistd.h>
#include <time.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <fcntl.h>
typedef unsigned long Window;          /* the X11 type too: other apps' windows and ours */
#define CW_CURSOR_GRAB 1
#define CW_ROPE 1
#define CW_ROPE_RASTER 1
#include "core.h"                      /* before the X headers: they #define names such as None and Status */

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <X11/extensions/shape.h>
#include <X11/Xft/Xft.h>

/* ------------------------------------------------------------------ X connection */
static Display *dpy;
static int scr_n;
static Window root_win;
static Visual *vis32;                  /* 32-bit ARGB visual */
static Colormap cmap32;
static int g_comp;                     /* a compositing manager is running */
static GC gc32;
static Atom a_opacity, a_client_stack, a_workarea, a_wm_state, a_state_hidden, a_net_type, a_type_desktop, a_type_dock,
            a_wm_name_net, a_frame_ext, a_gtk_ext;
static int g_quit;
static int g_firing, g_fire_t, g_fire_who = -1;

static int x_error(Display *d, XErrorEvent *e) { (void)d; (void)e; return 0; }     /* windows come and go */

/* ------------------------------------------------------------------ text helpers */
static void wc2u8(const wchar_t *w, char *o, int cap, XftFont *f)
{
    int n = 0;
    for (; *w && n < cap - 5; w++) {
        unsigned c = (unsigned)*w;
        if (f && c >= 0x80 && !XftCharExists(dpy, f, c)) {
            if (c == 0x2665) { o[n++] = '<'; o[n++] = '3'; }
            continue;
        }
        if (c < 0x80) o[n++] = (char)c;
        else if (c < 0x800) { o[n++] = (char)(0xC0 | (c >> 6)); o[n++] = (char)(0x80 | (c & 63)); }
        else if (c < 0x10000) { o[n++] = (char)(0xE0 | (c >> 12)); o[n++] = (char)(0x80 | ((c >> 6) & 63)); o[n++] = (char)(0x80 | (c & 63)); }
        else { o[n++] = (char)(0xF0 | (c >> 18)); o[n++] = (char)(0x80 | ((c >> 12) & 63)); o[n++] = (char)(0x80 | ((c >> 6) & 63)); o[n++] = (char)(0x80 | (c & 63)); }
    }
    o[n] = 0;
}
static int text_w(XftFont *f, const char *s, int len)
{
    XGlyphInfo e; XftTextExtentsUtf8(dpy, f, (const FcChar8 *)s, len, &e); return e.xOff;
}

/* ------------------------------------------------------------------ settings (tiny key=value file) */
static char g_ini_path[512];
static struct { char k[96]; char v[300]; } g_kv[96]; static int g_nkv;
static void kv_key(const wchar_t *sec, const wchar_t *key, char *o)
{
    char a[64], b[64]; wc2u8(sec, a, 64, NULL); wc2u8(key, b, 64, NULL); snprintf(o, 96, "%s.%s", a, b);
}
static void ini_save(void)
{
    if (!g_ini_path[0]) return;
    FILE *f = fopen(g_ini_path, "w"); if (!f) return;
    for (int i = 0; i < g_nkv; i++) fprintf(f, "%s=%s\n", g_kv[i].k, g_kv[i].v);
    fclose(f);
}
static void ini_load(void)
{
    const char *home = getenv("HOME"), *xdg = getenv("XDG_CONFIG_HOME");
    char dir[400];
    if (xdg && *xdg) snprintf(dir, sizeof dir, "%s/clockwise-family", xdg);
    else if (home) snprintf(dir, sizeof dir, "%s/.config/clockwise-family", home);
    else return;
    char cmd[420]; snprintf(cmd, sizeof cmd, "%s", dir);
    for (char *p = cmd + 1; *p; p++) if (*p == '/') { *p = 0; mkdir(cmd, 0755); *p = '/'; }
    mkdir(cmd, 0755);
    snprintf(g_ini_path, sizeof g_ini_path, "%s/settings.ini", dir);
    FILE *f = fopen(g_ini_path, "r"); if (!f) return;
    char line[420];
    while (fgets(line, sizeof line, f) && g_nkv < 96) {
        char *eq = strchr(line, '='); if (!eq) continue;
        *eq = 0; char *v = eq + 1; v[strcspn(v, "\r\n")] = 0;
        snprintf(g_kv[g_nkv].k, 96, "%s", line); snprintf(g_kv[g_nkv].v, 300, "%s", v); g_nkv++;
    }
    fclose(f);
}
static const char *kv_find(const char *k) { for (int i = 0; i < g_nkv; i++) if (!strcmp(g_kv[i].k, k)) return g_kv[i].v; return NULL; }
static void kv_set(const char *k, const char *v)
{
    for (int i = 0; i < g_nkv; i++) if (!strcmp(g_kv[i].k, k)) { snprintf(g_kv[i].v, 300, "%s", v); ini_save(); return; }
    if (g_nkv < 96) { snprintf(g_kv[g_nkv].k, 96, "%s", k); snprintf(g_kv[g_nkv].v, 300, "%s", v); g_nkv++; ini_save(); }
}
static int ini_get(const wchar_t *sec, const wchar_t *key, int def)
{
    char k[96]; kv_key(sec, key, k); const char *v = kv_find(k); return v ? atoi(v) : def;
}
static void ini_put(const wchar_t *sec, const wchar_t *key, int v)
{
    char k[96], b[32]; kv_key(sec, key, k); snprintf(b, sizeof b, "%d", v); kv_set(k, b);
}
static void ini_gets(const wchar_t *sec, const wchar_t *key, wchar_t *out, int cap)
{
    char k[96]; kv_key(sec, key, k); const char *v = kv_find(k); int n = 0;
    if (v) for (; v[n] && n < cap - 1; n++) out[n] = (unsigned char)v[n];
    out[n] = 0;
}
static void ini_puts(const wchar_t *sec, const wchar_t *key, const wchar_t *val)
{
    char k[96], b[300]; kv_key(sec, key, k); wc2u8(val, b, 300, NULL); kv_set(k, b);
}

/* ------------------------------------------------------------------ windows we draw */
typedef struct {
    Window wnd, bub;
    uint32_t *bits; int w, h, x, y; int mapped, opa;      /* the pet's picture and place */
    uint32_t *bbits; int bw, bh, bmapped, bopa;            /* its speech bubble */
} PetWin;
#define PW(p) ((PetWin *)(p)->pdat)

static Window make_win(void)
{
    XSetWindowAttributes at;
    at.override_redirect = True; at.background_pixel = 0; at.border_pixel = 0; at.colormap = cmap32;
    at.event_mask = ButtonPressMask;
    return XCreateWindow(dpy, root_win, 0, 0, 10, 10, 0, 32, InputOutput, vis32,
                         CWOverrideRedirect | CWBackPixel | CWBorderPixel | CWColormap | CWEventMask, &at);
}
static void set_opacity(Window w, int *cache, int alpha)
{
    if (alpha < 0) alpha = 0;
    if (alpha > 255) alpha = 255;
    if (*cache == alpha + 1) return;
    *cache = alpha + 1;
    if (alpha >= 255) XDeleteProperty(dpy, w, a_opacity);
    else { unsigned long v = (unsigned long)alpha * 0x01010101UL; XChangeProperty(dpy, w, a_opacity, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&v, 1); }
}
/* clicks only land on visible pixels (and without a compositor the window is cut to the same outline) */
static void set_shape(Window w, const uint32_t *bits, int W, int H, int click_through)
{
    int rb = (W + 7) / 8;
    unsigned char *m = (unsigned char *)calloc((size_t)rb * H, 1);
    if (!m) return;
    if (!click_through || !g_comp)
        for (int y = 0; y < H; y++) {
            const uint32_t *s = bits + (size_t)y * W; unsigned char *r = m + (size_t)y * rb;
            for (int x = 0; x < W; x++) if ((s[x] >> 24) > 60) r[x >> 3] |= (unsigned char)(1u << (x & 7));
        }
    Pixmap pm = XCreateBitmapFromData(dpy, root_win, (char *)m, (unsigned)W, (unsigned)H);
    free(m);
    if (!pm) return;
    if (click_through) XShapeCombineRectangles(dpy, w, ShapeInput, 0, 0, NULL, 0, ShapeSet, Unsorted);
    else XShapeCombineMask(dpy, w, ShapeInput, 0, 0, pm, ShapeSet);
    if (!g_comp) XShapeCombineMask(dpy, w, ShapeBounding, 0, 0, pm, ShapeSet);
    XFreePixmap(dpy, pm);
}
static void put_bits(Window w, uint32_t *bits, int W, int H, int sx, int sy, int sw, int sh)
{
    XImage *im = XCreateImage(dpy, vis32, 32, ZPixmap, 0, (char *)bits, (unsigned)W, (unsigned)H, 32, W * 4);
    if (!im) return;
    XPutImage(dpy, w, gc32, im, sx, sy, sx, sy, (unsigned)sw, (unsigned)sh);
    im->data = NULL; XDestroyImage(im);
}

static void plat_present(Pet *p, const uint32_t *bits, int W, int H, int x, int y, int alpha)
{
    PetWin *w = PW(p);
    if (!w || W <= 0 || H <= 0) return;
    if (W != w->w || H != w->h) w->bits = (uint32_t *)realloc(w->bits, (size_t)W * H * 4);
    memcpy(w->bits, bits, (size_t)W * H * 4);
    int resized = W != w->w || H != w->h;
    w->w = W; w->h = H; w->x = x; w->y = y;
    XMoveResizeWindow(dpy, w->wnd, x, y, (unsigned)W, (unsigned)H);
    (void)resized;
    set_shape(w->wnd, w->bits, W, H, 0);
    set_opacity(w->wnd, &w->opa, alpha);
    put_bits(w->wnd, w->bits, W, H, 0, 0, W, H);
    if (!w->mapped) { XMapRaised(dpy, w->wnd); w->mapped = 1; }
}
static void plat_move(Pet *p, int x, int y)
{
    PetWin *w = PW(p);
    if (!w) return;
    w->x = x; w->y = y;
    XMoveWindow(dpy, w->wnd, x, y);
    set_opacity(w->wnd, &w->opa, p->alpha);
}

/* ------------------------------------------------------------------ speech bubbles */
static void plat_bubble_place(Pet *p)
{
    PetWin *w = PW(p);
    if (!w || p->b_life <= 0 || !w->bbits) return;
    double hx, hy; head_center(p, &hx, &hy);
    hy -= FS(p)->head_top10 * 0.1 * p->s;
    int x = (int)lround(hx - p->b_w / 2.0), y = (int)lround(hy - p->b_h - 2 * p->s);
    if (x < p->work_l) x = p->work_l;
    if (x + p->b_w > p->work_r) x = p->work_r - p->b_w;
    if (y < p->work_t) y = p->work_t;
    XMoveWindow(dpy, w->bub, x, y);
    set_opacity(w->bub, &w->bopa, p->alpha);
}
static void plat_bubble_hide(Pet *p) { PetWin *w = PW(p); if (w && w->bmapped) { XUnmapWindow(dpy, w->bub); w->bmapped = 0; } }
static unsigned shift_of(unsigned long m) { unsigned s = 0; while (m && !(m & 1)) { m >>= 1; s++; } return s; }
static void plat_say(Pet *p, const wchar_t *text, int ticks)
{
    PetWin *w = PW(p);
    if (!w) return;
    static XftFont *font; static int font_px;
    double fs = g_size < 0.9 ? 0.9 : (g_size > 1.2 ? 1.2 : g_size), k = 1.0;
    int px = (int)lround(13.0 * fs * k); if (px < 9) px = 9;
    if (!font || font_px != px) {
        if (font) XftFontClose(dpy, font);
        char nm[64]; snprintf(nm, sizeof nm, "Sans:pixelsize=%d:weight=demibold", px);
        font = XftFontOpenName(dpy, scr_n, nm);
        if (!font) font = XftFontOpenName(dpy, scr_n, "Sans");
        if (!font) return;
        font_px = px;
    }
    char u8[600]; wc2u8(text, u8, sizeof u8, font);
    /* word wrap at ~190 px */
    char lines[16][240]; int nl = 0, lw[16], maxlw = 0;
    char cur[240] = ""; int have = 0;
    char *dup = strdup(u8), *save = NULL;
    for (char *tok = strtok_r(dup, " ", &save); tok && nl < 15; tok = strtok_r(NULL, " ", &save)) {
        char trial[480]; snprintf(trial, sizeof trial, "%s%s%s", cur, have ? " " : "", tok);
        if (have && text_w(font, trial, (int)strlen(trial)) > (int)(190 * k)) {
            snprintf(lines[nl], 240, "%s", cur); lw[nl] = text_w(font, cur, (int)strlen(cur)); nl++;
            snprintf(cur, sizeof cur, "%s", tok);
        } else snprintf(cur, sizeof cur, "%s", trial);
        have = 1;
    }
    free(dup);
    snprintf(lines[nl], 240, "%s", cur); lw[nl] = text_w(font, cur, (int)strlen(cur)); nl++;
    for (int i = 0; i < nl; i++) if (lw[i] > maxlw) maxlw = lw[i];
    int fh = font->ascent + font->descent;
    int padx = (int)lround(10 * k), pady = (int)lround(5 * k), tail = (int)lround(9 * k), m = 2;
    int bw = maxlw + 2 * padx, bh = nl * fh + 2 * pady;
    if (bw < (int)(34 * k)) bw = (int)(34 * k);
    int W = bw + 2 * m, H = bh + tail + 2 * m;
    int depth = DefaultDepth(dpy, scr_n);
    Visual *dv = DefaultVisual(dpy, scr_n);
    Pixmap pm = XCreatePixmap(dpy, root_win, (unsigned)W, (unsigned)H, (unsigned)depth);
    GC gc = XCreateGC(dpy, pm, 0, NULL);
    XSetForeground(dpy, gc, WhitePixel(dpy, scr_n)); XFillRectangle(dpy, pm, gc, 0, 0, (unsigned)W, (unsigned)H);
    XftDraw *d = XftDrawCreate(dpy, pm, dv, DefaultColormap(dpy, scr_n));
    XftColor col; XRenderColor rc = { 0x2222, 0x1e1e, 0x2a2a, 0xffff };
    XftColorAllocValue(dpy, dv, DefaultColormap(dpy, scr_n), &rc, &col);
    for (int i = 0; i < nl; i++)
        XftDrawStringUtf8(d, &col, font, m + padx + (bw - 2 * padx - lw[i]) / 2, m + pady + font->ascent + i * fh, (const FcChar8 *)lines[i], (int)strlen(lines[i]));
    XftColorFree(dpy, dv, DefaultColormap(dpy, scr_n), &col);
    XftDrawDestroy(d);
    XImage *xi = XGetImage(dpy, pm, 0, 0, (unsigned)W, (unsigned)H, AllPlanes, ZPixmap);
    XFreeGC(dpy, gc); XFreePixmap(dpy, pm);
    if (!xi) return;
    free(w->bbits);
    w->bbits = (uint32_t *)malloc((size_t)W * H * 4);
    unsigned rs = shift_of(dv->red_mask), gs = shift_of(dv->green_mask), bs = shift_of(dv->blue_mask);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            unsigned long px2 = XGetPixel(xi, x, y);
            unsigned r = (unsigned)((px2 & dv->red_mask) >> rs) & 255, g = (unsigned)((px2 & dv->green_mask) >> gs) & 255, b = (unsigned)((px2 & dv->blue_mask) >> bs) & 255;
            w->bbits[(size_t)y * W + x] = 0xFF000000u | (r << 16) | (g << 8) | b;
        }
    XDestroyImage(xi);
    bubble_shape(w->bbits, W, H, m, bw, bh, k);
    w->bw = W; w->bh = H;
    p->b_w = W; p->b_h = H; p->b_life = ticks * 3;     /* bubbles stay up three times as long */
    XResizeWindow(dpy, w->bub, (unsigned)W, (unsigned)H);
    set_shape(w->bub, w->bbits, W, H, 1);
    put_bits(w->bub, w->bbits, W, H, 0, 0, W, H);
    plat_bubble_place(p);
    if (!w->bmapped) { XMapRaised(dpy, w->bub); w->bmapped = 1; } else XRaiseWindow(dpy, w->bub);
}

/* ------------------------------------------------------------------ pet windows */
static void plat_pet_create(Pet *p)
{
    PetWin *w = (PetWin *)calloc(1, sizeof(PetWin));
    p->pdat = w;
    w->wnd = make_win(); w->bub = make_win();
    XSelectInput(dpy, w->bub, 0);
    p->wnd = w->wnd; p->bub = w->bub;
}
static void plat_pet_destroy(Pet *p)
{
    PetWin *w = PW(p);
    if (!w) return;
    if (g_fire_who == p->who) { g_firing = 0; g_fire_who = -1; }
    XDestroyWindow(dpy, w->wnd); XDestroyWindow(dpy, w->bub);
    free(w->bits); free(w->bbits); free(w); p->pdat = NULL;
    XFlush(dpy);
}
static void plat_quit(void) { g_quit = 1; }

/* his screen: the whole X screen (all monitors together); the work area comes from the window manager */
static int g_wa[4];
static void read_workarea(void)
{
    int sw = DisplayWidth(dpy, scr_n), sh = DisplayHeight(dpy, scr_n);
    g_wa[0] = 0; g_wa[1] = 0; g_wa[2] = sw; g_wa[3] = sh;
    Atom act; int fmt; unsigned long n, left; unsigned char *d = NULL;
    if (XGetWindowProperty(dpy, root_win, a_workarea, 0, 4, False, XA_CARDINAL, &act, &fmt, &n, &left, &d) == Success && d && n >= 4) {
        long *v = (long *)d;
        if (v[2] > 100 && v[3] > 100) { g_wa[0] = (int)v[0]; g_wa[1] = (int)v[1]; g_wa[2] = (int)(v[0] + v[2]); g_wa[3] = (int)(v[1] + v[3]); }
    }
    if (d) XFree(d);
}
static void plat_pet_monitor(Pet *p)
{
    p->dpi_k = 1;
    p->work_l = g_wa[0]; p->work_t = g_wa[1]; p->work_r = g_wa[2]; p->work_b = g_wa[3];
    p->mon_l = 0; p->mon_t = 0; p->mon_r = DisplayWidth(dpy, scr_n); p->mon_b = DisplayHeight(dpy, scr_n);
}

/* ------------------------------------------------------------------ other apps' windows */
static int prop_cards(Window w, Atom prop, long out[4])
{
    Atom act; int fmt; unsigned long n, left; unsigned char *v = NULL; int ok = 0;
    if (XGetWindowProperty(dpy, w, prop, 0, 4, False, XA_CARDINAL, &act, &fmt, &n, &left, &v) == Success && v && n >= 4) {
        for (int i = 0; i < 4; i++) out[i] = ((long *)v)[i];
        ok = 1;
    }
    if (v) XFree(v);
    return ok;
}
static int win_hidden(Window w)
{
    Atom act; int fmt; unsigned long n, left; unsigned char *st = NULL; int hid = 0;
    if (XGetWindowProperty(dpy, w, a_wm_state, 0, 32, False, XA_ATOM, &act, &fmt, &n, &left, &st) == Success && st) {
        for (unsigned long i = 0; i < n; i++) if (((Atom *)st)[i] == a_state_hidden) hid = 1;
        XFree(st);
    }
    return hid;
}
static int win_rect(Window w, int *x0, int *yt, int *x1, int *yb)
{
    XWindowAttributes at;
    if (!w || !XGetWindowAttributes(dpy, w, &at) || at.map_state != IsViewable || win_hidden(w)) return 0;
    int wx, wy; Window child;
    if (!XTranslateCoordinates(dpy, w, root_win, 0, 0, &wx, &wy, &child)) return 0;
    *x0 = wx; *x1 = wx + at.width; *yt = wy; *yb = wy + at.height;
    long fe[4];
    if (prop_cards(w, a_gtk_ext, fe)) { *x0 += (int)fe[0]; *x1 -= (int)fe[1]; *yt += (int)fe[2]; *yb -= (int)fe[3]; }       /* invisible shadow margin */
    else if (prop_cards(w, a_frame_ext, fe)) { *x0 -= (int)fe[0]; *x1 += (int)fe[1]; *yt -= (int)fe[2]; *yb += (int)fe[3]; } /* title bar */
    return 1;
}
static int win_has_title(Window w)
{
    Atom act; int fmt; unsigned long n, left; unsigned char *b = NULL; int r = 0;
    if (XGetWindowProperty(dpy, w, a_wm_name_net, 0, 16, False, AnyPropertyType, &act, &fmt, &n, &left, &b) == Success && b) { r = n > 0 && b[0]; XFree(b); }
    if (r) return 1;
    char *name = NULL;
    if (XFetchName(dpy, w, &name) && name) { r = name[0] != 0; XFree(name); }
    return r;
}
static int win_is_desktop(Window w)
{
    Atom act; int fmt; unsigned long n, left; unsigned char *pr = NULL; int bad = 0;
    if (XGetWindowProperty(dpy, w, a_net_type, 0, 16, False, XA_ATOM, &act, &fmt, &n, &left, &pr) == Success && pr) {
        for (unsigned long i = 0; i < n; i++) if (((Atom *)pr)[i] == a_type_desktop || ((Atom *)pr)[i] == a_type_dock) bad = 1;
        XFree(pr);
    }
    return bad;
}
static int is_ours(Window w)
{
    for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive && g_pets[i].pdat && (PW(&g_pets[i])->wnd == w || PW(&g_pets[i])->bub == w)) return 1;
    return 0;
}
static void plat_win_nudge(Window w, int dx, int dy, int dw, int dh)
{
    int x0, yt, x1, yb;
    if (!win_rect(w, &x0, &yt, &x1, &yb)) return;
    XEvent e; memset(&e, 0, sizeof e);                      /* ask the window manager; static gravity = client coordinates */
    e.xclient.type = ClientMessage; e.xclient.window = w; e.xclient.format = 32;
    e.xclient.message_type = XInternAtom(dpy, "_NET_MOVERESIZE_WINDOW", False);
    e.xclient.data.l[0] = 10 | (((dx || dy) ? 3 : 0) << 8) | (((dw || dh) ? 12 : 0) << 8) | (2 << 12);
    e.xclient.data.l[1] = x0 + dx; e.xclient.data.l[2] = yt + dy; e.xclient.data.l[3] = x1 - x0 + dw; e.xclient.data.l[4] = yb - yt + dh;
    XSendEvent(dpy, root_win, False, SubstructureRedirectMask | SubstructureNotifyMask, &e);
}
static void refresh_plats(void)
{
    plats_begin();
    read_workarea();
    work_l = g_wa[0]; work_t = g_wa[1]; work_r = g_wa[2]; work_b = g_wa[3];
    Atom act; int fmt; unsigned long n = 0, left; unsigned char *d = NULL;
    if (XGetWindowProperty(dpy, root_win, a_client_stack, 0, 1024, False, XA_WINDOW, &act, &fmt, &n, &left, &d) != Success || !d) return;
    Window *ws = (Window *)d;
    for (unsigned long i = n; i-- > 0;) {                          /* the list is bottom to top: walk it top first */
        Window w = ws[i];
        int x0, yt, x1, yb;
        if (is_ours(w) || !win_rect(w, &x0, &yt, &x1, &yb) || x1 - x0 < 40 || yb - yt < 30) continue;
        int is_plat = !win_is_desktop(w) && win_has_title(w) && x1 - x0 >= 120 && yb - yt >= 80 &&
                      x0 < work_r && x1 > work_l && yt < work_b && yb > work_t;
        plats_window(w, x0, yt, x1, yb, is_plat);
    }
    XFree(d);
}

/* ------------------------------------------------------------------ pointer */
static int pointer_state(int *x, int *y)
{
    Window r, c; int rx, ry, wx, wy; unsigned m = 0;
    XQueryPointer(dpy, root_win, &r, &c, &rx, &ry, &wx, &wy, &m);
    if (x) *x = rx;
    if (y) *y = ry;
    return (int)m;
}
static void pointer_pos(int *x, int *y) { pointer_state(x, y); }
static void cursor_warp(int x, int y) { XWarpPointer(dpy, None, root_win, 0, 0, 0, 0, x, y); XFlush(dpy); }
static int mouse_buttons(void) { return pointer_state(NULL, NULL) & (Button1Mask | Button2Mask | Button3Mask); }

static int pet_opaque_at(Pet *p, int x, int y)
{
    PetWin *w = PW(p);
    if (!w || !w->bits) return 0;
    int ix = x - w->x, iy = y - w->y;
    if (ix < 0 || iy < 0 || ix >= w->w || iy >= w->h) return 0;
    return (w->bits[(size_t)iy * w->w + ix] >> 24) > 60;
}
static Pet *pet_at(int x, int y)
{
    for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive && pet_opaque_at(&g_pets[i], x, y)) return &g_pets[i];
    return NULL;
}

/* ------------------------------------------------------------------ blood layer: one click-through window per work area (needs a compositor) */
typedef struct { int used, idle, x, y, w, h; Window wnd; uint32_t *bits; Blood *b; int mapped; } Gore;
#define MAX_GORE 4
static Gore g_gore[MAX_GORE];
static void gore_free(Gore *g)
{
    if (!g->used) return;
    XDestroyWindow(dpy, g->wnd); free(g->bits); free(g->b);
    memset(g, 0, sizeof(*g));
}
static Gore *gore_for(Pet *p)
{
    if (!g_comp) return NULL;
    int x = p->work_l, y = p->work_t, w = p->work_r - p->work_l, h = p->work_b - p->work_t;
    for (int i = 0; i < MAX_GORE; i++)
        if (g_gore[i].used && g_gore[i].x == x && g_gore[i].y == y && g_gore[i].w == w && g_gore[i].h == h) { g_gore[i].idle = 0; return &g_gore[i]; }
    for (int i = 0; i < MAX_GORE; i++) {
        Gore *g = &g_gore[i];
        if (g->used || w <= 0 || h <= 0) continue;
        g->bits = (uint32_t *)calloc((size_t)w * h, 4);
        g->b = (Blood *)malloc(sizeof(Blood));
        if (!g->bits || !g->b) { free(g->bits); free(g->b); memset(g, 0, sizeof(*g)); return NULL; }
        bl_init(g->b, w, h, (float)p->s);
        g->b->dirty = 0;
        g->x = x; g->y = y; g->w = w; g->h = h; g->used = 1;
        g->wnd = make_win();
        XSelectInput(dpy, g->wnd, 0);
        XMoveResizeWindow(dpy, g->wnd, x, y, (unsigned)w, (unsigned)h);
        XShapeCombineRectangles(dpy, g->wnd, ShapeInput, 0, 0, NULL, 0, ShapeSet, Unsorted);
        return g;
    }
    return NULL;
}
static Blood *plat_blood(Pet *p, float *ox, float *oy)
{
    Gore *g = gore_for(p);
    if (!g) return NULL;
    *ox = (float)g->x; *oy = (float)g->y;
    return g->b;
}
static void plat_blood_release(Pet *p) { for (int i = 0; i < MAX_GORE; i++) if (g_gore[i].used) bl_release(g_gore[i].b, p); }
static void plat_blood_clear(void) { for (int i = 0; i < MAX_GORE; i++) if (g_gore[i].used) bl_clear(g_gore[i].b); }
static void gore_track(Gore *g)        /* stains on a window move with it and go when it closes */
{
    Blood *b = g->b;
    void *done[48]; int nd = 0;
    for (int i = 0; i < BL_MAXS; i++) {
        BSplat *sp = &b->sp[i];
        if (!sp->used || !sp->tag) continue;
        void *tag = sp->tag;
        int seen = 0;
        for (int k = 0; k < nd; k++) if (done[k] == tag) seen = 1;
        if (seen) continue;
        if (nd < 48) done[nd++] = tag;
        int x0, yt, x1, yb;
        if (!win_rect((Window)tag, &x0, &yt, &x1, &yb)) { bl_drop_tag(b, tag); continue; }
        float cx = (float)(x0 - g->x), cy = (float)(yt - g->y), dx = 0, dy = 0;
        int have = 0;
        for (int k = 0; k < BL_MAXS && !have; k++)
            if (b->sp[k].used && b->sp[k].tag == tag && !isnan(b->sp[k].refx)) { dx = cx - b->sp[k].refx; dy = cy - b->sp[k].refy; have = 1; }
        if (have && (fabsf(dx) > 0.5f || fabsf(dy) > 0.5f)) bl_move_tag(b, tag, dx, dy);
        for (int k = 0; k < BL_MAXS; k++) {
            BSplat *q = &b->sp[k];
            if (!q->used || q->tag != tag) continue;
            if (isnan(q->refx)) { q->refx = cx; q->refy = cy; }
            float X = q->x + g->x, Y = q->y + g->y;
            int on = 0;
            for (int j = 0; j < g_nplats && !on; j++)
                if (g_plats[j].win == (Window)tag && g_plats[j].x0 - 2 <= X && X <= g_plats[j].x1 + 2 && fabsf((float)g_plats[j].y - Y) < 3) on = 1;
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
            if (q->y <= g->y + 2 || q->y >= g->y + g->h - 2 || q->x1 < g->x || q->x0 > g->x + g->w) continue;
            rp[n].x0 = (float)(q->x0 - g->x); rp[n].x1 = (float)(q->x1 - g->x); rp[n].y = (float)(q->y - g->y); rp[n].tag = (void *)q->win;
            n++;
        }
        bl_step(g->b, rp, n);
        if (refreshed) gore_track(g);
        int r[4];
        if (bl_draw(g->b, g->bits, r)) {
            if (!g->mapped) { XMapWindow(dpy, g->wnd); g->mapped = 1; XLowerWindow(dpy, g->wnd); }
            int x0 = r[0] < 0 ? 0 : r[0], y0 = r[1] < 0 ? 0 : r[1], x1 = r[2] > g->w ? g->w : r[2], y1 = r[3] > g->h ? g->h : r[3];
            if (x1 > x0 && y1 > y0) put_bits(g->wnd, g->bits, g->w, g->h, x0, y0, x1 - x0, y1 - y0);
        }
        if (bl_busy(g->b)) g->idle = 0;
        else if (++g->idle > 400) gore_free(g);
    }
}

/* ------------------------------------------------------------------ gunshots: made up on the spot, played through paplay / pw-play / aplay */
#include <signal.h>
#include <sys/wait.h>
static char g_snd_path[GUN_COUNT][160];
static void put16(unsigned char *b, int v) { b[0] = (unsigned char)v; b[1] = (unsigned char)(v >> 8); }
static void put32(unsigned char *b, uint32_t v) { b[0] = (unsigned char)v; b[1] = (unsigned char)(v >> 8); b[2] = (unsigned char)(v >> 16); b[3] = (unsigned char)(v >> 24); }
static int make_bang_file(int kind, const char *path)
{
    const int sr = 22050;
    float dur = kind == GUN_SHOTGUN ? 0.6f : kind == GUN_MACHINE ? 0.12f : 0.36f;
    float body = kind == GUN_SHOTGUN ? 7.5f : kind == GUN_MACHINE ? 34.0f : 13.0f;
    int n = (int)(sr * dur);
    unsigned char *buf = (unsigned char *)malloc(44 + (size_t)n * 2);
    if (!buf) return 0;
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
    FILE *f = fopen(path, "wb"); int ok = 0;
    if (f) { ok = fwrite(buf, 1, 44 + (size_t)n * 2, f) == 44 + (size_t)n * 2; fclose(f); }
    free(buf);
    return ok;
}
static void sound_init(void)
{
    signal(SIGCHLD, SIG_IGN);                                           /* players are fire-and-forget */
    const char *rt = getenv("XDG_RUNTIME_DIR");
    for (int k = 0; k < GUN_COUNT; k++) {
        snprintf(g_snd_path[k], sizeof(g_snd_path[k]), "%s/clockwise-%ld-%d.wav", (rt && *rt) ? rt : "/tmp", (long)getuid(), k);
        if (!make_bang_file(k, g_snd_path[k])) g_snd_path[k][0] = 0;
    }
}
static void sound_cleanup(void) { for (int k = 0; k < GUN_COUNT; k++) if (g_snd_path[k][0]) unlink(g_snd_path[k]); }
static void plat_evil_sound(int which)
{
    char path[256]; const char *rt = getenv("XDG_RUNTIME_DIR");
    snprintf(path, sizeof path, "%s/clockwise-%ld-evil%d.wav", (rt && *rt) ? rt : "/tmp", (long)getuid(), which);
    if (access(path, R_OK) != 0) {
        FILE *f = fopen(path, "wb"); if (!f) return;
        fwrite(which ? EVIL_LASER : EVIL_VOICE, 1, which ? sizeof EVIL_LASER : sizeof EVIL_VOICE, f); fclose(f);
    }
    if (fork() != 0) return;
    int nul = open("/dev/null", O_WRONLY);
    if (nul >= 0) { dup2(nul, 1); dup2(nul, 2); }
    execlp("paplay", "paplay", path, (char *)NULL);
    execlp("pw-play", "pw-play", path, (char *)NULL);
    execlp("aplay", "aplay", "-q", path, (char *)NULL);
    _exit(0);
}
static void plat_shot_sound(int weapon)
{
    static unsigned last;
    if (!g_gun_sound || weapon < 0 || weapon >= GUN_COUNT || !g_snd_path[weapon][0]) return;
    if (g_tick - last < 2) return;                                      /* the machine gun must not fork 30 players a second */
    last = g_tick;
    pid_t c = fork();
    if (c != 0) return;
    int nul = open("/dev/null", O_WRONLY);
    if (nul >= 0) { dup2(nul, 1); dup2(nul, 2); }
    execlp("paplay", "paplay", g_snd_path[weapon], (char *)NULL);
    execlp("pw-play", "pw-play", g_snd_path[weapon], (char *)NULL);
    execlp("aplay", "aplay", "-q", g_snd_path[weapon], (char *)NULL);
    _exit(0);
}

/* ------------------------------------------------------------------ custom accessory pictures: PNG, decoded with the inflate we already have */
static size_t u32be(const unsigned char *p) { return ((size_t)p[0] << 24) | ((size_t)p[1] << 16) | ((size_t)p[2] << 8) | p[3]; }
static int paeth(int a, int b, int c) { int p = a + b - c, pa = abs(p - a), pb = abs(p - b), pc = abs(p - c); return pa <= pb && pa <= pc ? a : pb <= pc ? b : c; }
static uint32_t *decode_png(const unsigned char *d, size_t n, int *ow, int *oh)
{
    static const unsigned char sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    if (n < 33 || memcmp(d, sig, 8)) return NULL;
    size_t pos = 8, idat_n = 0, plt_n = 0;
    unsigned w = 0, h = 0; int depth = 0, ctype = -1, interlace = 0;
    unsigned char pal[256 * 3], trns[256]; memset(trns, 255, sizeof(trns));
    unsigned char *z = (unsigned char *)malloc(n);
    if (!z) return NULL;
    while (pos + 12 <= n) {
        size_t len = u32be(d + pos); const unsigned char *t = d + pos + 4, *c = d + pos + 8;
        if (pos + 12 + len > n) break;
        if (!memcmp(t, "IHDR", 4) && len >= 13) { w = (unsigned)u32be(c); h = (unsigned)u32be(c + 4); depth = c[8]; ctype = c[9]; interlace = c[12]; }
        else if (!memcmp(t, "PLTE", 4)) { plt_n = len / 3 > 256 ? 256 : len / 3; memcpy(pal, c, plt_n * 3); }
        else if (!memcmp(t, "tRNS", 4) && ctype == 3) memcpy(trns, c, len > 256 ? 256 : len);
        else if (!memcmp(t, "IDAT", 4)) { memcpy(z + idat_n, c, len); idat_n += len; }
        else if (!memcmp(t, "IEND", 4)) break;
        pos += 12 + len;
    }
    int chans = ctype == 0 ? 1 : ctype == 2 ? 3 : ctype == 3 ? 1 : ctype == 4 ? 2 : ctype == 6 ? 4 : 0;
    if (!chans || interlace || !w || !h || w > 8192 || h > 8192 || idat_n < 3 || (depth != 1 && depth != 2 && depth != 4 && depth != 8 && depth != 16)) { free(z); return NULL; }
    size_t bpp = (size_t)(chans * depth + 7) / 8, stride = ((size_t)w * chans * depth + 7) / 8;
    unsigned long rawlen = (unsigned long)(stride + 1) * h, slen = (unsigned long)idat_n - 2;
    unsigned char *raw = (unsigned char *)malloc(rawlen);
    if (!raw) { free(z); return NULL; }
    int bad = puff(raw, &rawlen, z + 2, &slen) != 0 || rawlen != (unsigned long)(stride + 1) * h;
    free(z);
    if (bad) { free(raw); return NULL; }
    for (unsigned y = 0; y < h; y++) {                                  /* undo the row filters */
        unsigned char *r = raw + (size_t)y * (stride + 1) + 1, *up = y ? r - (stride + 1) : NULL, f = r[-1];
        for (size_t i = 0; i < stride; i++) {
            int a = i >= bpp ? r[i - bpp] : 0, b = up ? up[i] : 0, c = (up && i >= bpp) ? up[i - bpp] : 0;
            r[i] = (unsigned char)(r[i] + (f == 1 ? a : f == 2 ? b : f == 3 ? (a + b) / 2 : f == 4 ? paeth(a, b, c) : 0));
        }
    }
    uint32_t *out = (uint32_t *)malloc((size_t)w * h * 4);
    if (!out) { free(raw); return NULL; }
    int maxv = (1 << (depth > 8 ? 8 : depth)) - 1;
    for (unsigned y = 0; y < h; y++) {
        const unsigned char *r = raw + (size_t)y * (stride + 1) + 1;
        for (unsigned x = 0; x < w; x++) {
            int v[4] = { 0, 0, 0, 255 };
            if (depth == 8 || depth == 16) { int st = depth / 8; for (int k = 0; k < chans; k++) v[k] = r[((size_t)x * chans + k) * st]; }
            else { size_t bit = (size_t)x * depth; v[0] = (r[bit / 8] >> (8 - depth - (bit % 8))) & maxv; }
            int R, G, B, A = 255;
            if (ctype == 3) { int i = v[0] < (int)plt_n ? v[0] : 0; R = pal[i * 3]; G = pal[i * 3 + 1]; B = pal[i * 3 + 2]; A = trns[v[0] & 255]; }
            else if (ctype == 0) { R = G = B = depth < 8 ? v[0] * 255 / maxv : v[0]; }
            else if (ctype == 4) { R = G = B = v[0]; A = v[1]; }
            else { R = v[0]; G = v[1]; B = v[2]; if (ctype == 6) A = v[3]; }
            out[(size_t)y * w + x] = ((uint32_t)A << 24) | ((uint32_t)(R * A / 255) << 16) | ((uint32_t)(G * A / 255) << 8) | (uint32_t)(B * A / 255);
        }
    }
    free(raw);
    *ow = (int)w; *oh = (int)h;
    return out;
}
static uint32_t *plat_load_image(const wchar_t *path, int *ow, int *oh)
{
    char pc[1024]; int k = 0;
    for (const wchar_t *c = path; *c && k < 1000; c++) {                /* wide path -> UTF-8 */
        unsigned u = (unsigned)*c;
        if (u < 0x80) pc[k++] = (char)u;
        else if (u < 0x800) { pc[k++] = (char)(0xC0 | (u >> 6)); pc[k++] = (char)(0x80 | (u & 63)); }
        else if (u < 0x10000) { pc[k++] = (char)(0xE0 | (u >> 12)); pc[k++] = (char)(0x80 | ((u >> 6) & 63)); pc[k++] = (char)(0x80 | (u & 63)); }
        else { pc[k++] = (char)(0xF0 | (u >> 18)); pc[k++] = (char)(0x80 | ((u >> 12) & 63)); pc[k++] = (char)(0x80 | ((u >> 6) & 63)); pc[k++] = (char)(0x80 | (u & 63)); }
    }
    pc[k] = 0;
    FILE *f = fopen(pc, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    if (sz < 33 || sz > (64L << 20)) { fclose(f); return NULL; }
    unsigned char *d = (unsigned char *)malloc((size_t)sz);
    if (!d || fread(d, 1, (size_t)sz, f) != (size_t)sz) { free(d); fclose(f); return NULL; }
    fclose(f);
    int W, H; uint32_t *img = decode_png(d, (size_t)sz, &W, &H);
    free(d);
    if (!img) return NULL;
    if (W > 512 || H > 512) {                                           /* longest side at most 512 px: box average */
        double kk = 512.0 / (W > H ? W : H);
        int dw = (int)(W * kk + 0.5), dh = (int)(H * kk + 0.5); if (dw < 1) dw = 1; if (dh < 1) dh = 1;
        uint32_t *sm = (uint32_t *)malloc((size_t)dw * dh * 4);
        if (!sm) { free(img); return NULL; }
        for (int y = 0; y < dh; y++) {
            int y0 = (int)((double)y * H / dh), y1 = (int)((double)(y + 1) * H / dh); if (y1 <= y0) y1 = y0 + 1; if (y1 > H) y1 = H;
            for (int x = 0; x < dw; x++) {
                int x0 = (int)((double)x * W / dw), x1 = (int)((double)(x + 1) * W / dw); if (x1 <= x0) x1 = x0 + 1; if (x1 > W) x1 = W;
                unsigned long a = 0, r = 0, g = 0, b = 0, c = 0;
                for (int yy = y0; yy < y1; yy++) for (int xx = x0; xx < x1; xx++) { uint32_t q = img[(size_t)yy * W + xx]; a += q >> 24; r += (q >> 16) & 255; g += (q >> 8) & 255; b += q & 255; c++; }
                sm[(size_t)y * dw + x] = ((uint32_t)(a / c) << 24) | ((uint32_t)(r / c) << 16) | ((uint32_t)(g / c) << 8) | (uint32_t)(b / c);
            }
        }
        free(img); img = sm; W = dw; H = dh;
    }
    *ow = W; *oh = H;
    return img;
}
/* a file dialog from zenity or kdialog (whichever is installed); returns 1 and fills path (UTF-8) if a file was picked */
static int run_picker(const char *cmd, char *out, int cap)
{
    FILE *f = popen(cmd, "r");
    if (!f) return 0;
    out[0] = 0;
    if (!fgets(out, cap, f)) out[0] = 0;
    int rc = pclose(f);
    size_t n = strlen(out); while (n && (out[n - 1] == '\n' || out[n - 1] == '\r')) out[--n] = 0;
    return rc == 0 && n > 0;
}
static void choose_custom_image(Pet *p)
{
    char path[1024];
    int got = 0, have_tool = 0;
    if (system("command -v zenity >/dev/null 2>&1") == 0) {
        have_tool = 1;
        got = run_picker("zenity --file-selection --title='Pick an accessory picture (PNG, transparent background looks best)' --file-filter='PNG pictures | *.png *.PNG' 2>/dev/null", path, sizeof(path));
    } else if (system("command -v kdialog >/dev/null 2>&1") == 0) {
        have_tool = 1;
        got = run_picker("kdialog --title 'Pick an accessory picture (PNG)' --getopenfilename \"$HOME\" '*.png|PNG pictures' 2>/dev/null", path, sizeof(path));
    }
    if (!have_tool) { say(p, L"i need zenity or kdialog installed to pick a picture", 90); return; }
    if (!got || !p->alive) return;
    wchar_t wp[300]; int k = 0;
    for (const unsigned char *c = (const unsigned char *)path; *c && k < 258;) {          /* UTF-8 -> wide */
        unsigned u = *c++;
        if (u >= 0xF0 && c[0] && c[1] && c[2]) { u = ((u & 7) << 18) | ((c[0] & 63) << 12) | ((c[1] & 63) << 6) | (c[2] & 63); c += 3; }
        else if (u >= 0xE0 && c[0] && c[1]) { u = ((u & 15) << 12) | ((c[0] & 63) << 6) | (c[1] & 63); c += 2; }
        else if (u >= 0xC0 && c[0]) { u = ((u & 31) << 6) | (c[0] & 63); c += 1; }
        wp[k++] = (wchar_t)u;
    }
    wp[k] = 0;
    if (!custom_set(p, wp)) say(p, L"i can only open PNG pictures here, sorry", 90);
}

/* ------------------------------------------------------------------ the right-click menu (drawn by us) */
typedef struct Menu Menu;
typedef struct { wchar_t t[96]; int cmd, chk, kind; Menu *sub; } MItem;     /* kind: 0 item, 1 label, 2 separator, 3 submenu */
struct Menu { MItem it[48]; int n; };
static Menu g_mpool[32]; static int g_mn;
#define IDM_BRING_ALL 700
static Menu *mnew(void) { if (g_mn >= 32) g_mn = 31; Menu *m = &g_mpool[g_mn++]; m->n = 0; return m; }
static void madd(Menu *m, int kind, const wchar_t *t, int cmd, int chk, Menu *sub)
{
    if (m->n >= 48) return;
    MItem *i = &m->it[m->n++];
    i->kind = kind; i->cmd = cmd; i->chk = chk; i->sub = sub;
    wcsncpy(i->t, t ? t : L"", 95); i->t[95] = 0;
}
#define ITEM(m, t, c, k) madd(m, 0, t, c, k, NULL)
#define LABEL(m, t) madd(m, 1, t, 0, 0, NULL)
#define SEP(m) madd(m, 2, NULL, 0, 0, NULL)
#define SUB(m, t, s) madd(m, 3, t, 0, 0, s)

static Menu *gun_menu(void)
{
    Menu *g = mnew();
    ITEM(g, L"Gun mode (click them to shoot)", IDM_GUN, g_gun);
    SEP(g);
    for (int w = 0; w < GUN_COUNT; w++) ITEM(g, w == GUN_MACHINE ? L"Machine gun (hold the button)" : WEAPONS[w].name, IDM_WEAPON + w, g_weapon == w);
    SEP(g);
    ITEM(g, L"Gunshot sound", IDM_GUNSND, g_gun_sound);
    ITEM(g, L"Clean up the blood", IDM_CLEAN, 0);
    ITEM(g, L"Revive and patch up everyone", IDM_REVIVE_ALL, 0);
    return g;
}
/* ------------------------------------------------------------------ rope overlay: a click-through ARGB window sized to the ropes (needs a compositor) */
static Window g_rope_wnd; static int g_rope_map; static uint32_t *g_rope_bits; static int g_rope_cap;
static void plat_rope(int id, const int *xy, int n)
{
    if (id >= 0) { rope_store(id, xy, n); return; }
    int x0, y0, x1, y1;
    if (!g_comp) return;
    if (!rope_bbox(&x0, &y0, &x1, &y1)) { if (g_rope_map) { XUnmapWindow(dpy, g_rope_wnd); g_rope_map = 0; } return; }
    int W = x1 - x0 + 1, H = y1 - y0 + 1;
    if (W < 1 || H < 1 || W > 8000 || H > 8000) return;
    if (!g_rope_wnd) {
        g_rope_wnd = make_win(); XSelectInput(dpy, g_rope_wnd, 0);
        XShapeCombineRectangles(dpy, g_rope_wnd, ShapeInput, 0, 0, NULL, 0, ShapeSet, Unsorted);
    }
    if (W * H > g_rope_cap) { free(g_rope_bits); g_rope_cap = W * H + 20000; g_rope_bits = (uint32_t *)malloc((size_t)g_rope_cap * 4); if (!g_rope_bits) { g_rope_cap = 0; return; } }
    memset(g_rope_bits, 0, (size_t)W * H * 4);
    for (int i = 0; i < ROPE_IDS; i++) if (g_rd[i].n > 0) rope_paint(g_rope_bits, W, H, x0, y0, g_rd[i].xy, g_rd[i].n, i);
    XMoveResizeWindow(dpy, g_rope_wnd, x0, y0, (unsigned)W, (unsigned)H);
    if (!g_rope_map) { XMapRaised(dpy, g_rope_wnd); g_rope_map = 1; }
    put_bits(g_rope_wnd, g_rope_bits, W, H, 0, 0, W, H);
}
static Menu *rope_menu(void)
{
    rope_note_click();
    Menu *m = mnew(); int any = 0;
    for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive && !g_pets[i].dead) { ITEM(m, CHARS[i].name, IDM_ROPE + i, g_pets[i].rope); any = 1; }
    if (!any) LABEL(m, L"Nobody is here");
    SEP(m);
    { Menu *ls = mnew(); for (int k = 0; k < ROPE_LENS; k++) ITEM(ls, ROPE_LEN_NAME[k], IDM_ROPE_LEN + k, k == g_rope_k); SUB(m, L"Rope length", ls); }
    ITEM(m, L"Untie everyone", IDM_ROPE_CLEAR, 0);
    return m;
}
static Menu *physics_menu(void)
{
    Menu *m = mnew();
    for (int g = 0; g < 5; g++) {
        Menu *s = mnew();
        for (int o = 0; o < 5 && SET_OPT[g][o]; o++) ITEM(s, SET_OPT[g][o], IDM_SET + g * 10 + o, o == g_set_sel[g]);
        SUB(m, SET_NAME[g], s);
    }
    SEP(m);
    ITEM(m, L"Friends may grab the cursor", IDM_CGRAB, g_cgrab);
    ITEM(m, L"Friends may move windows", IDM_WINMOVE, g_winmove);
    return m;
}
static Menu *accessories_menu(Pet *p)
{
    Menu *am = mnew();
    const wchar_t *slot_title[] = { L"Head", L"Face", L"Neck" };
    for (int sl = 0; sl < SLOT_COUNT; sl++) {
        if (sl) SEP(am);
        LABEL(am, slot_title[sl]);
        for (int i = 0; i < ACC_COUNT; i++)
            if (cw_acc[i].slot == sl) ITEM(am, cw_acc[i].name, IDM_ACC + i, p->acc[sl] == i);
    }
    SEP(am);
    Menu *cm = mnew();
    ITEM(cm, p->cimg ? L"Choose a different image..." : L"Choose an image (PNG)...", IDM_CUSTOM_LOAD, 0);
    if (p->cimg) {
        SEP(cm);
        ITEM(cm, L"Wear it on the head", IDM_CSLOT + SLOT_HEAD, p->cworn && p->cslot == SLOT_HEAD);
        ITEM(cm, L"Wear it on the face", IDM_CSLOT + SLOT_FACE, p->cworn && p->cslot == SLOT_FACE);
        ITEM(cm, L"Wear it on the neck", IDM_CSLOT + SLOT_NECK, p->cworn && p->cslot == SLOT_NECK);
        SEP(cm);
        ITEM(cm, L"Small", IDM_CSIZE + 0, p->csize == 0);
        ITEM(cm, L"Medium", IDM_CSIZE + 1, p->csize == 1);
        ITEM(cm, L"Big", IDM_CSIZE + 2, p->csize == 2);
        SEP(cm);
        ITEM(cm, L"Remove custom image", IDM_CUSTOM_DEL, 0);
    }
    SUB(am, L"Custom image", cm);
    ITEM(am, L"Evil Gotham", IDM_EVIL, p->evil);
    ITEM(am, L"Take everything off", IDM_ACC_CLEAR, 0);
    return am;
}
static Menu *build_menu(Pet *p)
{
    g_mn = 0;
    Menu *m = mnew(), *sz = mnew(), *fr = mnew();
    wchar_t buf[128];
    if (p && p->dead) {
        swprintf(buf, 128, L"%ls (down)", CHARS[p->who].name); LABEL(m, buf);
        SEP(m);
        swprintf(buf, 128, L"Revive %ls", CHARS[p->who].name); ITEM(m, buf, IDM_REVIVE, 0);
        SUB(m, L"Accessories", accessories_menu(p));
    } else if (p) {
        LABEL(m, CHARS[p->who].name);
        SEP(m);
        if (p->nwounds) { swprintf(buf, 128, L"Patch up %ls", CHARS[p->who].name); ITEM(m, buf, IDM_PATCH, 0); }
        ITEM(m, L"Say something", IDM_SAY, 0);
        ITEM(m, L"Wave", IDM_WAVE, 0);
        ITEM(m, L"Sit down", IDM_SIT, 0);
        ITEM(m, L"Follow my cursor", IDM_FOLLOW, 0);
        ITEM(m, L"Jump onto a window", IDM_JUMP, 0);
        ITEM(m, L"Hang from a window", IDM_HANG, 0);
        ITEM(m, L"Sit on a ledge", IDM_EDGE, 0);
        ITEM(m, L"Climb a wall", IDM_CLIMB_UP, 0);
        ITEM(m, L"Climb down and hang underneath", IDM_CLIMB_DOWN, 0);
        if (p->who == WHO_CLOCKWISE) ITEM(m, p->set == SET_CLOCK ? L"Switch to teen head" : L"Switch to clock head", IDM_HEAD, 0);
        Menu *hm = mnew();
        int anyone = 0;
        for (int i = 0; i < WHO_COUNT; i++) {
            if (i == p->who || !g_pets[i].alive) continue;
            ITEM(hm, CHARS[i].name, IDM_WITH + i, 0);
            anyone = 1;
        }
        if (!anyone) LABEL(hm, L"Nobody else is here (Bring a friend)");
        SEP(hm);
        ITEM(hm, L"With 2 people", IDM_WITH_N + 2, 0); ITEM(hm, L"With 3 people", IDM_WITH_N + 3, 0);
        ITEM(hm, L"With 4 people", IDM_WITH_N + 4, 0); ITEM(hm, L"With a lot of people", IDM_WITH_N, 0);
        SUB(m, L"Hang out with", hm);
        SUB(m, L"Accessories", accessories_menu(p));
    }
    SUB(m, L"Gun", gun_menu());
    SUB(m, L"Rope on my cursor", rope_menu());
    SUB(m, L"Physics toys", physics_menu());
    int any = 0;
    for (int i = 0; i < WHO_COUNT; i++) if (!g_pets[i].alive) { ITEM(fr, CHARS[i].name, IDM_BRING + i, 0); any = 1; }
    if (!any) LABEL(fr, L"Everyone's here");
    else { SEP(fr); ITEM(fr, L"Bring all friends", IDM_BRING_ALL, 0); }
    SUB(m, L"Bring a friend", fr);
    ITEM(sz, L"Tiny", IDM_TINY, g_size == SIZE_TINY);
    ITEM(sz, L"Medium", IDM_MEDIUM, g_size == SIZE_MEDIUM);
    ITEM(sz, L"Big", IDM_BIG, g_size == SIZE_BIG);
    SUB(m, L"Size", sz);
    SEP(m);
    if (p) { swprintf(buf, 128, L"Bye %ls", CHARS[p->who].name); ITEM(m, buf, IDM_BYE_ONE, 0); }
    if (p) ITEM(m, L"Make default", IDM_MAKE_DEFAULT, default_who() == p->who);
    if (p) ITEM(m, L"Bye friends (everyone but this one)", IDM_BYE_OTHERS, 0);
    ITEM(m, L"Bye everyone (exit)", IDM_BYE_ALL, 0);
    return m;
}

#define MH 24
#define SH 9
typedef struct { Window w; Menu *m; int x, y, wd, ht, hover; XftDraw *d; } Level;
static Level g_lv[5]; static int g_nlv;
static XftFont *g_mfont;
static int item_h(MItem *i) { return i->kind == 2 ? SH : MH; }
static void level_draw(Level *l)
{
    Visual *dv = DefaultVisual(dpy, scr_n); Colormap cm = DefaultColormap(dpy, scr_n);
    XRenderColor bg = { 0xf4f4, 0xf4f4, 0xf6f6, 0xffff }, fg = { 0x1c1c, 0x1c1c, 0x2020, 0xffff }, hi = { 0x3535, 0x8484, 0xe4e4, 0xffff },
                 wh = { 0xffff, 0xffff, 0xffff, 0xffff }, gr = { 0x7f7f, 0x7f7f, 0x8484, 0xffff }, ln = { 0xd0d0, 0xd0d0, 0xd6d6, 0xffff };
    XftColor cbg, cfg, chi, cwh, cgr, cln;
    XftColorAllocValue(dpy, dv, cm, &bg, &cbg); XftColorAllocValue(dpy, dv, cm, &fg, &cfg); XftColorAllocValue(dpy, dv, cm, &hi, &chi);
    XftColorAllocValue(dpy, dv, cm, &wh, &cwh); XftColorAllocValue(dpy, dv, cm, &gr, &cgr); XftColorAllocValue(dpy, dv, cm, &ln, &cln);
    XftDrawRect(l->d, &cbg, 0, 0, (unsigned)l->wd, (unsigned)l->ht);
    int y = 0;
    for (int i = 0; i < l->m->n; i++) {
        MItem *it = &l->m->it[i];
        int h = item_h(it);
        if (it->kind == 2) XftDrawRect(l->d, &cln, 8, y + h / 2, (unsigned)l->wd - 16, 1);
        else {
            int on = l->hover == i && (it->kind == 0 || it->kind == 3);
            if (on) XftDrawRect(l->d, &chi, 2, y, (unsigned)l->wd - 4, (unsigned)h);
            char u[300]; wc2u8(it->t, u, sizeof u, g_mfont);
            XftColor *tc = on ? &cwh : (it->kind == 1 ? &cgr : &cfg);
            if (it->chk) XftDrawStringUtf8(l->d, tc, g_mfont, 8, y + (h + g_mfont->ascent - g_mfont->descent) / 2, (const FcChar8 *)"\xe2\x9c\x93", 3);
            XftDrawStringUtf8(l->d, tc, g_mfont, 24, y + (h + g_mfont->ascent - g_mfont->descent) / 2, (const FcChar8 *)u, (int)strlen(u));
            if (it->kind == 3) XftDrawStringUtf8(l->d, tc, g_mfont, l->wd - 16, y + (h + g_mfont->ascent - g_mfont->descent) / 2, (const FcChar8 *)">", 1);
        }
        y += h;
    }
    XftColorFree(dpy, dv, cm, &cbg); XftColorFree(dpy, dv, cm, &cfg); XftColorFree(dpy, dv, cm, &chi);
    XftColorFree(dpy, dv, cm, &cwh); XftColorFree(dpy, dv, cm, &cgr); XftColorFree(dpy, dv, cm, &cln);
}
static void level_open(Menu *m, int x, int y, int parent_x0, int parent_x1)
{
    if (g_nlv >= 5) return;
    Level *l = &g_lv[g_nlv];
    int wd = 120, ht = 0;
    for (int i = 0; i < m->n; i++) {
        char u[300]; wc2u8(m->it[i].t, u, sizeof u, g_mfont);
        int tw = text_w(g_mfont, u, (int)strlen(u)) + 52;
        if (tw > wd) wd = tw;
        ht += item_h(&m->it[i]);
    }
    int sw = DisplayWidth(dpy, scr_n), sh = DisplayHeight(dpy, scr_n);
    if (parent_x1 >= 0 && x + wd > sw) x = parent_x0 - wd;              /* submenu: flip to the left */
    if (x + wd > sw) x = sw - wd;
    if (x < 0) x = 0;
    if (y + ht > sh) y = sh - ht;
    if (y < 0) y = 0;
    XSetWindowAttributes at; at.override_redirect = True; at.background_pixel = WhitePixel(dpy, scr_n); at.border_pixel = BlackPixel(dpy, scr_n);
    at.event_mask = ExposureMask;
    l->w = XCreateWindow(dpy, root_win, x, y, (unsigned)wd, (unsigned)ht, 1, CopyFromParent, InputOutput, CopyFromParent,
                         CWOverrideRedirect | CWBackPixel | CWBorderPixel | CWEventMask, &at);
    l->m = m; l->x = x; l->y = y; l->wd = wd; l->ht = ht; l->hover = -1;
    l->d = XftDrawCreate(dpy, l->w, DefaultVisual(dpy, scr_n), DefaultColormap(dpy, scr_n));
    XMapRaised(dpy, l->w);
    g_nlv++;
}
static void level_close_to(int n)
{
    while (g_nlv > n) { Level *l = &g_lv[--g_nlv]; XftDrawDestroy(l->d); XDestroyWindow(dpy, l->w); }
}
static void run_frames(void);
static int menu_run(Menu *root, int x, int y)
{
    if (!g_mfont) g_mfont = XftFontOpenName(dpy, scr_n, "Sans:pixelsize=14");
    if (!g_mfont) return 0;
    int result = 0, done = 0, armed = 0, ox = x, oy = y;
    g_nlv = 0;
    level_open(root, x + 2, y + 2, -1, -1);
    XGrabPointer(dpy, root_win, True, ButtonPressMask | ButtonReleaseMask | PointerMotionMask, GrabModeAsync, GrabModeAsync, None, None, CurrentTime);
    XGrabKeyboard(dpy, root_win, True, GrabModeAsync, GrabModeAsync, CurrentTime);
    while (!done && !g_quit) {
        while (XPending(dpy)) {
            XEvent ev; XNextEvent(dpy, &ev);
            if (ev.type == KeyPress) { if (XLookupKeysym(&ev.xkey, 0) == XK_Escape) done = 1; continue; }
            if (ev.type != MotionNotify && ev.type != ButtonPress && ev.type != ButtonRelease) continue;
            int ex = ev.xbutton.x_root, ey = ev.xbutton.y_root;
            if (ev.type == MotionNotify && (abs(ex - ox) > 4 || abs(ey - oy) > 4)) armed = 1;
            int lvl = -1, idx = -1;
            for (int k = g_nlv - 1; k >= 0 && lvl < 0; k--)
                if (ex >= g_lv[k].x && ex < g_lv[k].x + g_lv[k].wd && ey >= g_lv[k].y && ey < g_lv[k].y + g_lv[k].ht) {
                    int yy = g_lv[k].y;
                    for (int i = 0; i < g_lv[k].m->n; i++) { int h = item_h(&g_lv[k].m->it[i]); if (ey < yy + h) { idx = i; break; } yy += h; }
                    lvl = k;
                }
            if (ev.type == MotionNotify && lvl >= 0) {
                level_close_to(lvl + 1);
                g_lv[lvl].hover = idx;
                if (idx >= 0 && g_lv[lvl].m->it[idx].kind == 3) {
                    int yy = g_lv[lvl].y; for (int i = 0; i < idx; i++) yy += item_h(&g_lv[lvl].m->it[i]);
                    level_open(g_lv[lvl].m->it[idx].sub, g_lv[lvl].x + g_lv[lvl].wd - 2, yy, g_lv[lvl].x, g_lv[lvl].x + g_lv[lvl].wd);
                }
            } else if (ev.type == ButtonPress || (ev.type == ButtonRelease && armed)) {
                if (lvl < 0) { if (ev.type == ButtonPress) done = 1; }
                else if (idx >= 0 && g_lv[lvl].m->it[idx].kind == 0) { result = g_lv[lvl].m->it[idx].cmd; done = 1; }
            }
        }
        for (int k = 0; k < g_nlv; k++) level_draw(&g_lv[k]);
        XFlush(dpy);
        run_frames();                                   /* the pets keep moving while the menu is open */
        usleep(8000);
    }
    XUngrabKeyboard(dpy, CurrentTime); XUngrabPointer(dpy, CurrentTime);
    level_close_to(0);
    XFlush(dpy);
    return result;
}
static void show_menu(Pet *p)
{
    static int open;
    if (open || (p && (!p->alive || p->st == ST_BYE))) return;
    open = 1;
    int x, y; pointer_pos(&x, &y);
    Menu *m = build_menu(p);
    int who = p ? p->who : -1;
    int cmd = menu_run(m, x, y);
    open = 0;
    p = who >= 0 ? &g_pets[who] : NULL;
    if (!cmd || (p && !p->alive)) return;
    if (cmd == IDM_BRING_ALL) { g_bring = 1; return; }
    if (cmd == IDM_CUSTOM_LOAD) { if (p) choose_custom_image(p); return; }
    handle_cmd(p, cmd);
}

/* ------------------------------------------------------------------ input */
static Pet *pet_of_window(Window w)
{
    for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive && g_pets[i].pdat && PW(&g_pets[i])->wnd == w) return &g_pets[i];
    return NULL;
}
static void fire(void)
{
    int x, y; pointer_pos(&x, &y);
    plat_shot_sound(g_weapon);
    Pet *p = pet_at(x, y);
    if (p) shoot_pet(p, x, y);
}
static void stop_firing(void) { g_firing = 0; g_fire_who = -1; }
static void handle_press(XButtonEvent *e)
{
    Pet *p = pet_of_window(e->window);
    if (!p || p->st == ST_BYE) return;
    if (e->button == Button3) { show_menu(p); return; }
    if (e->button != Button1) return;
    static Time last_t; static int last_who = -1;
    int dbl = last_who == p->who && e->time - last_t < 350;
    last_t = e->time; last_who = dbl ? -1 : p->who;
    if (g_gun) { g_firing = 1; g_fire_t = 0; g_fire_who = p->who; fire(); return; }
    if (dbl && on_ground(p) && !p->rb_on) { pet_hop(p); return; }
    int x, y; pointer_pos(&x, &y);
    p->pressed = 1; p->down_x = x; p->down_y = y;
    if (p->rb_on && (p->st == ST_FALL || p->st == ST_RAGDOLL || p->st == ST_WHANG || p->st == ST_EDGE)) begin_drag(p);   /* caught in mid-air */
}
static void pet_mouse_up(Pet *p)
{
    if (p->dragging) end_drag(p);
    else if (p->pressed) poke(p);
    p->pressed = 0;
}
/* every frame: button-ups, starting a drag, petting */
static void poll_pointer(void)
{
    static int lx = -100000, ly = -100000;
    int x, y; int down = (pointer_state(&x, &y) & Button1Mask) != 0;
    if (!down) {
        if (g_firing) stop_firing();
        for (int i = 0; i < WHO_COUNT; i++)
            if (g_pets[i].alive && (g_pets[i].pressed || (g_pets[i].dragging && g_pets[i].cg != 1))) pet_mouse_up(&g_pets[i]);   /* (a pet hanging from the pointer on his own is not a drag) */
    } else {
        for (int i = 0; i < WHO_COUNT; i++) {
            Pet *p = &g_pets[i];
            if (p->alive && p->pressed && !p->dragging && abs(x - p->down_x) + abs(y - p->down_y) > 6) begin_drag(p);
        }
    }
    Pet *over = pet_at(x, y);
    if (over && !down && (x != lx || y != ly)) rub(over, x, y);
    lx = x; ly = y;
}
static void pump_events(void)
{
    while (XPending(dpy)) {
        XEvent ev; XNextEvent(dpy, &ev);
        if (ev.type == ButtonPress) handle_press(&ev.xbutton);
    }
}

/* ------------------------------------------------------------------ timing: physics at a fixed 60 Hz, behaviour every 30 ms */
static double g_next, g_acc_tick;
static double now_s(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
static void run_frames(void)
{
    static int busy;
    if (busy) return;
    busy = 1;
    poll_pointer();
    {   static int r_was; char keys[32]; XQueryKeymap(dpy, keys);              /* R while holding a friend: tie him to a rope */
        KeyCode kc = XKeysymToKeycode(dpy, XK_r); int r = kc && (keys[kc >> 3] & (1 << (kc & 7))) ? 1 : 0;
        if (r && !r_was) rope_key();
        r_was = r; }
    double now = now_s();
    int guard = 0;
    while (now >= g_next && guard++ < 4 && !g_quit) {
        g_next += FRAME_REAL;
        g_acc_tick += FRAME_DT * 1000.0;
        int legacy = 0, refreshed = 0;
        if (g_acc_tick >= TICK_MS) { g_acc_tick -= TICK_MS; legacy = 1; }
        if (legacy) { refreshed = (++g_tick % 2) == 0; if (refreshed) refresh_plats(); }
        core_frame(legacy, refreshed);
        if (legacy) {
            gore_tick(refreshed);
            if (g_firing) {
                if (!g_gun) stop_firing();
                else if (WEAPONS[g_weapon].rate && ++g_fire_t % WEAPONS[g_weapon].rate == 0) fire();
            }
            if (g_tick % 70 == 0)                       /* stay on top of other always-on-top windows */
                for (int i = 0; i < WHO_COUNT; i++)
                    if (g_pets[i].alive && g_pets[i].pdat) {
                        PetWin *w = PW(&g_pets[i]);
                        if (w->mapped) XRaiseWindow(dpy, w->wnd);
                        if (w->bmapped) XRaiseWindow(dpy, w->bub);
                    }
        }
    }
    if (now >= g_next) g_next = now + FRAME_REAL;       /* fell behind: skip, don't spiral */
    XFlush(dpy);
    busy = 0;
}

int main(int argc, char **argv)
{
    g_debug = getenv("CLOCKWISE_DEBUG") != NULL;
    double size_arg = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "tiny")) size_arg = SIZE_TINY;
        else if (!strcmp(argv[i], "medium")) size_arg = SIZE_MEDIUM;
        else if (!strcmp(argv[i], "big")) size_arg = SIZE_BIG;
        else if (!strncmp(argv[i], "--scale=", 8)) { double v = atof(argv[i] + 8); if (v > 0.2 && v < 4) size_arg = v; }
        else if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) { printf("usage: %s [tiny|medium|big] [--scale=F]\n", argv[0]); return 0; }
    }
    dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr, "Clockwise: cannot open the X display (is DISPLAY set?)\n"); return 1; }
    XSetErrorHandler(x_error);
    scr_n = DefaultScreen(dpy); root_win = RootWindow(dpy, scr_n);
    XVisualInfo vi;
    if (!XMatchVisualInfo(dpy, scr_n, 32, TrueColor, &vi)) { fprintf(stderr, "Clockwise: no 32-bit ARGB visual available\n"); return 1; }
    vis32 = vi.visual; cmap32 = XCreateColormap(dpy, root_win, vis32, AllocNone);
    int sev, serr;
    if (!XShapeQueryExtension(dpy, &sev, &serr)) { fprintf(stderr, "Clockwise: the X Shape extension is missing\n"); return 1; }
    Pixmap pm32 = XCreatePixmap(dpy, root_win, 1, 1, 32);
    gc32 = XCreateGC(dpy, pm32, 0, NULL);
    a_opacity = XInternAtom(dpy, "_NET_WM_WINDOW_OPACITY", False);
    a_client_stack = XInternAtom(dpy, "_NET_CLIENT_LIST_STACKING", False);
    a_workarea = XInternAtom(dpy, "_NET_WORKAREA", False);
    a_wm_state = XInternAtom(dpy, "_NET_WM_STATE", False);
    a_state_hidden = XInternAtom(dpy, "_NET_WM_STATE_HIDDEN", False);
    a_net_type = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE", False);
    a_type_desktop = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_DESKTOP", False);
    a_type_dock = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_DOCK", False);
    a_wm_name_net = XInternAtom(dpy, "_NET_WM_NAME", False);
    a_frame_ext = XInternAtom(dpy, "_NET_FRAME_EXTENTS", False);
    a_gtk_ext = XInternAtom(dpy, "_GTK_FRAME_EXTENTS", False);
    { char nm[32]; snprintf(nm, sizeof nm, "_NET_WM_CM_S%d", scr_n); g_comp = XGetSelectionOwner(dpy, XInternAtom(dpy, nm, False)) != None; }
    if (!g_comp) fprintf(stderr, "Clockwise: no compositor found - pets are drawn with hard-edged shaped windows (and there is no blood layer)\n");
    srand((unsigned)(time(NULL) ^ (getpid() << 8)));
    bl_seed_state ^= (uint32_t)time(NULL) * 2654435761u;
    ini_load();
    read_workarea();
    core_init();
    sound_init();
    if (ini_get(L"General", L"size", -1) < 0) g_size = SIZE_BIG;       /* Big until another size is picked */
    if (size_arg > 0) g_size = size_arg;
    refresh_plats();
    spawn(default_who(), NULL);
    g_next = now_s();
    int fd = ConnectionNumber(dpy);
    while (!g_quit) {
        pump_events();
        run_frames();
        double wait = g_next - now_s();
        if (wait > 0 && !XPending(dpy)) {
            fd_set fs; FD_ZERO(&fs); FD_SET(fd, &fs);
            struct timeval tv; tv.tv_sec = 0; tv.tv_usec = (suseconds_t)(wait * 1e6);
            select(fd + 1, &fs, NULL, NULL, &tv);
        }
    }
    for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive) despawn(&g_pets[i]);
    sound_cleanup();
    XCloseDisplay(dpy);
    return 0;
}
