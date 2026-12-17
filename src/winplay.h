/* Playing WITH windows: shaking them by stomping, dragging them down with their weight, stretching them wider,
 * standing on their bottom edge, and a body bridge between two windows for a cannonball. Also the extra tricks.
 * Included by events.h. The platform moves real windows in plat_win_nudge(). */
static const wchar_t *HEAVE_L[] = { L"heave!!", L"pull!!", L"hnnng", L"one, two, PULL", L"it's moving!" };
static const wchar_t *STOMP_L[] = { L"earthquake!!", L"shake it!", L"STOMP", L"wake up, window!" };
static const wchar_t *STRETCH_L[] = { L"biggerrr", L"stretch it!", L"my arms!!", L"more room!" };
static const wchar_t *BRIDGE_L[] = { L"make a bridge!", L"hold my legs", L"don't let go", L"i am the floor now" };

/* may this window be moved: not maximised, and it stays on the screen */
static int win_nudge(Pet *p, Window w, int dx, int dy, int dw, int dh)
{
    int x0, yt, x1, yb;
    if (!g_winmove || !w || !win_rect(w, &x0, &yt, &x1, &yb)) return 0;
    if (x1 - x0 >= p->work_r - p->work_l - 40 && yb - yt >= p->work_b - p->work_t - 40) return 0;
    if (x0 + dx < p->work_l - 2 && dx < 0) dx = 0;
    if (x1 + dx + dw > p->work_r + 2 && dx + dw > 0) { dx = 0; dw = 0; }
    if (yt + dy < p->work_t && dy < 0) dy = 0;
    if (yb + dy + dh > p->work_b - 2 && dy + dh > 0) { dy = 0; dh = 0; }
    if (!dx && !dy && !dw && !dh) return 0;
    g_quiet_win = w; g_quiet_until = g_frame + 30;          /* we moved it: riders follow instead of being flung */
    plat_win_nudge(w, dx, dy, dw, dh);
    return 1;
}
static void act_nudge_stomp(Pet *p, int step)          /* one step of a shake; the steps add up to nothing */
{
    static const int sx[8] = { 7, -12, 11, -10, 8, -6, 3, -1 }, sy[8] = { 8, -8, 6, -6, 4, -4, 2, -2 };
    if (p->plat && step >= 0 && step < 8) win_nudge(p, p->plat, sx[step], sy[step], 0, 0);
}

static struct { Window w; int left; Pet *who; } g_pull;

/* jump up and hang from the very top of the screen (the menu bar on a Mac) */
static int try_swing(Pet *p);            /* stunts.h: round and round the pointer, then up */
static int try_wallbounce(Pet *p);       /* stunts.h: off the side of an app, then up */
static int try_ceiling(Pet *p)
{
    if (!RAGDOLL_LIMBS || !on_ground(p) || p->st == ST_SIT || p->rb_on || p->rope || g_gscale <= 0) return 0;
    double hs = stand_height(p), g = GRAV, R = p->py - (p->work_t + hs * 0.7);
    if (R < 40 * p->s) return 0;
    if (R > max_rise(p)) return try_swing(p) || try_wallbounce(p);      /* too far for one jump */
    double tx = clampd(p->px + rnd(-160, 160) * p->s, p->work_l + 60, p->work_r - 60);
    double vy = -sqrt(2 * g * R), T = -vy / g;
    p->jvx = (tx - p->px) / T; p->jvy = vy;
    if (fabs(p->jvx) > 30 * p->s) p->jvx = 0;
    end_inter(p);
    p->flight = FLIGHT_TARGET; p->tgt_kind = TGT_HANG; p->tgt_win = CEIL_WIN; p->angvel = 0; p->angle = 0; p->self_hop = 1;
    set_state(p, ST_CROUCH, 9);
    return 1;
}

