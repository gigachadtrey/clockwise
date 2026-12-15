/* Blood: flying droplets, stains on the floor and on window tops, pools under someone who's down,
 * and wounds that stay on the body. Plain C, no Windows code: the pet program and the Linux test both use it.
 * All images are premultiplied BGRA (0xAARRGGBB). */
#pragma once
#include "sprites.h"

typedef struct { float x0, x1, y; void *tag; } RPlat;                       /* one-way platform (window top) */

/* ---------------------------------------------------------------- small random helpers */
static uint32_t bl_seed_state = 0x9e3779b9u;
static uint32_t bl_rand(void)
{
    uint32_t x = bl_seed_state;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return bl_seed_state = x;
}
static float bl_frand(float a, float b) { return a + (b - a) * (float)(bl_rand() & 0xFFFFFF) / (float)0x1000000; }
static float bl_hash(uint32_t seed, int i)          /* repeatable 0..1 from a seed */
{
    uint32_t x = seed * 747796405u + (uint32_t)i * 2891336453u;
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return (float)(x & 0xFFFFFF) / (float)0x1000000;
}

/* ---------------------------------------------------------------- drawing */
/* Blend an antialiased ellipse of colour (R,G,B) and opacity a into dst, only inside clip = {x0,y0,x1,y1}.
 * on_body: only paint where something is already drawn (so wounds and drips stay on the character). */
static void bl_ellipse(uint32_t *dst, int stride, const int clip[4], float cx, float cy, float rx, float ry,
                       int R, int G, int B, float a, int on_body)
{
    if (rx < 0.35f) rx = 0.35f;
    if (ry < 0.35f) ry = 0.35f;
    int x0 = (int)floorf(cx - rx - 1), x1 = (int)ceilf(cx + rx + 1), y0 = (int)floorf(cy - ry - 1), y1 = (int)ceilf(cy + ry + 1);
    if (x0 < clip[0]) x0 = clip[0];
    if (y0 < clip[1]) y0 = clip[1];
    if (x1 > clip[2]) x1 = clip[2];
    if (y1 > clip[3]) y1 = clip[3];
    float mr = rx < ry ? rx : ry;
    for (int y = y0; y < y1; y++) {
        float fy = (y + 0.5f - cy) / ry;
        uint32_t *row = dst + (size_t)y * stride;
        for (int x = x0; x < x1; x++) {
            float fx = (x + 0.5f - cx) / rx, d = sqrtf(fx * fx + fy * fy);
            float cov = (1.0f - d) * mr + 0.5f;
            if (cov <= 0) continue;
            if (cov > 1) cov = 1;
            uint32_t o = row[x];
            int oa = (int)(o >> 24);
            float al = cov * a;
            if (on_body) al *= oa / 255.0f;
            if (al < 0.004f) continue;
            float ia = 1.0f - al;
            int na = (int)(255.0f * al + oa * ia + 0.5f);
            int nr = (int)(R * al + ((o >> 16) & 255) * ia + 0.5f);
            int ng = (int)(G * al + ((o >> 8) & 255) * ia + 0.5f);
            int nb = (int)(B * al + (o & 255) * ia + 0.5f);
            row[x] = ((uint32_t)na << 24) | ((uint32_t)nr << 16) | ((uint32_t)ng << 8) | (uint32_t)nb;
        }
    }
}

/* ---------------------------------------------------------------- droplets and stains (one canvas per screen) */
#define BL_MAXD 900
#define BL_MAXS 700
enum { BS_STAIN, BS_POOL };

typedef struct { float x, y, vx, vy, r; int alive; } BDrop;
typedef struct {
    int used, kind, age, life;
    float x, y, r, rmax, a;
    uint32_t seed;
    void *tag;              /* the window it landed on (NULL = taskbar/floor) */
    float refx, refy;       /* that window's left/top when it landed (filled in by the program; NAN until then) */
    void *owner;            /* a pool belongs to whoever is lying there */
} BSplat;

