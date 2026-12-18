/* One action per character that nobody else does. Each runs as a scripted on-ground act (ST_EVENT / ACT_SCENE), so being
 * grabbed, hit, shot, thrown or losing the window underneath ends it through the engine's own paths; uq_tick then tidies
 * up. Props are painted into the pet's own picture (uq_draw, from dressed()), in "grid units" measured from the feet,
 * x forwards and y up. Anything that falls, bounces, swings or hops is integrated with gravity. Included by winplay.h. */
enum { UQ_NONE, UQ_REWIND, UQ_FAST, UQ_SWEEP, UQ_YOYO, UQ_CAN, UQ_MIRROR, UQ_BOX, UQ_TEA, UQ_DIRT,      /* order = CHARS */
       UQ_LAPTOP, UQ_SHOTGUN, UQ_SANDWICH, UQ_REBOOT, UQ_VISOR, UQ_CAT, UQ_CASTLE, UQ_TRAIN, UQ_PARTNER };
_Static_assert(UQ_WINGS == UQ_PARTNER + 1, "UQ_WINGS");
#define UQ_HIST 90
static struct { float x; signed char facing; unsigned char frame; } g_uqh[UQ_HIST];   /* Clockwise's last few seconds */
static int g_uqh_n;            /* (the test harness sets the second) */
static unsigned g_uq_next;

/* ---- painting (only onto the canvas of the pet doing it) */
typedef struct { uint32_t *px; int w, h; double s, ox, oy; int dir; } Pic;
static void pic_px(Pic *c, int x, int y, uint32_t col) { if (x >= 0 && y >= 0 && x < c->w && y < c->h) c->px[(size_t)y * c->w + x] = col; }
#define INK 0xff17141cu
static void pic_blob(Pic *c, double ax, double ay, double bx, double by, double r, uint32_t col)     /* a fat line */
{
    double x0 = c->ox + c->dir * ax * c->s, y0 = c->oy - ay * c->s, x1 = c->ox + c->dir * bx * c->s, y1 = c->oy - by * c->s, R = r * c->s;
    if (R < 0.7) R = 0.7;
    double dx = x1 - x0, dy = y1 - y0, L2 = dx * dx + dy * dy;
    for (int y = (int)(fmin(y0, y1) - R); y <= (int)(fmax(y0, y1) + R) + 1; y++)
        for (int x = (int)(fmin(x0, x1) - R); x <= (int)(fmax(x0, x1) + R) + 1; x++) {
            double u = L2 > 0 ? clampd(((x + 0.5 - x0) * dx + (y + 0.5 - y0) * dy) / L2, 0, 1) : 0;
            double ex = x + 0.5 - x0 - u * dx, ey = y + 0.5 - y0 - u * dy;
            if (ex * ex + ey * ey <= R * R) pic_px(c, x, y, col);
        }
}
static void pic_line(Pic *c, double ax, double ay, double bx, double by, double r, uint32_t col) { pic_blob(c, ax, ay, bx, by, r + 1.3, INK); pic_blob(c, ax, ay, bx, by, r, col); }
static void pic_disc(Pic *c, double x, double y, double r, uint32_t col) { pic_line(c, x, y, x, y, r, col); }
static void pic_fill(Pic *c, double x, double y, double w, double h, uint32_t col)                    /* corner (x,y), y up */
{
    double a = c->ox + c->dir * x * c->s, b = c->ox + c->dir * (x + w) * c->s;
    int x0 = (int)fmin(a, b), x1 = (int)fmax(a, b), y0 = (int)(c->oy - (y + h) * c->s), y1 = (int)(c->oy - y * c->s);
    for (int yy = y0; yy < y1; yy++) for (int xx = x0; xx < x1; xx++) pic_px(c, xx, yy, col);
}
static void pic_box(Pic *c, double x, double y, double w, double h, uint32_t col) { pic_fill(c, x - 1.5, y - 1.5, w + 3, h + 3, INK); pic_fill(c, x, y, w, h, col); }
/* tiny 3x5 letters, never mirrored; centred on grid x */
static void pic_text(Pic *c, double x, double y, const char *t, double size, uint32_t col)
{
    static const struct { char ch; unsigned short bits; } F[] = {
        { 'R', 0x6BAD }, { 'O', 0x2B6A }, { 'C', 0x3923 }, { 'K', 0x5BAD }, { 'S', 0x388E }, { 'G', 0x396B }, { 'I', 0x7497 }, { 'T', 0x7492 },
        { 'P', 0x6BA4 }, { 'U', 0x5B6F }, { 'H', 0x5BED }, { 'D', 0x6B6E }, { 'M', 0x5FED }, { '>', 0x4454 }, { '<', 0x1511 }, { '^', 0x2A00 },
        { '?', 0x6282 }, { '!', 0x2482 }, { '-', 0x01C0 }, { 'v', 0x002A }, { 'x', 0x0AA8 }, { 'o', 0x0AAA }, { '_', 0x0007 }, { '+', 0x05D0 } };
    int n = (int)strlen(t), px = (int)(size * c->s + 0.5); if (px < 1) px = 1;
    int x0 = (int)(c->ox + c->dir * x * c->s) - (n * 4 - 1) * px / 2, y0 = (int)(c->oy - y * c->s) - 5 * px / 2;
    for (int i = 0; i < n; i++) for (int k = 0; k < (int)(sizeof F / sizeof F[0]); k++) if (F[k].ch == t[i])
        for (int b = 0; b < 15; b++) if (F[k].bits & (1 << (14 - b)))
            for (int yy = 0; yy < px; yy++) for (int xx = 0; xx < px; xx++) pic_px(c, x0 + i * 4 * px + (b % 3) * px + xx, y0 + (b / 3) * px + yy, col);
}

