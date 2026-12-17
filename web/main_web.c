/* Clockwise & family - web version (WebAssembly, built with Emscripten).
 *
 * The same engine as the other three (core.h). This file is only the "platform": it draws the pets on a
 * transparent full-page canvas laid over the website, treats page elements (images, headings, buttons,
 * cards...) like windows to stand on, and turns the right-click menu into an HTML popup.
 * The browser side lives in web/cw_host.js.
 *
 * Differences from the desktop versions: pets cannot take hold of your real mouse pointer (browsers
 * don't allow moving it), and there is no tray icon.
 */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <emscripten.h>
typedef unsigned long Window;
#define CW_CURSOR_GRAB 1      /* friends may leap onto the pointer and swing from it ... */
#define CW_NO_CARRY 1         /* ... but a page cannot move the real pointer, so they never run off with it */
#define CW_ROPE 1             /* tie friends to the pointer with a rope */
#include "core.h"

/* ------------------------------------------------------------------ calls into the page (cw_host.js) */
EM_JS(void, js_present, (int id, const uint8_t *rgba, int W, int H, int x, int y, int alpha), { Module.cw.present(id, rgba, W, H, x, y, alpha); });
EM_JS(void, js_move, (int id, int x, int y, int alpha), { Module.cw.move(id, x, y, alpha); });
EM_JS(void, js_pet_gone, (int id), { Module.cw.petGone(id); });
EM_JS(int, js_bubble, (int id, const char *text, int px), { return Module.cw.bubble(id, Module.UTF8ToString(text), px); });
EM_JS(void, js_bubble_at, (int id, int x, int y, int alpha), { Module.cw.bubbleAt(id, x, y, alpha); });
EM_JS(void, js_bubble_hide, (int id), { Module.cw.bubbleHide(id); });
EM_JS(int, js_scan, (int *out, int max), { return Module.cw.scan(out, max); });
EM_JS(void, js_blood, (const uint8_t *rgba, int W, int H, int x0, int y0, int x1, int y1), { Module.cw.blood(rgba, W, H, x0, y0, x1, y1); });
EM_JS(void, js_blood_clear, (void), { Module.cw.bloodClear(); });
EM_JS(void, js_store, (const char *s), { Module.cw.store(Module.UTF8ToString(s)); });
EM_JS(int, js_load, (char *buf, int cap), { return Module.cw.load(buf, cap); });
EM_JS(void, js_sound_load, (int kind, const uint8_t *wav, int len), { Module.cw.soundLoad(kind, wav, len); });
EM_JS(void, js_sound_play, (int kind), { Module.cw.soundPlay(kind); });
EM_JS(void, js_menu, (const char *json, int x, int y, int who), { Module.cw.menu(Module.UTF8ToString(json), x, y, who); });
EM_JS(void, js_pick_image, (int who), { Module.cw.pickImage(who); });
EM_JS(void, js_cursor, (int kind), { Module.cw.cursor(kind); });
EM_JS(void, js_quit, (void), { Module.cw.quit(); });
EM_JS(void, js_rope, (int id, const int *xy, int n), { if (id >= 0) Module.cw.rope(id, xy, n); });
static void plat_rope(int id, const int *xy, int n) { if (id >= WHO_COUNT) id += 1000 - WHO_COUNT; js_rope(id, xy, n); }
static void plat_evil_sound(int which)
{
    static int up[2];
    if (!up[which]) { js_sound_load(GUN_COUNT + which, which ? EVIL_LASER : EVIL_VOICE, which ? (int)sizeof EVIL_LASER : (int)sizeof EVIL_VOICE); up[which] = 1; }
    js_sound_play(GUN_COUNT + which);
}