typedef struct {
    int w, h;               /* canvas size; (0,0) is the top-left of the screen's work area */
    float g, s;             /* gravity (px per tick^2), and scale for sizes */
    BDrop d[BL_MAXD];
    BSplat sp[BL_MAXS];
    int dirty, dx0, dy0, dx1, dy1;
    int stain_life;         /* ticks a stain stays before fading */
} Blood;

static void bl_init(Blood *b, int w, int h, float s)
{
    memset(b, 0, sizeof(*b));
    b->w = w; b->h = h; b->s = s; b->g = 0.62f * s;
    b->stain_life = 2600;   /* ~78 s */
    b->dirty = 1; b->dx0 = 0; b->dy0 = 0; b->dx1 = w; b->dy1 = h;
}

static void bl_mark(Blood *b, float x0, float y0, float x1, float y1)
{
    int a = (int)floorf(x0) - 1, c = (int)floorf(y0) - 1, e = (int)ceilf(x1) + 1, f = (int)ceilf(y1) + 1;
    if (a < 0) a = 0;
    if (c < 0) c = 0;
    if (e > b->w) e = b->w;
    if (f > b->h) f = b->h;
    if (e <= a || f <= c) return;
    if (!b->dirty) { b->dirty = 1; b->dx0 = a; b->dy0 = c; b->dx1 = e; b->dy1 = f; return; }
    if (a < b->dx0) b->dx0 = a;
    if (c < b->dy0) b->dy0 = c;
    if (e > b->dx1) b->dx1 = e;
    if (f > b->dy1) b->dy1 = f;
}

static void bl_drop_box(const BDrop *d, float *x0, float *y0, float *x1, float *y1)
{
    float st = 1.0f + fminf(fabsf(d->vy) * 0.12f, 1.3f);
    *x0 = d->x - d->r - 1; *x1 = d->x + d->r + 1; *y0 = d->y - d->r * st - 1; *y1 = d->y + d->r * st + 1;
}

static void bl_splat_box(const BSplat *s, float *x0, float *y0, float *x1, float *y1)
{
    float r = s->kind == BS_POOL ? s->rmax : s->r;
    *x0 = s->x - r * 2.8f - 3; *x1 = s->x + r * 2.8f + 3; *y0 = s->y - r * 1.4f - 3; *y1 = s->y + 3;
}

static void bl_mark_splat(Blood *b, const BSplat *s)
{
    float x0, y0, x1, y1; bl_splat_box(s, &x0, &y0, &x1, &y1); bl_mark(b, x0, y0, x1, y1);
}

static void bl_kill_splat(Blood *b, BSplat *s) { bl_mark_splat(b, s); s->used = 0; }

static BSplat *bl_new_splat(Blood *b)
{
    BSplat *oldest = NULL;
    for (int i = 0; i < BL_MAXS; i++) {
        if (!b->sp[i].used) return &b->sp[i];
        if (b->sp[i].kind == BS_STAIN && (!oldest || b->sp[i].age > oldest->age)) oldest = &b->sp[i];
    }
    if (oldest) bl_kill_splat(b, oldest);
    return oldest;
}

/* blood lands at (x, y) on a surface */
static void bl_stain(Blood *b, float x, float y, float r, void *tag)
{
    for (int i = 0; i < BL_MAXS; i++) {           /* landing on an existing stain makes it bigger instead */
        BSplat *s = &b->sp[i];
        if (!s->used || s->kind != BS_STAIN || s->tag != tag || fabsf(s->y - y) > 1.5f || fabsf(s->x - x) > s->r * 1.3f) continue;
        bl_mark_splat(b, s);
        float nr = sqrtf(s->r * s->r + r * r * 0.5f);
        s->r = fminf(nr, 7.5f * b->s);
        s->age = 0; s->a = 1;
        bl_mark_splat(b, s);
        return;
    }
    BSplat *s = bl_new_splat(b);
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->used = 1; s->kind = BS_STAIN; s->x = x; s->y = y; s->r = r; s->a = 1;
    s->seed = bl_rand(); s->tag = tag; s->refx = s->refy = NAN; s->life = b->stain_life;
    bl_mark_splat(b, s);
}