/* ---- where the body is, in grid units */
static double uq_hx(Pet *p, int fr)                                     /* the near hand */
{
    if (fr >= F_COUNT) { need_frame(p, p->facing > 0, fr); return (p->xhand[p->facing > 0][fr - F_COUNT][0] - as_x(p)) / p->s * p->facing; }
    return (FS(p)->joint[p->facing > 0][fr][J_AN][0] * 0.1 - CV_W * 0.5) * p->facing;
}
static double uq_hy(Pet *p, int fr)
{
    if (fr >= F_COUNT) { need_frame(p, p->facing > 0, fr); return (as_y(p) - p->xhand[p->facing > 0][fr - F_COUNT][1]) / p->s; }
    return CV_GROUND - FS(p)->joint[p->facing > 0][fr][J_AN][1] * 0.1;
}
static double uq_headx(Pet *p, int fr) { return (FS(p)->head[p->facing > 0][TBL(fr)][0] * 0.1 - CV_W * 0.5) * p->facing; }
static double uq_heady(Pet *p, int fr) { return CV_GROUND - FS(p)->head[p->facing > 0][TBL(fr)][1] * 0.1; }
static double uq_headr(Pet *p) { return FS(p)->head_r10 * 0.1; }
static double uq_grav(Pet *p) { return (g_world.g > 100 ? g_world.g : 100) / p->s / (TPS * (double)TPS); }   /* grid units per tick^2 */

/* ---- loose things: crumbs, shells, a can, clods of earth */
static void uq_bit(Pet *p, int kind, double x, double y, double vx, double vy)
{
    for (int i = 0; i < UQ_BITS; i++) if (!p->bit[i].kind) { p->bit[i].kind = kind; p->bit[i].x = x; p->bit[i].y = y; p->bit[i].vx = vx; p->bit[i].vy = vy; p->bit[i].age = 0; return; }
}
static void uq_bits_step(Pet *p)
{
    double g = uq_grav(p);
    for (int i = 0; i < UQ_BITS; i++) {
        UqBit *b = &p->bit[i]; if (!b->kind) continue;
        b->vy -= g; b->x += b->vx; b->y += b->vy;
        if (b->y < 3) { b->y = 3; b->vy = -b->vy * 0.42; b->vx *= 0.7; if (b->vy < 1.2) b->vy = 0; }
        if (b->x > 92 || b->x < -92) { b->x = clampd(b->x, -92, 92); b->vx = -b->vx * 0.5; }
        if (++b->age > 2 * TPS) b->kind = 0;
    }
}