/* ---- hanging jobs: jump to a window's side wall or underside and hang there */
static int try_job_jump(Pet *p, Window w, int wall)
{
    int x0, yt, x1, yb;
    if (!RAGDOLL_LIMBS || !on_ground(p) || p->st == ST_SIT || p->rb_on || p->rope || !win_rect(w, &x0, &yt, &x1, &yb)) return 0;
    double hs = stand_height(p), s = p->s, g = GRAV;
    double gy = clampd(p->py - hs * 1.3, yt + 40 * s, yb - 40 * s);
    double wx = wall < 0 ? x0 : x1, tx = wx + wall * 24 * s, feet = gy + hs * 0.6, R = p->py - feet;
    if (R < 60 * s) R = 60 * s;
    if (R > max_rise(p) || wx < p->work_l + 50 * s || wx > p->work_r - 50 * s) return 0;
    double T = sqrt(2 * R / g);
    p->jvx = (tx - p->px) / T; p->jvy = -sqrt(2 * g * R);
    if (fabs(p->jvx) > 30 * s) return 0;
    end_inter(p);
    p->facing = wall < 0 ? 1 : -1;
    p->flight = FLIGHT_TARGET; p->tgt_kind = TGT_WALL; p->tgt_win = w; p->tgt_side = wall; p->tgt_y = gy;
    p->angvel = 0; p->angle = 0; p->self_hop = 1;
    set_state(p, ST_CROUCH, 7);
    p->job = 1;
    return 1;
}
static int job_wall_try(Pet *p)
{
    int x0, yt, x1, yb;
    if (p->vy < -140) return 0;
    if (!win_rect(p->tgt_win, &x0, &yt, &x1, &yb)) { p->tgt_kind = TGT_FLOOR; p->job = 0; return 0; }
    int wall = p->tgt_side; double wx = wall < 0 ? x0 : x1;
    if (fabs(p->px - wx) > 90 * p->s || !scripted_grab(p, p->tgt_win, wall, wx, clampd(p->tgt_y, yt + 40 * p->s, yb - 40 * p->s))) { p->tgt_kind = TGT_FLOOR; p->job = 0; return 0; }
    p->job = 1; p->wh_dur = 9;
    return 1;
}

/* -------------------------------------------------------------- the things that can be started on windows */
static int ws_standers(Window w, int bot, int *out)
{
    int n = 0;
    for (int i = 0; i < WHO_COUNT; i++) { Pet *p = &g_pets[i]; if (p->alive && !p->dead && p->plat == w && p->plat_bot == bot && on_ground(p) && !p->rope) { if (out) out[n] = i; n++; } }
    return n;
}
static int start_shake(Pet *near_pet)
{
    int c[WHO_COUNT], n = 0;
    for (int i = 0; i < WHO_COUNT; i++) { Pet *p = &g_pets[i]; if (p->alive && !p->dead && p->plat && on_ground(p) && p->st != ST_SIT && !p->rope) c[n++] = i; }
    if (near_pet && near_pet->plat && on_ground(near_pet)) { act_begin(near_pet, ACT_STOMP, 400); say(near_pet, ANY_OF(STOMP_L), 55); return 1; }
    if (!n) return 0;
    Pet *p = &g_pets[c[rand() % n]]; act_begin(p, ACT_STOMP, 400); say(p, ANY_OF(STOMP_L), 55);
    return 1;
}
/* two or more on one window (standing, or hanging under it): they drag it down a bit */
static int start_pull(void)
{
    for (int i = 0; i < WHO_COUNT; i++) {
        Pet *p = &g_pets[i];
        if (!p->alive || p->dead) continue;
        Window w = p->st == ST_WHANG && !p->wh_wall ? p->wh_win : (on_ground(p) ? p->plat : 0);
        if (!w) continue;
        int n = 0;
        for (int j = 0; j < WHO_COUNT; j++) { Pet *o = &g_pets[j]; if (o->alive && ((o->st == ST_WHANG && !o->wh_wall && o->wh_win == w) || (on_ground(o) && o->plat == w))) n++; }
        if (n < 2) continue;
        g_pull.w = w; g_pull.left = 16; g_pull.who = p;
        say(p, ANY_OF(HEAVE_L), 60);
        return 1;
    }
    return 0;
}
/* otherwise: send friends jumping up to hang from the same window */
static int start_hang_party(void)
{
    for (int i = 0; i < g_nhseg; i++) {
        HSeg *q = &g_hseg[(i + rand()) % g_nhseg];
        if (q->kind != 0 || q->b - q->a < 160) continue;
        int sent = 0;
        for (int j = 0; j < WHO_COUNT && sent < 3; j++) {
            Pet *p = &g_pets[j];
            if (!p->alive || p->dead || !idle_for_company(p)) continue;
            g_want_hang = q->win;
            if (try_hang(p)) { p->job = 1; sent++; }
            g_want_hang = 0;
        }
        if (sent >= 2) return 1;
        if (sent) return 0;
    }
    return 0;
}
/* one on each side of a window, pulling it wider */
static int start_stretch(void)
{
    for (int tries = 0; tries < g_nplats; tries++) {
        Plat *q = &g_plats[rand() % g_nplats];
        if (q->bot) continue;
        int x0, yt, x1, yb;
        if (!win_rect(q->win, &x0, &yt, &x1, &yb) || yb - yt < 120 || x1 - x0 > (work_r - work_l) - 160) continue;
        int a = -1, b = -1;
        for (int j = 0; j < WHO_COUNT; j++) {
            Pet *p = &g_pets[j];
            if (!p->alive || p->dead || !idle_for_company(p)) continue;
            if (a < 0 && try_job_jump(p, q->win, -1)) { a = j; continue; }
            if (b < 0 && try_job_jump(p, q->win, 1)) b = j;
            if (a >= 0 && b >= 0) { say(&g_pets[a], ANY_OF(STRETCH_L), 80); return 1; }
        }
        if (a >= 0) { g_pets[a].job = 0; g_pets[a].tgt_kind = TGT_FLOOR; set_state(&g_pets[a], ST_STAND, 40); }
        if (b >= 0) { g_pets[b].job = 0; g_pets[b].tgt_kind = TGT_FLOOR; set_state(&g_pets[b], ST_STAND, 40); }
    }
    return 0;
}