/* a growing pool under someone lying still; call every tick while they lie there */
static void bl_pool(Blood *b, void *owner, float x, float y, void *tag, float rmax)
{
    for (int i = 0; i < BL_MAXS; i++) {
        BSplat *s = &b->sp[i];
        if (!s->used || s->kind != BS_POOL || s->owner != owner) continue;
        if (s->tag == tag && fabsf(s->x - x) < 10 * b->s && fabsf(s->y - y) < 2) return;   /* already there, keeps growing */
        s->owner = NULL; s->life = s->age + b->stain_life;                                 /* body moved: leave this one */
    }
    BSplat *s = bl_new_splat(b);
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->used = 1; s->kind = BS_POOL; s->x = x; s->y = y; s->r = 1.5f * b->s; s->rmax = rmax; s->a = 1;
    s->seed = bl_rand(); s->tag = tag; s->refx = s->refy = NAN; s->owner = owner; s->life = 1 << 30;
    bl_mark_splat(b, s);
}

/* the owner got up (or left): their pool stops growing and dries up like any other stain */
static void bl_release(Blood *b, void *owner)
{
    for (int i = 0; i < BL_MAXS; i++)
        if (b->sp[i].used && b->sp[i].owner == owner) { b->sp[i].owner = NULL; b->sp[i].life = b->sp[i].age + b->stain_life; }
}

static void bl_add_drop(Blood *b, float x, float y, float vx, float vy, float r)
{
    for (int i = 0; i < BL_MAXD; i++) {
        BDrop *d = &b->d[i];
        if (d->alive) continue;
        d->alive = 1; d->x = x; d->y = y; d->vx = vx; d->vy = vy; d->r = r;
        return;
    }
}

/* a bullet hit at (x, y): blood bursts out, mostly along (dirx, diry), some back towards the shooter */
static void bl_spray(Blood *b, float x, float y, float dirx, float diry, int n, float power)
{
    float s = b->s, base = atan2f(diry, dirx);
    for (int i = 0; i < n; i++) {
        int back = bl_frand(0, 1) < 0.22f;
        float ang = base + (back ? 3.14159f : 0) + bl_frand(-0.75f, 0.75f);
        float sp = bl_frand(1.2f, 5.5f) * s * power * (back ? 0.55f : 1.0f);
        float r = fmaxf(bl_frand(0.6f, 2.0f) * s * (bl_frand(0, 1) < 0.12f ? 1.5f : 1.0f), 0.8f);
        bl_add_drop(b, x + bl_frand(-1.5f, 1.5f) * s, y + bl_frand(-1.5f, 1.5f) * s,
                    cosf(ang) * sp, sinf(ang) * sp - bl_frand(0.5f, 2.8f) * s, r);
    }
}

/* a single drip falling off a wound */
static void bl_drip(Blood *b, float x, float y)
{
    bl_add_drop(b, x, y, bl_frand(-0.15f, 0.15f) * b->s, bl_frand(0.1f, 0.6f) * b->s, fmaxf(bl_frand(0.6f, 1.1f) * b->s, 0.8f));
}

static void bl_clear(Blood *b)
{
    for (int i = 0; i < BL_MAXD; i++) b->d[i].alive = 0;
    for (int i = 0; i < BL_MAXS; i++) b->sp[i].used = 0;
    b->dirty = 1; b->dx0 = 0; b->dy0 = 0; b->dx1 = b->w; b->dy1 = b->h;
}

static void bl_move_tag(Blood *b, void *tag, float dx, float dy)
{
    for (int i = 0; i < BL_MAXS; i++) {
        BSplat *s = &b->sp[i];
        if (!s->used || s->tag != tag) continue;
        bl_mark_splat(b, s); s->x += dx; s->y += dy; s->refx += dx; s->refy += dy; bl_mark_splat(b, s);
    }
}

static void bl_drop_tag(Blood *b, void *tag)            /* that window closed or was minimised */
{
    for (int i = 0; i < BL_MAXS; i++) if (b->sp[i].used && b->sp[i].tag == tag) bl_kill_splat(b, &b->sp[i]);
}