static void ga_end(void);
static int start_gang(int kind, int lead);
static void uq_end(Pet *p)
{
    int was = p->uq;
    p->uq = 0; p->gen++; p->hop = 0; p->shown_frame = -1; if (p->st != ST_BYE) p->alpha = 255;
    memset(p->bit, 0, sizeof p->bit);
    if (!has_extras(p)) { free(p->dress); p->dress = NULL; }                       /* nothing keeps a second picture around */
    if (p->alive && p->st == ST_EVENT && p->act == ACT_SCENE) act_end(p);
    if (was == UQ_CASTLE || was == UQ_PARTNER) {                                   /* never leave the other half mid-air */
        Pet *o = &g_pets[p->uq_with];
        if (o->alive && (o->uq == UQ_CASTLE || o->uq == UQ_PARTNER)) uq_end(o);
    }
}
static int uq_busy(void) { int n = 0; for (int i = 0; i < WHO_COUNT; i++) n += g_pets[i].alive && g_pets[i].uq != 0 && g_pets[i].uq <= UQ_PARTNER; return n; }
static int uq_free(Pet *p) { return sc_free(p) && !p->uq && (p->st == ST_STAND || p->st == ST_WALK); }
static void uq_begin(Pet *p, int kind)
{
    act_begin(p, ACT_SCENE, 100000);
    p->uq = kind; p->uq_t = 0; p->uq_ph = 0; p->uq_a = p->uq_b = 0; p->uq_x = p->px; p->gen++;
    memset(p->bit, 0, sizeof p->bit);
}
#include "gangs.h"
static int start_unique(Pet *p)
{
    if (p->who == WHO_AADEN) {                          /* his one: tells Trey to work on jumpline (needs Trey close by) */
        if (!uq_free(p) || !jl_ok(p) || !start_gang(GX_JUMPLINE, p->who)) return 0;
        say(p, L"hold on", 25); return 1;
    }
    if (p->who < 0 || p->who >= 17 /* one per character */ || !uq_free(p)) return 0;
    int kind = p->who + 1;
    if (kind == UQ_YOYO && rnd(0, 1) && start_heli(p)) return 1;                                                     /* Yottsu's other one */
    if (kind == UQ_FAST) { if (ga_target(p, 700) < 0 || !start_gang(GX_YAMS, p->who)) return 0; say(p, L"YAM TIME!!", 45); return 1; }          /* Counterclockwise */
    if (kind == UQ_REBOOT) { if (ga_target(p, 700) < 0 || !start_gang(GX_LAPTOP, p->who)) return 0; say(p, L"booting RockOS...", 45); return 1; }
    if (kind == UQ_SHOTGUN && ga_target(p, 700) >= 0 && start_gang(GX_SHOT, p->who)) { say(p, L"free lunch bro", 45); return 1; }
    if (kind == UQ_VISOR && rnd(0, 1) && start_fly(p)) return 1;                                                    /* Kai's other one */
    if (kind == UQ_LAPTOP && rnd(0, 1) && start_headhop(p)) return 1;                                               /* Trey's */
    double l, r; int el, er; walk_bounds(p, &l, &r, &el, &er);
    if (kind == UQ_CASTLE) {                            /* needs somebody else on the same surface */
        int best = -1;
        for (int i = 0; i < WHO_COUNT; i++) { Pet *o = &g_pets[i]; if (i != p->who && uq_free(o) && o->plat == p->plat && fabs(o->px - p->px) > 60 * p->s && fabs(o->px - p->px) < 320 * p->s && (best < 0 || rnd(0, 1))) best = i; }
        if (best < 0) return 0;
        Pet *o = &g_pets[best];
        uq_begin(p, kind); uq_begin(o, UQ_PARTNER);
        p->uq_with = best; o->uq_with = p->who; o->uq_x = o->px;
        p->facing = o->px > p->px ? 1 : -1; o->facing = -p->facing;
        say(p, L"CASTLE!", 45);
        return 1;
    }
    if ((kind == UQ_REWIND || kind == UQ_FAST) && r - l < 220 * p->s) return 0;
    uq_begin(p, kind);
    if (kind == UQ_REWIND || kind == UQ_FAST) { p->facing = p->px - l > r - p->px ? -1 : 1; g_uqh_n = 0; }
    static const wchar_t *const line[] = { L"watch my hands go round", L"fast forwarddd!!", L"i should tidy up.", L"wanna see a trick?", L"white monster time",
        L"my hair is perfect today.", L"box time :3", L"tea time? \x2665", L"see ya", L"ok let me push this", L"free lunch bro", L"sandwich time, bonjour",
        L"Rebooting RockOS...", L"visor test~", L"here kitty kitty", 0, L"Tunnelbanan!" };
    if (line[kind - 1]) say(p, line[kind - 1], 50);
    return 1;
}