/* ------------------------------------------------------------------ text */
static void wc2u8(const wchar_t *w, char *o, int cap)
{
    int n = 0;
    for (; *w && n < cap - 5; w++) {
        unsigned c = (unsigned)*w;
        if (c < 0x80) o[n++] = (char)c;
        else if (c < 0x800) { o[n++] = (char)(0xC0 | (c >> 6)); o[n++] = (char)(0x80 | (c & 63)); }
        else if (c < 0x10000) { o[n++] = (char)(0xE0 | (c >> 12)); o[n++] = (char)(0x80 | ((c >> 6) & 63)); o[n++] = (char)(0x80 | (c & 63)); }
        else { o[n++] = (char)(0xF0 | (c >> 18)); o[n++] = (char)(0x80 | ((c >> 12) & 63)); o[n++] = (char)(0x80 | ((c >> 6) & 63)); o[n++] = (char)(0x80 | (c & 63)); }
    }
    o[n] = 0;
}

/* ------------------------------------------------------------------ settings: key=value lines kept in the page's localStorage */
static struct { char k[96]; char v[300]; } g_kv[96]; static int g_nkv;
static void kv_key(const wchar_t *sec, const wchar_t *key, char *o)
{
    char a[64], b[64]; wc2u8(sec, a, 64); wc2u8(key, b, 64); snprintf(o, 96, "%s.%s", a, b);
}
static void ini_save(void)
{
    static char buf[96 * 400];
    int n = 0;
    for (int i = 0; i < g_nkv && n < (int)sizeof(buf) - 420; i++) n += snprintf(buf + n, sizeof(buf) - n, "%s=%s\n", g_kv[i].k, g_kv[i].v);
    buf[n] = 0;
    js_store(buf);
}
static void ini_load(void)
{
    static char buf[96 * 400];
    int n = js_load(buf, (int)sizeof(buf) - 1);
    if (n <= 0) return;
    buf[n] = 0;
    for (char *line = strtok(buf, "\n"); line && g_nkv < 96; line = strtok(NULL, "\n")) {
        char *eq = strchr(line, '='); if (!eq) continue;
        *eq = 0;
        snprintf(g_kv[g_nkv].k, 96, "%s", line); snprintf(g_kv[g_nkv].v, 300, "%s", eq + 1); g_nkv++;
    }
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
    char k[96], b[300]; kv_key(sec, key, k); wc2u8(val, b, 300); kv_set(k, b);
}

/* ------------------------------------------------------------------ the page: size, pointer, pets */
static int g_vw = 1280, g_vh = 720;                 /* viewport in device pixels (CSS pixels x dpr) */
static double g_dpr = 1;
static int g_px, g_py, g_pdown;                     /* pointer position and left button, in device pixels */
static int g_firing, g_fire_t, g_fire_who = -1;
static int g_quit;

typedef struct { uint32_t *bits; int w, h, x, y; int bw, bh, bvis; } PetWin;
#define PW(p) ((PetWin *)(p)->pdat)

static uint8_t *g_rgba; static size_t g_rgba_cap;
static const uint8_t *to_rgba(const uint32_t *bits, int W, int H)   /* premultiplied BGRA -> straight RGBA for the canvas */
{
    size_t need = (size_t)W * H * 4;
    if (need > g_rgba_cap) { g_rgba = (uint8_t *)realloc(g_rgba, need); g_rgba_cap = need; }
    if (!g_rgba) return NULL;
    for (size_t i = 0; i < (size_t)W * H; i++) {
        uint32_t q = bits[i]; unsigned a = q >> 24, r = (q >> 16) & 255, g = (q >> 8) & 255, b = q & 255;
        if (a && a < 255) { r = r * 255 / a; g = g * 255 / a; b = b * 255 / a; if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255; }
        g_rgba[i * 4] = (uint8_t)r; g_rgba[i * 4 + 1] = (uint8_t)g; g_rgba[i * 4 + 2] = (uint8_t)b; g_rgba[i * 4 + 3] = (uint8_t)a;
    }
    return g_rgba;
}