static int bl_busy(const Blood *b)
{
    for (int i = 0; i < BL_MAXD; i++) if (b->d[i].alive) return 1;
    for (int i = 0; i < BL_MAXS; i++) if (b->sp[i].used) return 1;
    return 0;
}

/* one 30 ms tick. pl = window tops in canvas coordinates. */
static void bl_step(Blood *b, const RPlat *pl, int npl)
{
    for (int i = 0; i < BL_MAXD; i++) {
        BDrop *d = &b->d[i];
        if (!d->alive) continue;
        float x0, y0, x1, y1; bl_drop_box(d, &x0, &y0, &x1, &y1); bl_mark(b, x0, y0, x1, y1);
        float py = d->y;
        d->vy += b->g; d->vx *= 0.993f;
        d->x += d->vx; d->y += d->vy;
        float sy = 0; void *tag = NULL; int hit = 0;
        if (d->y >= b->h) { sy = (float)b->h; hit = 1; }
        for (int k = 0; !hit && k < npl; k++)
            if (py <= pl[k].y && d->y >= pl[k].y && d->x >= pl[k].x0 && d->x <= pl[k].x1) { sy = pl[k].y; tag = pl[k].tag; hit = 1; }
        if (hit) {
            float sp = sqrtf(d->vx * d->vx + d->vy * d->vy);
            bl_stain(b, d->x, sy, d->r * (1.25f + fminf(sp / b->s * 0.09f, 1.0f)), tag);
            d->alive = 0;
            continue;
        }
        if (d->x < -20 || d->x > b->w + 20 || d->y < -2.0f * b->h) { d->alive = 0; continue; }
        bl_drop_box(d, &x0, &y0, &x1, &y1); bl_mark(b, x0, y0, x1, y1);
    }
    for (int i = 0; i < BL_MAXS; i++) {
        BSplat *s = &b->sp[i];
        if (!s->used) continue;
        s->age++;
        if (s->kind == BS_POOL && s->owner && s->r < s->rmax - 0.05f && (s->age & 3) == 0) {   /* grows a little every 4 ticks */
            s->r += (s->rmax - s->r) * 0.024f + 0.04f * b->s;
            if (s->r > s->rmax) s->r = s->rmax;
            bl_mark_splat(b, s);
        }
        if (s->age > s->life) {
            if (((s->age - s->life) & 3) == 0) { s->a = 1.0f - (s->age - s->life) / 110.0f; bl_mark_splat(b, s); }
            if (s->a <= 0) bl_kill_splat(b, s);
        }
    }
}

static void bl_draw_splat(uint32_t *dst, int stride, const int clip[4], const BSplat *s, float sc)
{
    float a = s->a < 0 ? 0 : s->a;
    if (s->kind == BS_POOL) {
        float rx = s->r * 1.9f, ry = fmaxf(s->r * 0.26f, 1.2f * sc);
        bl_ellipse(dst, stride, clip, s->x, s->y - ry * 0.45f, rx, ry, 92, 2, 7, 0.96f * a, 0);
        bl_ellipse(dst, stride, clip, s->x - rx * 0.2f, s->y - ry * 0.85f, rx * 0.45f, ry * 0.28f, 150, 30, 34, 0.55f * a, 0);
        return;
    }
    float rx = s->r * 1.55f, ry = fmaxf(s->r * 0.42f, 0.9f * sc);
    bl_ellipse(dst, stride, clip, s->x, s->y - ry * 0.5f, rx, ry, 120, 4, 10, 0.95f * a, 0);
    int n = 1 + (int)(bl_hash(s->seed, 0) * 3);
    for (int k = 0; k < n; k++) {
        float off = (bl_hash(s->seed, k * 3 + 1) * 2 - 1) * s->r * 2.5f;
        float rr = s->r * (0.22f + bl_hash(s->seed, k * 3 + 2) * 0.3f);
        bl_ellipse(dst, stride, clip, s->x + off, s->y - rr * 0.35f, rr, fmaxf(rr * 0.5f, 0.7f * sc), 120, 4, 10, 0.9f * a, 0);
    }
    bl_ellipse(dst, stride, clip, s->x - rx * 0.25f, s->y - ry * 0.9f, rx * 0.35f, ry * 0.3f, 170, 30, 36, 0.45f * a, 0);
}