/* one behaviour tick of the action. Returns 0 when it is over. */
static int uq_step(Pet *p)
{
    int t = ++p->uq_t, sec = TPS;
    double l, r; int el, er; walk_bounds(p, &l, &r, &el, &er);
    double s = p->s;
    p->frame = F_STAND;
    uq_bits_step(p);
    switch (p->uq) {
    case UQ_REWIND:
        if (!p->uq_ph) {                                /* does a little stroll, remembering every step */
            p->px = clampd(p->px + p->facing * 2.2 * s * 30 / TPS, l, r);
            p->frame = F_WALK0 + (t / 4) % 6;
            if (t == 2 * sec / 2) p->facing = -p->facing;
            if (t == 3 * sec / 2) p->frame = F_WAVE0;
            if (g_uqh_n < UQ_HIST) { g_uqh[g_uqh_n].x = (float)(p->px - p->uq_x); g_uqh[g_uqh_n].facing = (signed char)p->facing; g_uqh[g_uqh_n].frame = (unsigned char)p->frame; g_uqh_n++; }
            if (g_uqh_n >= UQ_HIST || t >= 2 * sec) { p->uq_ph = 1; say(p, L"<< REWIND <<", 50); }
            return 1;
        }
        if (g_uqh_n <= 0) return t < 8 * sec && ++p->uq_ph < sec / 2;
        --g_uqh_n;
        p->px = clampd(p->uq_x + g_uqh[g_uqh_n].x, l, r); p->facing = g_uqh[g_uqh_n].facing; p->frame = g_uqh[g_uqh_n].frame;
        p->uq_a += 0.45;
        return 1;
    case UQ_FAST:
        p->px += p->facing * 9 * s * 30 / TPS;
        if (p->px >= r || p->px <= l) { p->px = clampd(p->px, l, r); p->facing = -p->facing; p->uq_ph++; }
        p->frame = XF_SPRINT0 + t % 8;
        return t < 3 * sec;
    case UQ_SWEEP:
        p->frame = XF_ANIM(AN_BROOM, (t / (sec / 3)) % 2);
        p->px = clampd(p->px + p->facing * 0.35 * s, l, r);
        if (t % (sec / 3) == 1) for (int i = 0; i < 3; i++) uq_bit(p, 1, 52 + rnd(-4, 8), 6, 0.3 * rnd(2, 7), 0.3 * rnd(1, 6));
        return t < 4 * sec;
    case UQ_YOYO: {                                     /* a weight on a string: it drops, swings, and is reeled back */
        p->frame = XF_ANIM(AN_HOLD, 1);
        double g = uq_grav(p), maxL = uq_hy(p, p->frame) - 8; if (maxL > 62) maxL = 62;
        if (t == 1) { p->uq_a = 0.25; p->uq_b = 0; p->uq_len = 8; p->uq_v = 0; }
        double cycle = fmod(t / (double)sec, 1.6), want = cycle < 1.1 ? maxL : 8;
        p->uq_v += cycle < 1.1 ? g * 0.6 : -g * 0.9; p->uq_len += p->uq_v;
        if (p->uq_len >= maxL) { p->uq_len = maxL; p->uq_v = -p->uq_v * 0.25; }
        if (p->uq_len <= 8) { p->uq_len = 8; p->uq_v = 0; if (want > 8) p->uq_b += 0.09; }        /* a flick of the wrist */
        p->uq_b += -g / (p->uq_len > 12 ? p->uq_len : 12) * sin(p->uq_a);                          /* pendulum */
        p->uq_b *= 0.995; p->uq_a += p->uq_b;
        return t < 5 * sec;
    }
    case UQ_CAN:
        if (t < 2 * sec) p->frame = t < sec / 2 ? XF_ANIM(AN_HOLD, 1) : XF_ANIM(AN_SIP, (t / (sec / 3)) % 2);
        else if (t < 2 * sec + sec / 4) p->frame = XF_ANIM(AN_HOLD, 0);
        else { if (!p->uq_ph) { p->uq_ph = 1; uq_bit(p, 2, uq_hx(p, XF_ANIM(AN_HOLD, 0)), uq_hy(p, XF_ANIM(AN_HOLD, 0)), 2.6, 4.5); say(p, L"yeet. WIRED.", 45); }
               p->frame = XF_ANIM(AN_SHIVER, t % 2); }
        return t < 4 * sec;
    case UQ_MIRROR:
        p->frame = t < 2 * sec ? XF_ANIM(AN_HOLD, 0) : XF_ANIM(AN_SIP, (t / (sec / 4)) % 2);      /* looks, then flips her hair */
        if (t > 2 * sec && t % 4 == 0) uq_bit(p, 3, uq_headx(p, F_STAND) - 14 - rnd(0, 14), uq_heady(p, F_STAND) + rnd(-10, 10), -0.2 * rnd(1, 6), 0.3 * rnd(2, 8));
        if (t == 2 * sec) say(p, L"flawless.", 45);
        return t < 4 * sec;
    case UQ_BOX: {
        if (t == 1) { p->uq_len = 165; p->uq_v = 0; }
        if (t < 3 * sec) { p->uq_v -= uq_grav(p); p->uq_len += p->uq_v; if (p->uq_len < 0) { p->uq_len = 0; p->uq_v = -p->uq_v * 0.3; if (p->uq_v < 1.5) p->uq_v = 0; } }
        else { if (t == 3 * sec) { p->uq_v = 7.5; say(p, L"SURPRISE :3", 45); } p->uq_v -= uq_grav(p); p->uq_len += p->uq_v; }   /* flings it off */
        p->frame = t > sec && t < 3 * sec ? F_SIT : F_STAND;
        if (t > 3 * sec) p->frame = XF_ANIM(AN_CHEER, (t / 6) % 2);
        return t < 4 * sec;
    }
    case UQ_TEA:
        p->frame = t < 2 * sec ? XF_ANIM(AN_HOLD, 0) : XF_ANIM(AN_SIP, (t / (sec / 2)) % 2);
        if (t == 3 * sec) say(p, L"mmm~ lovely", 45);
        return t < 5 * sec;
    case UQ_DIRT: {                                     /* No Name blinks out, and is somewhere else */
        int out = sec, gone = sec + sec / 3, in = 2 * sec + sec / 3;
        p->frame = XF_ANIM(AN_SHIVER, (t / 3) % 2);
        if (t < out) p->alpha = 255 - 255 * t / out;
        else if (t < gone) {
            p->alpha = 0;
            if (t == out) {
                int c[64], n = 0; double hw = half_w(p);
                for (int i = 0; i < g_nplats && n < 64; i++) { Plat *q = &g_plats[i]; if (!q->bot && q->x1 - q->x0 > 2 * hw + 20 && q->y > p->work_t + 160 * s && q->y < p->work_b - 80 * s && q->x0 < p->work_r - hw && q->x1 > p->work_l + hw) c[n++] = i; }
                Window w = 0; double x = p->work_l + hw + rnd(0, (int)(p->work_r - p->work_l - 2 * hw));
                if (n && rnd(0, 99) < 50) { Plat *q = &g_plats[c[rand() % n]]; w = q->win; x = clampd(q->x0 + rnd(0, (int)(q->x1 - q->x0)), q->x0 + hw, q->x1 - hw); }
                p->px = x; attach_plat(p, w, 0);
                p->py = (p->plat ? p->plat_wt : p->work_b) - frame_low(p, F_STAND);
            }
        } else if (t < in) { p->alpha = 255 * (t - gone) / (in - gone); if (t == gone + 2) say(p, L"...huh? where am i", 45); }
        else return 0;
        if ((t < out || t > gone) && t % 3 == 0) uq_bit(p, 5, rnd(-24, 24), rnd(20, 130), 0, 0.1 * rnd(5, 20));
        return 1;
    }
    case UQ_LAPTOP:
        p->frame = F_SIT;
        if (t == 3 * sec) say(p, L"pushed to main lol", 55);
        return t < 4 * sec + sec / 2;
    case UQ_SHOTGUN: {
        int k = t % sec;
        p->frame = XF_ANIM(AN_POINT, k < sec / 6);
        if (k == 1 && t < 3 * sec) { uq_bit(p, 6, uq_hx(p, p->frame), uq_hy(p, p->frame) + 5, -0.2 * rnd(8, 16), 0.3 * rnd(12, 18)); p->px = clampd(p->px - p->facing * 3 * s, l, r); plat_shot_sound(1); }
        if (t == 3 * sec) say(p, L"that wad had it coming", 50);
        return t < 4 * sec;
    }
    case UQ_SANDWICH:
        p->frame = (t / (sec / 2)) % 2 ? XF_ANIM(AN_SIP, 0) : XF_ANIM(AN_HOLD, 1);
        if (t % sec == 3 * sec / 4) { p->uq_ph++; for (int i = 0; i < 3; i++) uq_bit(p, 7, uq_hx(p, XF_ANIM(AN_SIP, 0)), uq_hy(p, XF_ANIM(AN_SIP, 0)) - 3, 0.2 * rnd(-4, 8), 0.2 * rnd(0, 6)); }
        if (p->uq_ph >= 4) { say(p, L"magnifique.", 45); return 0; }
        return 1;
    case UQ_REBOOT:
        p->frame = t < 3 * sec ? F_STAND_BLINK : XF_ANIM(AN_CHEER, (t / 6) % 2);
        if (t == 3 * sec) say(p, L"RockOS never crashes!", 55);
        return t < 4 * sec;
    case UQ_VISOR:
        p->frame = XF_ANIM(AN_SHRUG, (t / sec) % 2);
        if (t == sec) say(p, L"\x3053\x3093\x306b\x3061\x306f!", 35);
        if (t == 3 * sec) say(p, L"\x4f60\x597d!", 35);
        return t < 6 * sec;
    case UQ_CAT: {                                      /* the cat trots in, leaps up onto her head, curls up, hops off */
        double headx = uq_headx(p, F_STAND), heady = uq_heady(p, F_STAND) + uq_headr(p), g = uq_grav(p);
        p->frame = F_STAND;
        if (t == 1) { p->uq_a = 78; p->uq_b = 0; p->uq_ph = 0; }
        if (p->uq_ph == 0) { p->uq_a -= 1.4; if (p->uq_a <= 45) { double T = 0.55 * TPS; p->uq_ph = 1; p->uq_v = (heady - p->uq_b) / T + 0.5 * g * T; p->uq_len = (headx - p->uq_a) / T; } }
        else if (p->uq_ph == 1) { p->uq_v -= g; p->uq_a += p->uq_len; p->uq_b += p->uq_v; if (p->uq_v < 0 && p->uq_b <= heady) { p->uq_b = heady; p->uq_a = headx; p->uq_ph = 2; p->uq_t = sec * 2; say(p, L"the cat tree", 45); } }
        else if (p->uq_ph == 2) { p->uq_a = headx; p->uq_b = heady; if (t > sec * 5) { p->uq_ph = 3; p->uq_v = 4; p->uq_len = -2.0; } }
        else { p->uq_v -= g; p->uq_a += p->uq_len; p->uq_b += p->uq_v; if (p->uq_b <= 0) return 0; }
        if (p->uq_a < -85) return 0;
        return t < 8 * sec;
    }
    case UQ_CASTLE: case UQ_PARTNER: {                  /* both leap, on true parabolas, into each other's spots */
        Pet *o = &g_pets[p->uq_with];
        if (!o->alive || (o->uq != UQ_CASTLE && o->uq != UQ_PARTNER)) return 0;
        int wait = sec / 2, fly = sec;
        if (t <= wait) { p->frame = F_LAND; return 1; }
        double u = (t - wait) / (double)fly;
        if (t == wait + 1) p->uq_a = o->uq_x;
        if (u >= 1) { p->px = clampd(p->uq_a, l, r); p->hop = 0; p->frame = F_LAND; return t < wait + fly + sec / 4; }
        p->px = clampd(p->uq_x + (p->uq_a - p->uq_x) * u, l, r);
        p->hop = -4 * u * (1 - u) * (p->uq == UQ_CASTLE ? 150 : 80) * s;
        p->frame = XF_LEAP;
        return 1;
    }
    case UQ_TRAIN:
        p->frame = t < sec ? XF_ANIM(AN_POINT, 0) : F_WAVE0 + (t / 5) % 2;
        if (t == 2 * sec) say(p, L"Slussen! T-centralen!", 55);
        return t < 6 * sec;
    }
    return 0;
}