/* -------------------------------------------------------------- body bridge + cannonball */
static struct { int on, phase, t, n, m[WHO_COUNT], jumper; Window wa, wb; int ax, ay, bx, by, awt, bwt; } g_br;
static void br_fling(Pet *p, double vx, double vy)
{
    p->plat = 0; p->rb_on = 0; p->jumping = p->popping = 0; p->hop = 0; p->flight = FLIGHT_ANY; p->tgt_kind = TGT_NONE;
    p->vx = vx; p->vy = vy;
    rb_begin_body(p, F_FALL0, p->px, p->py, p->angle, vx, vy, rnd(-40, 40) / 10.0);
    set_state(p, ST_RAGDOLL, 0); limbs_begin(p);
}
static void br_stop(int crash)
{
    if (!g_br.on) return;
    for (int i = 0; i <= g_br.n; i++) {
        Pet *p = &g_pets[i < g_br.n ? g_br.m[i] : g_br.jumper];
        if (!p->alive || p->st != ST_BRIDGE) continue;
        br_fling(p, rnd(-260, 260), crash ? rnd(100, 600) : 0);
        if (crash && p->b_life <= 0 && rnd(0, 1)) say(p, pick(CHARS[p->who].thrown), 50);
    }
    g_br.on = 0;
}
static int start_bridge(void)
{
    if (g_br.on) return 0;
    int c[WHO_COUNT], n = 0;
    for (int i = 0; i < WHO_COUNT; i++) { Pet *p = &g_pets[i]; if (p->alive && !p->dead && !p->rope && !p->pressed && !p->rb_on && on_ground(p) && p->st != ST_PET) c[n++] = i; }
    if (n < 3) return 0;
    Pet *f = &g_pets[c[0]];
    double len = stand_height(f);
    for (int i = 0; i < g_nplats; i++) for (int j = 0; j < g_nplats; j++) {
        Plat *a = &g_plats[i], *b = &g_plats[j];
        double gap = b->x0 - a->x1;
        if (a->bot || b->bot || a->win == b->win || gap < len * 1.2 || gap > len * 0.98 * (n - 1) || gap > len * 7) continue;
        if (abs(b->y - a->y) > gap * 0.3 || a->y < f->work_t + len * 2.4 || b->y < f->work_t + len * 2.4 || a->y > f->work_b - len || b->y > f->work_b - len) continue;
        if (a->x1 - a->x0 < 60) continue;
        g_br.n = (int)ceil(gap / (len * 0.95));
        for (int k = n - 1; k > 0; k--) { int r = rand() % (k + 1), t = c[k]; c[k] = c[r]; c[r] = t; }
        g_br.jumper = c[g_br.n]; memcpy(g_br.m, c, sizeof(int) * g_br.n);
        g_br.wa = a->win; g_br.wb = b->win; g_br.ax = a->x1; g_br.ay = a->y; g_br.bx = b->x0; g_br.by = b->y; g_br.awt = a->y; g_br.bwt = b->y;
        g_br.on = 1; g_br.phase = 0; g_br.t = 0;
        for (int k = 0; k <= g_br.n; k++) {
            Pet *p = &g_pets[c[k]];
            end_inter(p);
            p->plat = 0; p->rb_on = 0; p->walk_follow = 0; p->walk_to = -1; p->facing = 1;
            set_state(p, ST_BRIDGE, 0);
            p->from_x = p->px; p->from_y = p->py;
        }
        say(&g_pets[c[0]], ANY_OF(BRIDGE_L), 60);
        return 1;
    }
    return 0;
}
/* arc from (from_x,from_y) to (x,y); u 0..1 */
static void br_fly(Pet *p, double x, double y, double u, double lift)
{
    u = clampd(u, 0, 1);
    p->px = p->from_x + (x - p->from_x) * u;
    p->py = p->from_y + (y - p->from_y) * u - 4 * u * (1 - u) * lift;
    p->frame = XF_LEAP;
}
static void br_tick(void)
{
    if (!g_br.on) return;
    int wl, wt, pwl, pwt;
    for (int k = 0; k <= g_br.n; k++) { Pet *p = &g_pets[k < g_br.n ? g_br.m[k] : g_br.jumper]; if (!p->alive || p->st != ST_BRIDGE) { br_stop(0); return; } }
    int xa, ya, xa1, yb;
    if (!live_get(g_br.wa, 0, &wl, &wt, &pwl, &pwt) || !win_rect(g_br.wa, &xa, &ya, &xa1, &yb) || abs(ya - g_br.awt) > 30) { br_stop(0); return; }
    if (!win_rect(g_br.wb, &xa, &ya, &xa1, &yb) || abs(ya - g_br.bwt) > 30 || abs(xa - g_br.bx) > 40) { br_stop(0); return; }
    int t = ++g_br.t, n = g_br.n;
    double gap = g_br.bx - g_br.ax, seg = gap / n, slope = atan2((double)(g_br.by - g_br.ay), gap);
    Pet *j = &g_pets[g_br.jumper];
    double edge_x = g_br.ax - 30 * j->s, edge_y = g_br.ay - frame_low(j, F_STAND);
    if (g_br.phase == 0 || g_br.phase == 1) {
        for (int i = 0; i < n; i++) {
            Pet *p = &g_pets[g_br.m[i]];
            double u = g_br.phase ? 1 : (t - i * 10) / 30.0;
            if (u <= 0) { p->frame = F_STAND; continue; }
            double k = (double)i / n;
            br_fly(p, g_br.ax + i * seg - 4 * p->s, g_br.ay + (g_br.by - g_br.ay) * k + half_w(p) * 0.45, u, 120 * p->s);
            p->angle = (-M_PI / 2 + slope) * clampd(u, 0, 1);
            if (u >= 1) { p->frame = F_STAND; p->hop = g_br.phase ? sin(t * 0.3 + i) * 1.5 * p->s : 0; }
        }
    }
    if (g_br.phase == 0) {
        br_fly(j, edge_x, edge_y, t / 30.0, 120 * j->s);
        if (t > n * 10 + 34) { g_br.phase = 1; g_br.t = 0; j->facing = 1; say(j, L"CANNONBALL!!", 55); }
    } else if (g_br.phase == 1) {
        j->frame = t < 30 ? F_STAND : F_LAND;
        if (t > 40) { g_br.phase = 2; g_br.t = 0; j->from_x = j->px; j->from_y = j->py; }
    } else {
        double u = t / 34.0, x = g_br.ax + gap * 0.5, y = (g_br.ay + g_br.by) / 2.0 - 6 * j->s, h = stand_height(j);
        br_fly(j, x, y, u, h * 2.2);
        j->frame = F_SIT;                                    /* tucked up, spinning about his middle */
        double th = clampd(u, 0, 1) * 4 * M_PI, r = h * 0.35;
        j->angle = th; j->px -= sin(th) * r; j->py += cos(th) * r - r;
        for (int i = 0; i < n; i++) g_pets[g_br.m[i]].hop = 0;
        if (u >= 1) {
            say(j, L"KABOOM!!", 60);
            Window a = g_br.wa, b = g_br.wb;
            br_stop(1);
            win_nudge(j, a, 0, 10, 0, 0); win_nudge(j, b, 0, 10, 0, 0);
        }
    }
}