/* repaint what changed. Returns 1 and the changed rectangle if anything needs showing. */
static int bl_draw(Blood *b, uint32_t *bits, int rect[4])
{
    if (!b->dirty) return 0;
    int clip[4] = { b->dx0, b->dy0, b->dx1, b->dy1 };
    for (int y = clip[1]; y < clip[3]; y++) memset(bits + (size_t)y * b->w + clip[0], 0, (size_t)(clip[2] - clip[0]) * 4);
    for (int i = 0; i < BL_MAXS; i++) {
        const BSplat *s = &b->sp[i];
        if (!s->used) continue;
        float x0, y0, x1, y1; bl_splat_box(s, &x0, &y0, &x1, &y1);
        if (x1 < clip[0] || x0 > clip[2] || y1 < clip[1] || y0 > clip[3]) continue;
        bl_draw_splat(bits, b->w, clip, s, b->s);
    }
    for (int i = 0; i < BL_MAXD; i++) {
        const BDrop *d = &b->d[i];
        if (!d->alive) continue;
        float st = 1.0f + fminf(fabsf(d->vy) * 0.12f, 1.3f);
        bl_ellipse(bits, b->w, clip, d->x, d->y, d->r, d->r * st, 150, 8, 14, 0.95f, 0);
    }
    memcpy(rect, clip, sizeof(clip));
    b->dirty = 0;
    return 1;
}

/* ---------------------------------------------------------------- wounds that stay on the body */
#define MAX_WOUNDS 12
typedef struct { int k, fi; float along, perp, size, drip, dripmax; uint32_t seed; } Wound;

/* which joint each joint hangs off (gives every body part a direction): head->neck, neck->pelvis, ... */
static const int RD_PARENT[11] = { 1, 2, 1, 1, 3, 1, 5, 2, 7, 2, 9 };

/* pts: the 11 joints (px) for a jointed body, or { head, feet } for a rigid one (Mina) */
static void wound_axis(const float pts[][2], int rigid, int k, float *dx, float *dy)
{
    int a = rigid ? 0 : k, c = rigid ? 1 : RD_PARENT[k];
    float x = pts[a][0] - pts[c][0], y = pts[a][1] - pts[c][1], L = sqrtf(x * x + y * y);
    if (L < 1e-3f) { *dx = 0; *dy = -1; return; }
    *dx = x / L; *dy = y / L;
}

/* remember a hit at (hx, hy) relative to the nearest body part */
static void wound_make(Wound *w, const float pts[][2], int rigid, int fi, float s, float hx, float hy, float head_r)
{
    int k = 0;
    if (!rigid) {
        float bd = 1e18f;
        for (int i = 0; i < 11; i++) {
            float dx = pts[i][0] - hx, dy = pts[i][1] - hy, d = sqrtf(dx * dx + dy * dy) - (i == 0 ? head_r * 0.8f : 0);
            if (d < bd) { bd = d; k = i; }
        }
    }
    float dx, dy; wound_axis(pts, rigid, k, &dx, &dy);
    float nx = -dy, ny = dx, rx = hx - pts[k][0], ry = hy - pts[k][1];
    w->k = k; w->fi = fi;
    w->along = (rx * dx + ry * dy) / s;
    w->perp = (rx * nx + ry * ny) / s;
    float lim = rigid ? 9.0f : (k == 0 ? head_r / s * 0.72f : (k <= 2 ? 7.5f : 2.2f));
    if (w->perp > lim) w->perp = lim;
    if (w->perp < -lim) w->perp = -lim;
    if (k == 0 && !rigid && w->along > head_r / s * 0.8f) w->along = head_r / s * 0.8f;
    w->size = bl_frand(0.85f, 1.15f);
    w->drip = 0; w->dripmax = bl_frand(3.0f, 8.5f);
    w->seed = bl_rand();
}