static void plat_present(Pet *p, const uint32_t *bits, int W, int H, int x, int y, int alpha)
{
    PetWin *w = PW(p);
    if (!w || W <= 0 || H <= 0) return;
    if (W != w->w || H != w->h) w->bits = (uint32_t *)realloc(w->bits, (size_t)W * H * 4);
    if (!w->bits) return;
    memcpy(w->bits, bits, (size_t)W * H * 4);
    w->w = W; w->h = H; w->x = x; w->y = y;
    const uint8_t *rgba = to_rgba(bits, W, H);
    if (rgba) js_present(p->who, rgba, W, H, x, y, alpha);
}
static void plat_move(Pet *p, int x, int y)
{
    PetWin *w = PW(p);
    if (!w) return;
    w->x = x; w->y = y;
    js_move(p->who, x, y, p->alpha);
}

/* speech bubbles: the page draws the text into a little picture; we say where it goes */
static void plat_bubble_place(Pet *p)
{
    PetWin *w = PW(p);
    if (!w || p->b_life <= 0 || !w->bvis) return;
    double hx, hy; head_center(p, &hx, &hy);
    hy -= FS(p)->head_top10 * 0.1 * p->s;
    int x = (int)lround(hx - p->b_w / 2.0), y = (int)lround(hy - p->b_h - 2 * p->s);
    if (x < p->work_l) x = p->work_l;
    if (x + p->b_w > p->work_r) x = p->work_r - p->b_w;
    if (y < p->work_t) y = p->work_t;
    js_bubble_at(p->who, x, y, p->alpha);
}
static void plat_bubble_hide(Pet *p) { PetWin *w = PW(p); if (w && w->bvis) { w->bvis = 0; js_bubble_hide(p->who); } }
static void plat_say(Pet *p, const wchar_t *text, int ticks)
{
    PetWin *w = PW(p);
    if (!w) return;
    double fs = g_size < 0.9 ? 0.9 : (g_size > 1.2 ? 1.2 : g_size);
    int px = (int)lround(13.0 * fs * g_dpr); if (px < 9) px = 9;
    char u8[1200]; wc2u8(text, u8, sizeof u8);
    int wh = js_bubble(p->who, u8, px);
    p->b_w = wh & 0xFFFF; p->b_h = (wh >> 16) & 0xFFFF;
    p->b_life = ticks * 3;                                              /* bubbles stay up three times as long */
    w->bvis = 1;
    plat_bubble_place(p);
}

/* ------------------------------------------------------------------ pet "windows" */
static void plat_pet_create(Pet *p)
{
    p->pdat = calloc(1, sizeof(PetWin));
    p->wnd = (Window)(0x7000 + p->who); p->bub = (Window)(0x7100 + p->who);
}
static void plat_pet_destroy(Pet *p)
{
    PetWin *w = PW(p);
    if (!w) return;
    if (g_fire_who == p->who) { g_firing = 0; g_fire_who = -1; }
    js_pet_gone(p->who);
    free(w->bits); free(w); p->pdat = NULL;
}
static void plat_quit(void) { if (!g_quit) { g_quit = 1; js_quit(); } }
static void plat_pet_monitor(Pet *p)
{
    p->dpi_k = g_dpr;
    p->work_l = 0; p->work_t = 0; p->work_r = g_vw; p->work_b = g_vh;
    p->mon_l = 0; p->mon_t = 0; p->mon_r = g_vw; p->mon_b = g_vh;
}