static void uq_draw(Pet *p, uint32_t *buf, int fr)
{
    Pic c = { buf, p->fw, p->fh, p->s, p->fw * 0.5, CV_GROUND * p->s, p->facing };
    int t = p->uq_t, sec = TPS;
    if (p->uq >= GX_HIGHFIVE) { ga_draw(p, buf); return; }
    double hx = uq_hx(p, fr), hy = uq_hy(p, fr), ex = uq_headx(p, fr), ey = uq_heady(p, fr), er = uq_headr(p);
    switch (p->uq) {
    case UQ_WINGS: {
        double flap = sin(p->uq_t * 0.7) * 26;
        for (int side = -1; side <= 1; side += 2) {
            double sx = side * 6, sy = 92, tx = side * 66, ty = sy + 22 + flap;
            pic_line(&c, sx, sy, side * 34, sy + 30 + flap * 0.6, 3.5, 0xffb8d8c0u); pic_line(&c, side * 34, sy + 30 + flap * 0.6, tx, ty, 3, 0xffb8d8c0u);
            for (int i = 1; i <= 4; i++) { double u = i / 4.0, x = sx + (tx - sx) * u, y = sy + 30 * sin(u * M_PI * 0.6) + flap * u; pic_line(&c, x, y, x - side * 6, y - 30 + 8 * u, 4 - u * 1.5, 0xff8ac8a0u); }
        }
        break; }
    case UQ_ROTOR:
        if (p->uq_t > TPS) for (int i = 0; i < 3; i++) {      /* the whoosh of the blades */
            double q = p->uq_t * 0.9 + i * 2.1, py = 0, px = 0;
            for (int k = 0; k <= 5; k++) { double an = q + k * 0.22, x = 92 * cos(an), y = 132 + 12 * sin(an); if (k) pic_blob(&c, px, py, x, y, 1.2, 0xffe8f4ffu); px = x; py = y; }
        }
        break;
    case UQ_REWIND:
        if (p->uq_ph) { double y = fmin(ey + er + 16, 145); pic_disc(&c, ex, y, 11, 0xfff2efe6u);
            pic_line(&c, ex, y, ex + 8 * sin(-p->uq_a * p->facing), y + 8 * cos(p->uq_a), 0.8, 0xffd0303au); pic_line(&c, ex, y, ex, y + 5, 0.8, INK); pic_text(&c, ex - 24, y, "<<", 2.4, 0xff58c8ffu); }
        break;
    case UQ_FAST:
        pic_text(&c, 0, ey + er + 14, ">>", 3.2, 0xffffd23cu);
        for (int i = 0; i < 3; i++) pic_line(&c, -30 - 6 * i, 30 + 26 * i, -58 - 8 * ((t + i) % 3), 30 + 26 * i, 1, 0xffdfe8ffu);
        break;
    case UQ_SWEEP: { double tx = hx + 24, ty = 12;
        pic_line(&c, hx - 8, hy + 16, tx, ty, 1.8, 0xff9a6a38u);
        for (int i = -2; i <= 3; i++) pic_line(&c, tx, ty, tx + i * 4, 1.5, 1.2, 0xffd9b256u);
        for (int i = 0; i < UQ_BITS; i++) if (p->bit[i].kind) pic_disc(&c, p->bit[i].x, p->bit[i].y, 2.2, 0xffb9ab97u);
        break; }
    case UQ_YOYO: { double bx = hx + sin(p->uq_a) * p->uq_len, by = hy - cos(p->uq_a) * p->uq_len;
        pic_blob(&c, hx, hy, bx, by, 0.6, 0xffe8e8f0u); pic_disc(&c, bx, by, 6, 0xffe0344au); pic_disc(&c, bx, by, 1.8, 0xfff4f4f4u);
        break; }
    case UQ_CAN:
        if (!p->uq_ph) { pic_box(&c, hx - 4, hy - 6, 9, 17, 0xfff0f0f0u); pic_text(&c, hx + 0.5, hy + 3, "M", 1.3, 0xff303038u); }
        for (int i = 0; i < UQ_BITS; i++) if (p->bit[i].kind == 2) { double a = p->bit[i].x * 0.25; pic_line(&c, p->bit[i].x - 6 * cos(a), p->bit[i].y - 6 * sin(a), p->bit[i].x + 6 * cos(a), p->bit[i].y + 6 * sin(a), 3.5, 0xfff0f0f0u); }
        break;
    case UQ_MIRROR:
        if (t < 2 * sec) { pic_line(&c, hx, hy - 3, hx + 3, hy + 8, 1.5, 0xffc9a2e8u); pic_disc(&c, hx + 6, hy + 17, 9, 0xffc9a2e8u); pic_disc(&c, hx + 6, hy + 17, 6, 0xffd8f4ffu); pic_blob(&c, hx + 3, hy + 19, hx + 6, hy + 21, 1, 0xffffffffu); }
        for (int i = 0; i < UQ_BITS; i++) if (p->bit[i].kind) { UqBit *b = &p->bit[i]; pic_blob(&c, b->x - 4, b->y, b->x + 4, b->y, 0.8, 0xfffff2a0u); pic_blob(&c, b->x, b->y - 4, b->x, b->y + 4, 0.8, 0xfffff2a0u); }
        break;
    case UQ_BOX: { double top = ey + er + 8, y = p->uq_len, x = t > 3 * sec ? -(t - 3 * sec) * 1.6 : 0;
        if (t < 3 * sec && t > sec) top = ey + er - 4;                       /* she ducks: the box goes right down */
        double w = 66, h = top < 96 ? top : 96;
        double base = y;
        pic_box(&c, x - w / 2, base, w, h, 0xffc08a50u); pic_fill(&c, x - w / 2, base + h - 8, w, 3, 0xff9a6a38u); pic_fill(&c, x - 4, base + h - 26, 8, 26, 0xffd8b684u);
        if (t > sec && t < 3 * sec) { pic_box(&c, x - 17, base + h * 0.5, 34, 11, INK); if ((t / (sec / 3)) % 5) { pic_disc(&c, x - 7, base + h * 0.5 + 5.5, 2.6, 0xffffe070u); pic_disc(&c, x + 7, base + h * 0.5 + 5.5, 2.6, 0xffffe070u); }
            for (int i = -1; i <= 1; i += 2) pic_line(&c, x + i * 16, base + h + 1, x + i * 20, base + h + 24, 3, 0xffe8a23cu); }
        break; }
    case UQ_TEA: {                                      /* pours from the pot in her hand into the cup on its little table, then drinks */
        double cx = uq_hx(p, XF_ANIM(AN_HOLD, 0)) + 22;
        pic_line(&c, cx - 8, 30, cx + 12, 30, 1.6, 0xff8a5a30u); pic_line(&c, cx + 2, 29, cx + 2, 2, 1.6, 0xff8a5a30u);
        if (t < 2 * sec) {
            pic_box(&c, cx - 3, 33, 11, 8, 0xfffafafau);
            pic_disc(&c, hx + 9, hy + 2, 8.5, 0xfff6e6ecu); pic_line(&c, hx, hy + 1, hx + 4, hy - 2, 1.6, 0xfff6e6ecu); pic_line(&c, hx + 15, hy + 3, cx - 1, hy - 1, 1.6, 0xfff6e6ecu); pic_disc(&c, hx + 9, hy + 12, 2.2, 0xffd86a8au);
            pic_blob(&c, cx, hy - 3, cx + 2, 42, 0.9, 0xffa8602cu);
        } else {
            pic_box(&c, hx - 3, hy - 3, 11, 9, 0xfffafafau); pic_line(&c, hx - 5, hy + 3, hx - 7, hy, 0.8, 0xfffafafau);
            for (int i = 0; i < 3; i++) { double k = fmod(t * 0.8 + i * 9, 24); pic_blob(&c, hx + 2 + 3 * sin(k * 0.4), hy + 9 + k, hx + 2 + 3 * sin(k * 0.4 + 1), hy + 13 + k, 0.8, 0xffffffffu); }
        }
        break; }
    case UQ_DIRT:
        for (int i = 0; i < UQ_BITS; i++) if (p->bit[i].kind) { double x = p->bit[i].x, y = p->bit[i].y; pic_blob(&c, x - 3, y, x + 3, y, 0.8, 0xff9ae8ffu); pic_blob(&c, x, y - 3, x, y + 3, 0.8, 0xff9ae8ffu); }
        break;
    case UQ_LAPTOP: {
        double lx = hx + 6, ly = fmax(hy - 5, 4);
        pic_line(&c, lx - 18, ly, lx + 12, ly, 3, 0xffb8bcc8u);                     /* keyboard on his lap... */
        pic_line(&c, lx + 12, ly, lx + 24, ly + 28, 3.5, 0xffb8bcc8u); pic_line(&c, lx + 12, ly + 4, lx + 21, ly + 26, 1.2, 0xff6cf06cu);   /* ...and the lit screen */
        pic_disc(&c, lx + 20, ly + 17, 2, (t / 6) % 2 ? 0xffffffffu : 0xff6cf06cu);
        if (t < 3 * sec && (t / 3) % 2) pic_disc(&c, lx - 8, ly + 4, 2.6, 0xff6e4a34u);
        double bx = ex + 6, by = fmin(ey + er + 18, 144);
        pic_box(&c, bx - 30, by - 10, 60, 20, 0xff14181cu); pic_text(&c, bx, by + 3, t < 3 * sec ? "GIT PUSH" : "PUSHD !", 1.6, 0xff6cf06cu);
        pic_fill(&c, bx - 24, by - 7, 48 * clampd((t - sec) / (2.0 * sec), 0, 1), 3, 0xff6cf06cu);
        break; }
    case UQ_SHOTGUN:
        pic_line(&c, hx - 10, hy - 2, hx + 22, hy + 3, 3, 0xff6a6e78u); pic_line(&c, hx - 14, hy - 8, hx - 6, hy - 1, 3.5, 0xff8a5a30u); pic_line(&c, hx + 2, hy - 3, hx + 12, hy - 1, 2.5, 0xff8a5a30u);
        if (t % sec < sec / 8 && t < 3 * sec) { pic_disc(&c, hx + 30, hy + 4, 7, 0xffffb428u); pic_disc(&c, hx + 30, hy + 4, 3.5, 0xfffff6c0u); }
        for (int i = 0; i < UQ_BITS; i++) if (p->bit[i].kind) pic_line(&c, p->bit[i].x - 2, p->bit[i].y, p->bit[i].x + 2, p->bit[i].y, 1.8, 0xffd03a2eu);
        break;
    case UQ_SANDWICH: {
        double w = 24 - p->uq_ph * 5;
        if (w > 2) { pic_box(&c, hx - 4, hy - 5, w, 4, 0xffe0b06au); pic_fill(&c, hx - 4, hy - 1, w, 2.5, 0xff5cc04au); pic_fill(&c, hx - 4, hy + 1.5, w, 2.5, 0xffd8485au); pic_box(&c, hx - 4, hy + 4, w, 4, 0xffe0b06au); }
        for (int i = 0; i < UQ_BITS; i++) if (p->bit[i].kind) pic_disc(&c, p->bit[i].x, p->bit[i].y, 1.4, 0xffe0b06au);
        break; }
    case UQ_REBOOT: {
        double bx = ex, by = fmin(ey + er + 22, 141);
        pic_box(&c, bx - 32, by - 15, 64, 30, t < 3 * sec ? 0xff1c4fb8u : 0xff1f8a4cu);
        pic_text(&c, bx, by + 7, "ROCKOS", 2, 0xffffffffu);
        if (t < 3 * sec) { pic_box(&c, bx - 24, by - 9, 48, 6, 0xff0c2860u); pic_fill(&c, bx - 24, by - 9, 48 * clampd(t / (3.0 * sec), 0, 1), 6, 0xffffffffu); }
        else pic_text(&c, bx, by - 6, "OK !", 1.8, 0xffffffffu);
        break; }
    case UQ_VISOR: {
        static const char *face[] = { "^_^", ">_<", "o_o", "x_x", "^v^", "?_?" };
        double vx = ex + er * 0.35, vy = ey;
        pic_box(&c, vx - 13, vy - 8, 26, 16, 0xff0c1410u);
        pic_text(&c, vx, vy, face[(t / sec) % 6], 2, (t / sec) % 2 ? 0xffff9a3cu : 0xff7dff6au);
        break; }
    case UQ_CAT: {
        double x = p->uq_a, y = p->uq_b; int sit = p->uq_ph == 2, step = (t / 3) % 2;
        uint32_t fur = 0xffe8913au;
        pic_line(&c, x + 9, y + 8, x + 16, y + (sit ? 7 : 17) + 2 * sin(t * 0.3), 2, fur);
        if (!sit) for (int i = -1; i <= 1; i += 2) pic_line(&c, x + 5 * i, y + 7, x + 5 * i + (step ? 2 : -2), y + 1.5, 1.8, fur);
        pic_line(&c, x - 5, y + 8, x + 7, y + 8, sit ? 6 : 4.5, fur);
        pic_disc(&c, x - 10, y + 12, 6, fur);
        pic_line(&c, x - 14, y + 16, x - 14, y + 21, 1.2, fur); pic_line(&c, x - 7, y + 16, x - 7, y + 21, 1.2, fur);
        if (sit) { pic_blob(&c, x - 13, y + 12, x - 11, y + 12, 0.7, INK); pic_blob(&c, x - 8, y + 12, x - 6, y + 12, 0.7, INK); }
        else { pic_blob(&c, x - 12, y + 13, x - 12, y + 13, 1.1, INK); pic_blob(&c, x - 7, y + 13, x - 7, y + 13, 1.1, INK); }
        break; }
    case UQ_CASTLE:
        if (t < sec) { pic_box(&c, -9, ey + er + 8, 18, 14, 0xfff0ead8u); for (int i = 0; i < 3; i++) pic_box(&c, -9 + i * 7, ey + er + 22, 4, 6, 0xfff0ead8u); }
        break;
    case UQ_TRAIN: {
        if (t < 2 * sec) { pic_line(&c, hx, hy - 8, hx, hy + 14, 1.2, 0xff8a8e98u); pic_disc(&c, hx, hy + 24, 11, 0xff1f64c8u); pic_text(&c, hx, hy + 24, "T", 2.6, 0xffffffffu); }
        double x = -150 + (t % (3 * sec)) * 300.0 / (3 * sec);                /* round and round at his feet, clipped to the picture */
        pic_blob(&c, -88, 1.5, 88, 1.5, 0.8, 0xff6a5a4au);
        for (int i = 0; i < 3; i++) { double cx = x - i * 31; if (cx < -84 || cx > 58) continue;
            pic_box(&c, cx, 6, 27, 17, 0xff2f8a5au); pic_fill(&c, cx + 3, 13, 8, 7, 0xffd8f4ffu); pic_fill(&c, cx + 15, 13, 8, 7, 0xffd8f4ffu); pic_disc(&c, cx + 6, 5, 3.4, 0xff30303au); pic_disc(&c, cx + 21, 5, 3.4, 0xff30303au); }
        break; }
    }
}