static void wound_xy(const Wound *w, const float pts[][2], int rigid, int fi, float s, float *x, float *y)
{
    float dx, dy; wound_axis(pts, rigid, w->k, &dx, &dy);
    float nx = -dy, ny = dx, perp = w->perp * (fi == w->fi ? 1.0f : -1.0f);
    int base = rigid ? 0 : w->k;
    *x = pts[base][0] + (w->along * dx + perp * nx) * s;
    *y = pts[base][1] + (w->along * dy + perp * ny) * s;
}

static void wound_draw(uint32_t *dst, int stride, const int clip[4], const Wound *w, float x, float y, float s)
{
    float r = fmaxf(2.1f * s * w->size, 1.7f);              /* never smaller than ~3 px across */
    float sd = fmaxf(s, 0.9f);
    for (int i = 0; i < 4; i++) {                    /* spatter around it */
        float ang = bl_hash(w->seed, i) * 6.2832f, dist = r * (1.3f + bl_hash(w->seed, i + 9) * 1.4f);
        float rr = sd * (0.35f + bl_hash(w->seed, i + 17) * 0.45f);
        bl_ellipse(dst, stride, clip, x + cosf(ang) * dist, y + sinf(ang) * dist, rr, rr, 130, 4, 12, 0.9f, 1);
    }
    if (w->drip > 0.4f) {                            /* a trickle running down */
        float len = w->drip * sd, x0 = x + (bl_hash(w->seed, 30) - 0.5f) * r * 0.6f;
        for (float t = 0; t < len; t += 0.55f * sd) {
            float rr = sd * (0.78f - 0.22f * t / len);
            bl_ellipse(dst, stride, clip, x0, y + r * 0.4f + t, rr, rr, 128, 3, 11, 0.95f, 1);
        }
        bl_ellipse(dst, stride, clip, x0, y + r * 0.4f + len, sd * 1.0f, sd * 1.2f, 128, 3, 11, 0.95f, 1);
    }
    bl_ellipse(dst, stride, clip, x, y, r, r * 0.92f, 135, 4, 12, 0.97f, 1);
    bl_ellipse(dst, stride, clip, x + r * 0.1f, y + r * 0.05f, r * 0.55f, r * 0.5f, 52, 0, 4, 0.97f, 1);
    bl_ellipse(dst, stride, clip, x - r * 0.35f, y - r * 0.4f, r * 0.25f, r * 0.18f, 205, 70, 70, 0.6f, 1);
}

/* ---------------------------------------------------------------- guns */
/* imp: impulse on the part that is hit (the whole body weighs 1), shove: speed given to every part (px/s) */
typedef struct { const wchar_t *name; float dmg, imp, shove, power; int drops, pellets, rate; } Weapon;
enum { GUN_PISTOL, GUN_SHOTGUN, GUN_MACHINE, GUN_COUNT };
static const Weapon WEAPONS[GUN_COUNT] = {
    /* name            damage impulse shove spray drops pellets ticks-between-shots (0 = one per click) */
    { L"Pistol",       1.00f,  430,    80, 1.00f, 26, 1, 0 },
    { L"Shotgun",      2.00f,  950,   260, 1.35f, 16, 4, 0 },
    { L"Machine gun",  0.34f,  190,    30, 0.80f, 10, 1, 3 },
};

static void wound_add(Wound *ws, int *n, const Wound *w)
{
    if (*n >= MAX_WOUNDS) { memmove(ws, ws + 1, sizeof(Wound) * (MAX_WOUNDS - 1)); *n = MAX_WOUNDS - 1; }
    ws[(*n)++] = *w;
}

/* trickles get longer over time; returns 1 when the picture changed */
static int wounds_tick(Wound *ws, int n)
{
    int ch = 0;
    for (int i = 0; i < n; i++) {
        float o = ws[i].drip;
        if (o >= ws[i].dripmax) continue;
        ws[i].drip = fminf(o + 0.045f, ws[i].dripmax);
        if ((int)(o * 2) != (int)(ws[i].drip * 2)) ch = 1;
    }
    return ch;
}