/* ------------------------------------------------------------------ the page's elements are our "windows" */
#define MAXW 300
static struct { int id, x0, yt, x1, yb; } g_ww[MAXW]; static int g_nww;
static int win_rect(Window w, int *x0, int *yt, int *x1, int *yb)
{
    for (int i = 0; i < g_nww; i++) if ((Window)g_ww[i].id == w) { *x0 = g_ww[i].x0; *yt = g_ww[i].yt; *x1 = g_ww[i].x1; *yb = g_ww[i].yb; return 1; }
    return 0;
}
EM_JS(void, js_nudge, (int id, int dx, int dy, int dw, int dh), { Module.cw.nudge(id, dx, dy, dw, dh); });
static void plat_win_nudge(Window w, int dx, int dy, int dw, int dh)
{
    js_nudge((int)w, dx, dy, dw, dh);
    for (int i = 0; i < g_nww; i++) if ((Window)g_ww[i].id == w) { g_ww[i].x0 += dx; g_ww[i].x1 += dx + dw; g_ww[i].yt += dy; g_ww[i].yb += dy + dh; }
}
static void refresh_plats(void)
{
    static int buf[MAXW * 5];
    plats_begin();
    work_l = 0; work_t = 0; work_r = g_vw; work_b = g_vh;
    g_nww = js_scan(buf, MAXW);
    for (int i = 0; i < g_nww; i++) {
        g_ww[i].id = buf[i * 5]; g_ww[i].x0 = buf[i * 5 + 1]; g_ww[i].yt = buf[i * 5 + 2]; g_ww[i].x1 = buf[i * 5 + 3]; g_ww[i].yb = buf[i * 5 + 4];
        int w = g_ww[i].x1 - g_ww[i].x0, h = g_ww[i].yb - g_ww[i].yt;
        int is_plat = w >= 120 * g_dpr && h >= 24 * g_dpr;
        plats_window((Window)g_ww[i].id, g_ww[i].x0, g_ww[i].yt, g_ww[i].x1, g_ww[i].yb, is_plat);
    }
}

/* The engine samples the pointer once per 60 Hz physics step, like the desktop builds poll it. Browser mouse events arrive once per
   display frame (and rAF jitters, so a call may run 0 or 2 steps), which made the pointer speed spiky and every throw/swing wrong:
   so the pointer the engine sees is glided across the steps of each call. */
static double g_ex = -100000, g_ey = -100000;
static void pointer_pos(int *x, int *y) { *x = (int)lround(g_ex); *y = (int)lround(g_ey); }
static void cursor_warp(int x, int y) { (void)x; (void)y; }          /* not possible in a browser */
static int mouse_buttons(void) { return g_pdown; }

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

/* ------------------------------------------------------------------ blood: one transparent layer over the whole page */
static Blood *g_bl; static uint32_t *g_blbits;
static int g_bl_w, g_bl_h, g_bl_idle;
static Blood *plat_blood(Pet *p, float *ox, float *oy)
{
    (void)p;
    if (g_bl && (g_bl_w != g_vw || g_bl_h != g_vh)) { free(g_bl); free(g_blbits); g_bl = NULL; g_blbits = NULL; js_blood_clear(); }
    if (!g_bl) {
        g_blbits = (uint32_t *)calloc((size_t)g_vw * g_vh, 4);
        g_bl = (Blood *)malloc(sizeof(Blood));
        if (!g_blbits || !g_bl) { free(g_blbits); free(g_bl); g_blbits = NULL; g_bl = NULL; return NULL; }
        bl_init(g_bl, g_vw, g_vh, (float)p->s);
        g_bl->dirty = 0; g_bl_w = g_vw; g_bl_h = g_vh;
    }
    g_bl_idle = 0;
    *ox = 0; *oy = 0;
    return g_bl;
}
static void plat_blood_release(Pet *p) { if (g_bl) bl_release(g_bl, p); }
static void plat_blood_clear(void) { if (g_bl) bl_clear(g_bl); js_blood_clear(); }
static void gore_track(void)        /* stains on an element move with it and go when it scrolls away */
{
    Blood *b = g_bl;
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
        float cx = (float)x0, cy = (float)yt, dx = 0, dy = 0;
        int have = 0;
        for (int k = 0; k < BL_MAXS && !have; k++)
            if (b->sp[k].used && b->sp[k].tag == tag && !isnan(b->sp[k].refx)) { dx = cx - b->sp[k].refx; dy = cy - b->sp[k].refy; have = 1; }
        if (have && (fabsf(dx) > 0.5f || fabsf(dy) > 0.5f)) bl_move_tag(b, tag, dx, dy);
        for (int k = 0; k < BL_MAXS; k++) {
            BSplat *q = &b->sp[k];
            if (!q->used || q->tag != tag) continue;
            if (isnan(q->refx)) { q->refx = cx; q->refy = cy; }
            int on = 0;
            for (int j = 0; j < g_nplats && !on; j++)
                if (g_plats[j].win == (Window)tag && g_plats[j].x0 - 2 <= q->x && q->x <= g_plats[j].x1 + 2 && fabsf((float)g_plats[j].y - q->y) < 3) on = 1;
            if (!on) bl_kill_splat(b, q);
        }
    }
}
static void gore_tick(int refreshed)
{
    static RPlat rp[MAX_PLATS];
    if (!g_bl) return;
    int n = 0;
    for (int k = 0; k < g_nplats; k++) {
        Plat *q = &g_plats[k];
        if (q->y <= 2 || q->y >= g_vh - 2) continue;
        rp[n].x0 = (float)q->x0; rp[n].x1 = (float)q->x1; rp[n].y = (float)q->y; rp[n].tag = (void *)q->win;
        n++;
    }
    bl_step(g_bl, rp, n);
    if (refreshed) gore_track();
    int r[4];
    if (bl_draw(g_bl, g_blbits, r)) {
        int x0 = r[0] < 0 ? 0 : r[0], y0 = r[1] < 0 ? 0 : r[1], x1 = r[2] > g_vw ? g_vw : r[2], y1 = r[3] > g_vh ? g_vh : r[3];
        if (x1 > x0 && y1 > y0) {
            size_t need = (size_t)(x1 - x0) * (y1 - y0);
            uint32_t *tmp = (uint32_t *)malloc(need * 4);
            if (tmp) {
                for (int y = y0; y < y1; y++) memcpy(tmp + (size_t)(y - y0) * (x1 - x0), g_blbits + (size_t)y * g_vw + x0, (size_t)(x1 - x0) * 4);
                const uint8_t *rgba = to_rgba(tmp, x1 - x0, y1 - y0);
                if (rgba) js_blood(rgba, x1 - x0, y1 - y0, x0, y0, x1, y1);
                free(tmp);
            }
        }
    }
    if (bl_busy(g_bl)) g_bl_idle = 0;
    else if (++g_bl_idle > 400) { free(g_bl); free(g_blbits); g_bl = NULL; g_blbits = NULL; js_blood_clear(); }
}