static void uq_tick(void)
{
    for (int i = 0; i < WHO_COUNT; i++) {
        Pet *p = &g_pets[i];
        if (!p->uq) continue;
        if (!p->alive) { p->uq = 0; continue; }
        if (p->uq >= GX_HIGHFIVE) { if (!g_ga.kind) uq_end(p); continue; }                            /* (ga_tick runs those) */
        if (p->uq == UQ_ROTOR) { if (p->st != ST_BRIDGE || p->pup != PUP_HELI) uq_end(p); continue; }
        if (p->uq == UQ_WINGS) { if (p->st != ST_BRIDGE || p->pup != PUP_FLY) uq_end(p); else { p->uq_t++; p->gen++; } continue; }
        if (p->st != ST_EVENT || p->act != ACT_SCENE) { uq_end(p); continue; }   /* grabbed, hit, thrown, its window gone... */
        if (!uq_step(p)) { uq_end(p); continue; }
        p->gen++;                                                               /* the props moved: redraw */
    }
    ga_tick();
    if (g_uq_hold_random || g_tick < g_uq_next) return;
    int first = !g_uq_next;
    g_uq_next = g_tick + (unsigned)(rnd(5, 12) * TPS);
    if (first || g_gun || uq_busy() >= 2) return;                              /* never more than two at once */
    int c[WHO_COUNT], n = 0;
    for (int i = 0; i < WHO_COUNT; i++) if (uq_free(&g_pets[i])) c[n++] = i;
    if (n) start_unique(&g_pets[c[rand() % n]]);
}