#include "scenes.h"
#include "stunts.h"
#include "tricks.h"
#include "towers.h"
#include "tug.h"
#include "uniques.h"
#include "hang.h"

/* once per behaviour tick */
static void stretch_restore(void);
static void wp_tick(void)
{
    stretch_restore();
    br_tick();
    sc_tick();
    stunt_tick();
    tricks_tick();
    tower_tick();
    stretch_tick();
    uq_tick();
    if (g_pull.left > 0 && g_tick % 2 == 0) {
        g_pull.left--;
        if (!g_pull.who->alive || !win_nudge(g_pull.who, g_pull.w, 0, 3, 0, 0)) g_pull.left = 0;
        for (int i = 0; i < WHO_COUNT; i++) { Pet *p = &g_pets[i]; if (p->alive && on_ground(p) && p->plat == g_pull.w) p->frame = XF_ANIM(AN_PULL, (g_pull.left / 4) % 2); }
    }
    /* stretching: both sides have hold */
    for (int i = 0; i < WHO_COUNT; i++) {
        Pet *a = &g_pets[i];
        if (!a->alive || a->st != ST_WHANG || !a->job || a->wh_wall != -1 || a->hang_phase != 2 || a->wh_t < 1.0) continue;
        for (int j = 0; j < WHO_COUNT; j++) {
            Pet *b = &g_pets[j];
            if (!b->alive || b->st != ST_WHANG || !b->job || b->wh_wall != 1 || b->wh_win != a->wh_win || b->hang_phase != 2) continue;
            if (g_tick % 3) continue;
            win_nudge(a, a->wh_win, -3, 0, 6, 0);
            if (++a->job > 18) { say(b, L"ta-daa, wider!", 60); release_scripted(a, 0); release_scripted(b, 0); }
            else if (a->job == 6) say(b, ANY_OF(HEAVE_L), 45);
            break;
        }
    }
    static unsigned next;                                   /* everything here happens on its own, now and then */
    if (g_tick >= next) {
        if (next && !g_gun && !g_br.on && !g_sc.kind && !g_ev.kind) {
            int first = rnd(0, 5), done = 0;
            for (int k = 0; k < 6 && !done; k++) switch ((first + k) % 6) {   /* the first one that is possible right now */
                case 0: done = g_nplats && start_bridge(); break;
                case 1: done = g_nplats && start_shake(NULL); break;
                case 2: done = g_nplats && (start_pull() || start_hang_party()); break;
                case 3: done = g_nplats && start_stretch(); break;
                case 4: done = g_pets[WHO_TREY].alive && start_github(NULL, -1); break;
                case 5: done = start_boost(NULL); break;
            }
        }
        next = g_tick + (unsigned)(rnd(14, 30) * TPS);
    }
}