/* ------------------------------------------------------------------ gunshots: made up on the spot (same recipe as the other versions) */
static void put16(unsigned char *b, int v) { b[0] = (unsigned char)v; b[1] = (unsigned char)(v >> 8); }
static void put32(unsigned char *b, uint32_t v) { b[0] = (unsigned char)v; b[1] = (unsigned char)(v >> 8); b[2] = (unsigned char)(v >> 16); b[3] = (unsigned char)(v >> 24); }
static void sound_init(void)
{
    const int sr = 22050;
    for (int kind = 0; kind < GUN_COUNT; kind++) {
        float dur = kind == GUN_SHOTGUN ? 0.6f : kind == GUN_MACHINE ? 0.12f : 0.36f;
        float body = kind == GUN_SHOTGUN ? 7.5f : kind == GUN_MACHINE ? 34.0f : 13.0f;
        int n = (int)(sr * dur);
        unsigned char *buf = (unsigned char *)malloc(44 + (size_t)n * 2);
        if (!buf) continue;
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
        js_sound_load(kind, buf, 44 + n * 2);
        free(buf);
    }
}
static void plat_shot_sound(int weapon) { if (g_gun_sound && weapon >= 0 && weapon < GUN_COUNT) js_sound_play(weapon); }

/* a picture picked in the page arrives here as straight RGBA (already at most 512 px on the long side) */
static uint32_t *plat_load_image(const wchar_t *path, int *w, int *h) { (void)path; (void)w; (void)h; return NULL; }   /* only live pictures, no files */
EMSCRIPTEN_KEEPALIVE void cw_custom_image(int who, const uint8_t *rgba, int w, int h)
{
    if (who < 0 || who >= WHO_COUNT || !g_pets[who].alive || w < 1 || h < 1 || w > 1024 || h > 1024) return;
    Pet *p = &g_pets[who];
    uint32_t *img = (uint32_t *)malloc((size_t)w * h * 4);
    if (!img) return;
    for (int i = 0; i < w * h; i++) {
        unsigned r = rgba[i * 4], g = rgba[i * 4 + 1], b = rgba[i * 4 + 2], a = rgba[i * 4 + 3];
        img[i] = ((uint32_t)a << 24) | ((uint32_t)(r * a / 255) << 16) | ((uint32_t)(g * a / 255) << 8) | (uint32_t)(b * a / 255);
    }
    free(p->cimg); p->cimg = img; p->cimg_w = w; p->cimg_h = h;
    p->cpath[0] = 0;
    p->cworn = 1;
    acc_rebuild(p); acc_save(p);
}

/* ------------------------------------------------------------------ the right-click menu (built here, shown by the page as HTML) */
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
static Menu *physics_menu(void)
{
    Menu *m = mnew();
    for (int g = 0; g < 5; g++) {
        Menu *s = mnew();
        for (int o = 0; o < 5 && SET_OPT[g][o]; o++) ITEM(s, SET_OPT[g][o], IDM_SET + g * 10 + o, o == g_set_sel[g]);
        SUB(m, SET_NAME[g], s);
    }
    return m;
}
#define IDM_WEB_CLIMB 840
#define IDM_WEB_DROP 841
static Menu *rope_menu(void)
{
    rope_note_click();
    Menu *m = mnew();
    wchar_t buf[128];
    LABEL(m, L"Tick = tied to your cursor. Swing the mouse!");
    SEP(m);
    int any = 0;
    for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive && !g_pets[i].dead) { swprintf(buf, 128, L"%ls", CHARS[i].name); ITEM(m, buf, IDM_ROPE + i, g_pets[i].rope); any = 1; }
    if (!any) LABEL(m, L"Nobody is here");
    SEP(m);
    { Menu *ls = mnew(); for (int k = 0; k < ROPE_LENS; k++) ITEM(ls, ROPE_LEN_NAME[k], IDM_ROPE_LEN + k, k == g_rope_k); SUB(m, L"Rope length", ls); }
    ITEM(m, L"Untie everyone", IDM_ROPE_CLEAR, 0);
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
    ITEM(cm, p->cimg ? L"Choose a different image..." : L"Choose an image...", IDM_CUSTOM_LOAD, 0);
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
        ITEM(m, L"Friends may move things on the page", IDM_WINMOVE, g_winmove);
        ITEM(m, L"Jump onto something", IDM_JUMP, 0);
        ITEM(m, L"Hang from something", IDM_HANG, 0);
        ITEM(m, L"Sit on a ledge", IDM_EDGE, 0);
        ITEM(m, L"Climb a wall", IDM_WEB_CLIMB, 0);
        ITEM(m, L"Climb down and hang underneath", IDM_WEB_DROP, 0);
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
    SUB(m, L"Rope on my cursor", rope_menu());
    SUB(m, L"Gun", gun_menu());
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

static void json_str(char **o, char *end, const char *s)
{
    char *q = *o;
    if (q < end) *q++ = '"';
    for (; *s && q < end - 8; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') { *q++ = '\\'; *q++ = (char)c; }
        else if (c < 0x20) { q += snprintf(q, (size_t)(end - q), "\\u%04x", c); }
        else *q++ = (char)c;
    }
    if (q < end) *q++ = '"';
    *o = q;
}
static void menu_json(Menu *m, char **o, char *end)
{
    char *q = *o;
    if (q < end) *q++ = '[';
    for (int i = 0; i < m->n && q < end - 200; i++) {
        MItem *it = &m->it[i];
        char u8[400]; wc2u8(it->t, u8, sizeof u8);
        q += snprintf(q, (size_t)(end - q), "%s{\"y\":%d,\"c\":%d,\"k\":%d,\"t\":", i ? "," : "", it->kind, it->cmd, it->chk);
        json_str(&q, end, u8);
        if (it->kind == 3 && it->sub) { q += snprintf(q, (size_t)(end - q), ",\"s\":"); menu_json(it->sub, &q, end); }
        if (q < end) *q++ = '}';
    }
    if (q < end) *q++ = ']';
    *q = 0;
    *o = q;
}
static void show_menu(Pet *p, int x, int y)
{
    static char json[96 * 1024];
    Menu *m = build_menu(p);
    char *q = json;
    menu_json(m, &q, json + sizeof(json) - 8);
    js_menu(json, x, y, p->who);
}
static int g_bq[WHO_COUNT], g_bq_n, g_bq_anchor, g_bq_t;              /* friends still waiting to be brought out */
EMSCRIPTEN_KEEPALIVE void cw_menu_cmd(int who, int cmd)
{
    Pet *p = who >= 0 && who < WHO_COUNT ? &g_pets[who] : NULL;
    if (!cmd || (p && !p->alive)) return;
    if (cmd == IDM_BRING_ALL) {                                         /* one every few frames: unpacking a friend's art takes a moment */
        g_bq_n = 0; g_bq_anchor = who;
        for (int i = 0; i < WHO_COUNT; i++) if (!g_pets[i].alive) g_bq[g_bq_n++] = i;
        return;
    }
    if (cmd == IDM_CUSTOM_LOAD) { if (p) js_pick_image(who); return; }
    if (cmd == IDM_WEB_CLIMB || cmd == IDM_WEB_DROP) {
        if (p && !try_climb_wall(p, cmd == IDM_WEB_CLIMB ? 1 : 2)) say(p, cmd == IDM_WEB_CLIMB ? L"nothing to climb here" : L"i need to be on top of something tall", 70);
        return;
    }
    handle_cmd(p, cmd);
}

/* ------------------------------------------------------------------ input from the page */
static void fire(void)
{
    plat_shot_sound(g_weapon);
    Pet *p = pet_at(g_px, g_py);
    if (p) shoot_pet(p, g_px, g_py);
}
static void stop_firing(void) { g_firing = 0; g_fire_who = -1; }
static void pet_mouse_up(Pet *p)
{
    if (p->dragging) end_drag(p);
    else if (p->pressed) poke(p);
    p->pressed = 0;
}
EMSCRIPTEN_KEEPALIVE void cw_pointer(int x, int y, int down)
{
    g_px = x; g_py = y; g_pdown = down;
    int over = pet_at(x, y) != NULL;
    js_cursor(over ? (down ? 2 : 1) : 0);
}
EMSCRIPTEN_KEEPALIVE int cw_hit(int x, int y) { return pet_at(x, y) != NULL; }
EMSCRIPTEN_KEEPALIVE int cw_down(int x, int y, double t_ms)          /* left button; returns 1 if a pet took it */
{
    g_px = x; g_py = y; g_pdown = 1; g_ex = x; g_ey = y;
    Pet *p = pet_at(x, y);
    if (!p || p->st == ST_BYE) return 0;
    static double last_t; static int last_who = -1;
    int dbl = last_who == p->who && t_ms - last_t < 350;
    last_t = t_ms; last_who = dbl ? -1 : p->who;
    if (g_gun) { g_firing = 1; g_fire_t = 0; g_fire_who = p->who; fire(); return 1; }
    if (dbl && on_ground(p) && !p->rb_on) { pet_hop(p); return 1; }
    p->pressed = 1; p->down_x = x; p->down_y = y;
    if (p->rb_on && (p->st == ST_FALL || p->st == ST_RAGDOLL || p->st == ST_WHANG || p->st == ST_EDGE)) begin_drag(p);
    return 1;
}
EMSCRIPTEN_KEEPALIVE int cw_context(int x, int y)                      /* right button; returns 1 if a menu opened */
{
    Pet *p = pet_at(x, y);
    if (!p || p->st == ST_BYE) return 0;
    show_menu(p, x, y);
    return 1;
}
static void poll_pointer(void)
{
    static int lx = -100000, ly = -100000;
    int x = g_px, y = g_py, down = g_pdown;
    if (!down) {
        if (g_firing) stop_firing();
        for (int i = 0; i < WHO_COUNT; i++)
            if (g_pets[i].alive && (g_pets[i].pressed || (g_pets[i].dragging && g_pets[i].cg != 1 && !g_pets[i].rope))) pet_mouse_up(&g_pets[i]);   /* (hanging from the pointer or a rope is not a drag) */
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

/* ------------------------------------------------------------------ timing: physics at a fixed 60 Hz, behaviour every 30 ms */
static double g_next, g_acc_tick;
EMSCRIPTEN_KEEPALIVE void cw_resize(int w, int h, double dpr)
{
    g_vw = w; g_vh = h; g_dpr = dpr > 0 ? dpr : 1;
    double old = g_size; (void)old;
}
EMSCRIPTEN_KEEPALIVE void cw_boot(int w, int h, double dpr, double now_s)
{
    g_vw = w; g_vh = h; g_dpr = dpr > 0 ? dpr : 1;
    srand((unsigned)(now_s * 1000));
    bl_seed_state ^= (uint32_t)(now_s * 1000) * 2654435761u;
    ini_load();
    core_init();
    sound_init();
    if (ini_get(L"General", L"size", -1) < 0) g_size = SIZE_BIG;        /* Big until another size is picked */
    refresh_plats();
    spawn(default_who(), NULL);
    g_next = now_s;
}
EMSCRIPTEN_KEEPALIVE void cw_frame(double now)
{
    static int busy;
    if (busy || g_quit) return;
    busy = 1;
    if (g_bq_n && ++g_bq_t >= 8) {
        g_bq_t = 0;
        int who = g_bq[0]; memmove(g_bq, g_bq + 1, (size_t)(--g_bq_n) * sizeof(int));
        Pet *near_p = g_bq_anchor >= 0 && g_bq_anchor < WHO_COUNT && g_pets[g_bq_anchor].alive ? &g_pets[g_bq_anchor] : NULL;
        if (!g_pets[who].alive) spawn(who, NULL);
    }
    poll_pointer();
    int guard = 0, nst = 0, si = 0; double tn = g_next;
    while (now >= tn && nst < 4) { tn += FRAME_REAL; nst++; }
    double sx0 = g_ex, sy0 = g_ey;
    if (fabs(g_px - sx0) > 600 || fabs(g_py - sy0) > 600 || sx0 < -50000 || g_px < -50000) { sx0 = g_px; sy0 = g_py; g_ex = g_px; g_ey = g_py; }
    while (now >= g_next && guard++ < 4 && !g_quit) {
        si++; g_ex = sx0 + (g_px - sx0) * si / (double)nst; g_ey = sy0 + (g_py - sy0) * si / (double)nst;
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
        }
    }
    g_ex = g_px; g_ey = g_py;
    if (now >= g_next) g_next = now + FRAME_REAL;       /* fell behind (hidden tab?): skip, don't spiral */
    busy = 0;
}

/* test hook: make a friend do one of the new things right now (1 climb a wall, 2 climb down + hang underneath, 3 swing from the pointer, 4 tie to the pointer) */
EMSCRIPTEN_KEEPALIVE int cw_do(int who, int what)
{
    if (who < 0 || who >= WHO_COUNT || !g_pets[who].alive) return -1;
    Pet *p = &g_pets[who];
    if (what == 1 || what == 2) { g_cw_why = 0; memset(g_cw_cnt, 0, sizeof g_cw_cnt); int r = try_climb_wall(p, what); return r ? r : -(g_cw_why * 100000 + g_cw_cnt[0]); }
    if (what == 3) { g_cg_force = 1; g_cg_next = 0; int r = try_cgrab(p); g_cg_force = 0; return r; }
    if (what == 4) { rope_attach(p, 180 * p->s); return p->rope; }
    return 0;
}

EMSCRIPTEN_KEEPALIVE int cw_dbg(int i) { return g_cw_cnt[i & 7]; }

EMSCRIPTEN_KEEPALIVE void cw_key_r(void) { rope_key(); }          /* R while holding a friend */
