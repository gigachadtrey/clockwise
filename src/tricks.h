/* Airborne tricks, as puppets (ST_BRIDGE): Kai flies with wings and can carry up to four; Trey hops from head to head; and
 * anyone may jump at somebody hanging from a window, to hang on them, swing off them or drag them down. Grabbing, hitting
 * or shooting a puppet takes it out of ST_BRIDGE, which ends its part (tricks_tick lets go of anyone depending on it). */
#define UQ_WINGS 19            /* (one past UQ_PARTNER in uniques.h: Kai's wings) */
static struct { int on, kai, t, n, m[4]; double wx, wy, vx, vy, mx[4], my[4], mvx[4], mvy[4]; } g_fly;
static int g_uq_hold_random;             /* the tests: nothing starts by itself */
static double grav_px(void) { return g_world.g > 100 ? g_world.g : 100; }

/* one tick of a weight (mx,my) on a stiff arm of length L hanging from (ax,ay) */
static void hang_step(double *mx, double *my, double *vx, double *vy, double ax, double ay, double avx, double avy, double L)
{
    for (int k = 0; k < 4; k++) {
        double dt = 1.0 / TPS / 4;
        *vy += grav_px() * dt; *mx += *vx * dt; *my += *vy * dt;
        double rx = *mx - ax, ry = *my - ay, d = hypot(rx, ry); if (d < 1) { rx = 0; ry = d = 1; }
        rx /= d; ry /= d; *mx = ax + rx * L; *my = ay + ry * L;
        double out = (*vx - avx) * rx + (*vy - avy) * ry; *vx -= out * rx; *vy -= out * ry;
    }
    *vx = avx + (*vx - avx) * 0.99; *vy = avy + (*vy - avy) * 0.99;
}
static int puppet_of(int who, int kind) { Pet *p = &g_pets[who]; return p->alive && p->st == ST_BRIDGE && p->pup == kind; }

/* Nobody gets yanked across the screen: anyone too far off walks over first. 1 = close enough. */
static int near_walk(Pet *p, double x, double range)
{
    double d = x - p->px;
    if (fabs(d) <= range) return 1;
    p->facing = d < 0 ? -1 : 1; p->px += p->facing * 4.5 * p->s; p->angle = 0;
    p->frame = F_WALK0 + (g_tick / 2 + p->who) % 6;
    return 0;
}
static void jump_from_here(Pet *p) { p->from_x = p->px; p->from_y = p->py; p->pup_t = 0; p->pup_phase = 1; }

/* ---- Kai takes off */
static int start_fly(Pet *p)
{
    if (g_fly.on || !sc_free(p) || p->uq || p->st == ST_SIT) return 0;
    double h = stand_height(p);
    int want = rnd(0, 4), n = 0, c[WHO_COUNT], nc = 0;
    for (int i = 0; i < WHO_COUNT; i++) if (i != p->who && sc_free(&g_pets[i]) && !g_pets[i].uq && fabs(g_pets[i].px - p->px) < 500 * p->s && fabs(g_pets[i].py - p->py) < 20) c[nc++] = i;
    while (n < want && nc) { int k = rand() % nc; g_fly.m[n++] = c[k]; c[k] = c[--nc]; }
    pup_begin(p, PUP_FLY);
    g_fly.on = 1; g_fly.kai = p->who; g_fly.t = 0; g_fly.n = n; g_fly.wx = p->px; g_fly.vx = 0; g_fly.vy = -260 * p->s;
    g_fly.wy = p->work_b - h * (n > 2 ? 2.45 : n ? 1.5 : 0.8) - 120 * p->s;           /* high enough for whoever dangles below */
    if (g_fly.wy < p->work_t + h * 1.2) g_fly.wy = p->work_t + h * 1.2;
    p->uq = UQ_WINGS; p->uq_t = 0; p->gen++;
    for (int k = 0; k < n; k++) { Pet *o = &g_pets[g_fly.m[k]]; pup_begin(o, PUP_CARRIED); g_fly.mx[k] = o->px; g_fly.my[k] = o->py - stand_height(o) * 0.3; g_fly.mvx[k] = g_fly.mvy[k] = 0; }
    say(p, n ? L"hold on tight!" : L"wings!", 55);
    return 1;
}
static void fly_end(void)
{
    for (int k = 0; k < g_fly.n; k++) if (puppet_of(g_fly.m[k], PUP_CARRIED)) { Pet *o = &g_pets[g_fly.m[k]]; o->angle = 0; pup_drop(o, g_fly.mvx[k] * 0.5, g_fly.mvy[k] * 0.5); }
    Pet *p = &g_pets[g_fly.kai];
    if (puppet_of(g_fly.kai, PUP_FLY)) { p->angle = 0; pup_drop(p, g_fly.vx, 0); }
    g_fly.on = 0;
}
static void fly_tick(void)
{
    if (!g_fly.on) return;
    if (!puppet_of(g_fly.kai, PUP_FLY)) { fly_end(); return; }
    Pet *p = &g_pets[g_fly.kai];
    double s = p->s, h = stand_height(p), floor = p->work_b - frame_low(p, F_STAND);
    if (!g_fly.t) {                                     /* waits for the passengers to get to them */
        int here = 1;
        p->frame = F_STAND;
        for (int k = 0; k < g_fly.n; k++) {
            if (!puppet_of(g_fly.m[k], PUP_CARRIED)) continue;
            Pet *o = &g_pets[g_fly.m[k]];
            if (near_walk(o, p->px, 110 * s)) o->frame = F_STAND; else here = 0;
            g_fly.mx[k] = o->px; g_fly.my[k] = o->py - stand_height(o) * 0.3;
        }
        if (!here && ++p->pup_t < 12 * TPS) return;
        for (int k = 0; k < g_fly.n; k++) if (puppet_of(g_fly.m[k], PUP_CARRIED)) jump_from_here(&g_pets[g_fly.m[k]]);
    }
    int t = ++g_fly.t, landing = t > 8 * TPS;
    double aim = landing ? floor : g_fly.wy + sin(t * 0.07) * 26 * s;
    if (t % 9 == 0 && p->py > aim) g_fly.vy -= (landing ? 80 : 190) * s;           /* a wingbeat */
    g_fly.vy += grav_px() * 0.28 / TPS; g_fly.vy *= 0.94;
    g_fly.vy = clampd(g_fly.vy, -420 * s, landing ? 180 * s : 300 * s);
    g_fly.vx += (sin(t * 0.031 + p->who) * 190 * s - g_fly.vx) * 0.04;
    if (p->px < p->work_l + 90 * s) g_fly.vx = fabs(g_fly.vx); else if (p->px > p->work_r - 90 * s) g_fly.vx = -fabs(g_fly.vx);
    p->px += g_fly.vx / TPS; p->py += g_fly.vy / TPS;
    if (p->py < p->work_t + h) { p->py = p->work_t + h; g_fly.vy = 0; }
    p->facing = g_fly.vx < 0 ? -1 : 1; p->angle = 0; p->frame = XF_ANIM(AN_SHRUG, (t / 5) % 2);
    for (int k = 0; k < g_fly.n; k++) {
        if (!puppet_of(g_fly.m[k], PUP_CARRIED)) continue;                          /* grabbed or shot off */
        Pet *o = &g_pets[g_fly.m[k]];
        double oh = stand_height(o), L = oh * 0.55, ax, ay, avx = g_fly.vx, avy = g_fly.vy;
        int up = k - 2;                                                             /* the third and fourth hang from the first two */
        if (up >= 0 && puppet_of(g_fly.m[up], PUP_CARRIED)) {
            Pet *u = &g_pets[g_fly.m[up]]; double ux = g_fly.mx[up] - u->sx[0], uy = g_fly.my[up] - u->sy[0], d = hypot(ux, uy); if (d < 1) d = 1;
            ax = u->sx[0] + ux / d * stand_height(u) * 0.86; ay = u->sy[0] + uy / d * stand_height(u) * 0.86; avx = g_fly.mvx[up]; avy = g_fly.mvy[up];
        } else { ax = p->px + (k % 2 ? 22 : -22) * s; ay = p->py - h * 0.04; }
        if (t <= TPS * 3 / 4) {                                                     /* leaps up to grab hold */
            double u = t / (TPS * 0.75), ox, oy; hand_off(o, XF_ANIM(AN_SWING, 0), 0, &ox, &oy);
            br_fly(o, ax - ox, ay - oy, u, 30 * o->s); o->frame = XF_ANIM(AN_SWING, 0);
            g_fly.mx[k] = ax; g_fly.my[k] = ay + L; g_fly.mvx[k] = avx; g_fly.mvy[k] = avy; o->sx[0] = ax; o->sy[0] = ay;
            continue;
        }
        hang_step(&g_fly.mx[k], &g_fly.my[k], &g_fly.mvx[k], &g_fly.mvy[k], ax, ay, avx, avy, L);
        o->sx[0] = ax; o->sy[0] = ay;
        hang_by_hand(o, XF_ANIM(AN_SWING, 0), ax, ay, (g_fly.mx[k] - ax) / L, (g_fly.my[k] - ay) / L);
    }
    if ((landing && p->py >= floor - 2) || t > 14 * TPS) fly_end();
}

/* ---- Trey: head, to head, to head, until it goes wrong */
static int hop_next(Pet *p, int not_who, double reach)
{
    int best = -1; double bd = 1e18, h = stand_height(p);
    for (int i = 0; i < WHO_COUNT; i++) {
        Pet *o = &g_pets[i];
        if (i == p->who || i == not_who || !sc_free(o) || o->uq || o->plat_bot) continue;
        double head = o->py - stand_height(o) * 0.95, d = hypot(o->px - p->px, head - p->py);
        if (d < bd && fabs(o->px - p->px) < reach * p->s && p->py - head < max_rise(p) && head > p->work_t + h) { bd = d; best = i; }
    }
    return best;
}
static int start_headhop(Pet *p)
{
    if (!sc_free(p) || p->uq || p->st == ST_SIT) return 0;
    int to = hop_next(p, -1, 600);
    if (to < 0) return 0;
    pup_begin(p, PUP_HOP); p->uq_with = to; p->uq_ph = 0; p->uq_v = -1;
    say(p, L"parkour bro", 35);
    return 1;
}
static void hop_fall(Pet *p, const wchar_t *what) { say(p, what, 45); p->angle = 0; pup_drop(p, p->facing * 220 * p->s, -180 * p->s); }
static void hop_tick(Pet *p)
{
    Pet *o = &g_pets[p->uq_with];
    if (!sc_free(o) && !(o->alive && o->st == ST_SURPRISE)) { hop_fall(p, L"WOAH"); return; }
    if (!p->pup_phase) {                                /* gets close enough for the first jump */
        if (!near_walk(p, o->px, 190 * p->s)) { if (++p->pup_t > 10 * TPS) hop_fall(p, L"too far"); return; }
        jump_from_here(p);
    }
    int t = ++p->pup_t;
    double head = o->py - stand_height(o) * 0.95;
    if (t <= 20) {
        p->facing = o->px < p->from_x ? -1 : 1;
        br_fly(p, o->px, head, t / 20.0, 90 * p->s); p->frame = XF_LEAP;
        if (t == 20) { say(o, pick(CHARS[o->who].hop), 30); p->uq_ph++; }
    } else {
        p->px = o->px; p->py = head; p->frame = t < 27 ? F_LAND : XF_ANIM(AN_BALANCE, (t / 4) % 2);
        if (t < 30) return;
        if (rnd(0, 99) < 8 * p->uq_ph) { hop_fall(p, L"nah nah NAH"); return; }       /* the longer it goes, the likelier */
        int prev = (int)p->uq_v, to = hop_next(p, prev >= 0 && alive_count() > 2 ? prev : p->uq_with, 210);
        if (to < 0) { hop_fall(p, L"no more heads?"); return; }
        p->uq_v = p->uq_with; p->uq_with = to; p->pup_t = 0; p->from_x = p->px; p->from_y = p->py;
    }
}

/* ---- Yottsu: grab somebody, whirl them round overhead until you both take off */
#define UQ_ROTOR 20
static struct { int on, who, v, t, close_by, wait; double th, om, x, y; } g_heli;
static int start_heli(Pet *p)
{
    if (g_heli.on || !sc_free(p) || p->uq || p->st == ST_SIT) return 0;
    int best = -1; double bd = 600 * p->s;
    for (int i = 0; i < WHO_COUNT; i++) { Pet *o = &g_pets[i]; double d = fabs(o->px - p->px); if (i != p->who && sc_free(o) && !o->uq && d < bd && fabs(o->py - p->py) < 20) { bd = d; best = i; } }
    if (best < 0) return 0;
    memset(&g_heli, 0, sizeof g_heli); g_heli.on = 1; g_heli.who = p->who; g_heli.v = best; g_heli.om = 4; g_heli.x = p->px; g_heli.y = p->py;
    pup_begin(p, PUP_HELI); pup_begin(&g_pets[best], PUP_HELI);
    p->uq = UQ_ROTOR; p->uq_t = 0; p->gen++;
    say(p, L"c'mere", 35);
    return 1;
}
static void heli_end(void)
{
    double side = cos(g_heli.th) < 0 ? -1 : 1;
    if (puppet_of(g_heli.v, PUP_HELI)) { Pet *o = &g_pets[g_heli.v]; o->angle = 0; pup_drop(o, side * 620 * o->s, -260 * o->s); say(o, L"AAAAA", 40); }
    if (puppet_of(g_heli.who, PUP_HELI)) { Pet *p = &g_pets[g_heli.who]; p->angle = 0; pup_drop(p, -side * 140 * p->s, -60 * p->s); }
    g_heli.on = 0;
}
static void heli_tick(void)
{
    if (!g_heli.on) return;
    if (!puppet_of(g_heli.who, PUP_HELI) || !puppet_of(g_heli.v, PUP_HELI)) { heli_end(); return; }
    Pet *p = &g_pets[g_heli.who], *o = &g_pets[g_heli.v];
    if (!g_heli.close_by) {                                  /* walks up to them first */
        o->frame = F_STAND;
        if (!near_walk(p, o->px, 90 * p->s)) {
            if (++g_heli.wait > 12 * TPS) { g_heli.on = 0; p->pup = o->pup = PUP_NONE; set_state(p, ST_STAND, 60); set_state(o, ST_STAND, 60); }
            return;
        }
        g_heli.close_by = 1; g_heli.x = p->px; jump_from_here(o); o->facing = p->px < o->px ? -1 : 1;
    }
    int t = ++g_heli.t, spin = t > TPS * 3 / 4;
    double s = p->s, ox, oy, ax, ay;
    p->frame = XF_ANIM(AN_CHEER, 0); p->facing = 1; p->angle = 0;
    if (t > 3 * TPS) {                                   /* lift off */
        double top = p->work_t + stand_height(p) * 1.7, up = fmin(1.0, (t - 3 * TPS) / (2.0 * TPS));
        double aim_y = t > 8 * TPS ? g_heli.y : g_heli.y + (top - g_heli.y) * up;
        p->py += clampd(aim_y - p->py, -5 * s, 4 * s);
        p->px = clampd(g_heli.x + sin((t - 3 * TPS) * 0.035) * 260 * s * up, p->work_l + 130 * s, p->work_r - 130 * s);
        if (t == (int)(3 * TPS) + 1) say(p, L"HELICOPTER!!", 60);
    }
    hand_off(p, p->frame, 0, &ox, &oy); ax = p->px + ox; ay = p->py + oy;
    if (!spin) {                                         /* the grab */
        double vx, vy; hand_off(o, XF_ANIM(AN_SWING, 0), 0, &vx, &vy);
        br_fly(o, ax - vx, ay - vy, t / (TPS * 0.75), 60 * s); o->frame = XF_ANIM(AN_SWING, 0);
        if (t == (int)(TPS / 2)) say(o, L"wait WAIT", 30);
    } else {
        g_heli.om = fmin(34, g_heli.om + 0.22); g_heli.th += g_heli.om / TPS;
        double c = cos(g_heli.th), dx = (c < 0 ? -1 : 1) * (0.55 + 0.45 * fabs(c)), dy = 0.04 + 0.22 * sin(g_heli.th), d = hypot(dx, dy);
        o->facing = c < 0 ? -1 : 1;
        hang_by_hand(o, XF_ANIM(AN_SWING, 0), ax, ay, dx / d, dy / d);
    }
    p->uq_t = t; p->gen++;
    if ((t > 8 * TPS && p->py >= g_heli.y - 3) || t > 14 * TPS) heli_end();
}

/* ---- jumping at somebody who is hanging on a window */
static int hanging(const Pet *v) { return v->alive && !v->dead && (v->st == ST_WHANG || v->st == ST_EDGE); }
static int start_cling(Pet *p, Pet *v, int how)        /* how: 0 hangs on them, 1 swings off them, 2 drags them down */
{
    if (p == v || !sc_free(p) || p->uq || p->st == ST_SIT || !hanging(v)) return 0;
    for (int i = 0; i < WHO_COUNT; i++) if (puppet_of(i, PUP_CLING) && g_pets[i].uq_with == v->who) return 0;     /* one passenger */
    if (fabs(v->px - p->px) > (p->plat ? 150 : 500) * p->s || (p->py - stand_height(p)) - v->py > max_rise(p)) return 0;
    pup_begin(p, PUP_CLING);
    p->uq_with = v->who; p->uq_ph = how; p->uq_v = 0;
    say(p, how == 2 ? L"get down here!" : how == 1 ? L"coming through!" : L"scoot over!", 40);
    return 1;
}
static void cling_tick(Pet *p)
{
    Pet *v = &g_pets[p->uq_with];
    double L = stand_height(p) * 0.55;
    if (!hanging(v)) { p->angle = 0; pup_drop(p, p->uq_v ? p->wvx : 0, p->uq_v ? p->wvy : 0); return; }
    if (!p->pup_phase) {                                /* walks underneath before jumping */
        if (!near_walk(p, v->px, 140 * p->s)) { if (++p->pup_t > 10 * TPS) pup_drop(p, 0, 0); return; }
        jump_from_here(p);
    }
    int t = ++p->pup_t;
    double ax = v->px, ay = v->py;                                       /* their ankles */
    if (!p->uq_v) {
        double u = t / 18.0, ox, oy; hand_off(p, XF_ANIM(AN_SWING, 0), 0, &ox, &oy);
        br_fly(p, ax - ox, ay - oy, u, 50 * p->s); p->frame = XF_ANIM(AN_SWING, 0);
        if (u >= 1) { p->uq_v = 1; p->pup_t = 0; p->sx[0] = ax; p->sy[0] = ay; p->sx[1] = ax; p->sy[1] = ay + L; p->wvx = p->facing * (p->uq_ph == 1 ? 420 : 200) * p->s; p->wvy = 0; say(v, L"HEY!!", 40); }
        return;
    }
    double avx = (ax - p->sx[0]) * TPS, avy = (ay - p->sy[0]) * TPS;
    p->sx[0] = ax; p->sy[0] = ay;
    if (p->uq_ph == 1) { double sp = hypot(p->wvx, p->wvy); if (sp > 1) { p->wvx *= 1 + 0.025; p->wvy *= 1 + 0.025; } }     /* pumps harder */
    hang_step(&p->sx[1], &p->sy[1], &p->wvx, &p->wvy, ax, ay, avx, avy, L);
    hang_by_hand(p, XF_ANIM(AN_SWING, p->wvx * p->facing > 0), ax, ay, (p->sx[1] - ax) / L, (p->sy[1] - ay) / L);
    if (p->uq_ph == 1 && t > TPS && p->wvy < 0 && p->wvx * p->facing > 0) { double vx = p->wvx, vy = p->wvy; p->angle = 0; say(p, L"wheee!", 35); pup_drop(p, vx, vy - 200 * p->s); }
    else if (p->uq_ph == 2 && t > TPS * 3 / 2) { p->angle = 0; pup_drop(p, p->wvx * 0.4, 200 * p->s); release_scripted(v, 1); say(v, L"NOOO", 40); }
    else if (t > 4 * TPS) { p->angle = 0; pup_drop(p, p->wvx, p->wvy); }
}

/* ---- two pick a third one up by the ends, swing, and let fly. Wherever they go, the sides of the screen wrap. */
static struct { int on, a, b, v, t, out, wait, flip; double x, floor, vx, vy; unsigned next; } g_hv;
static void stand_again(int who) { if (puppet_of(who, PUP_HEAVE)) { Pet *p = &g_pets[who]; p->pup = PUP_NONE; p->angle = 0; set_state(p, ST_STAND, rnd(60, 120)); } }
static int start_heave(void)
{
    if (g_hv.on) return 0;
    int c[WHO_COUNT], n = 0;
    for (int i = 0; i < WHO_COUNT; i++) { Pet *p = &g_pets[i]; if (sc_free(p) && !p->uq && p->st != ST_SIT && !p->plat) c[n++] = i; }
    if (n < 3) return 0;
    int v = c[rand() % n], a = -1, b = -1;
    for (int k = 0; k < n; k++) {                        /* the two nearest to the victim */
        int i = c[k]; if (i == v) continue;
        double d = fabs(g_pets[i].px - g_pets[v].px);
        if (a < 0 || d < fabs(g_pets[a].px - g_pets[v].px)) { b = a; a = i; }
        else if (b < 0 || d < fabs(g_pets[b].px - g_pets[v].px)) b = i;
    }
    if (g_pets[a].px > g_pets[b].px) { int t = a; a = b; b = t; }
    Pet *o = &g_pets[v];
    unsigned keep = g_hv.next; memset(&g_hv, 0, sizeof g_hv); g_hv.next = keep;
    g_hv.on = 1; g_hv.a = a; g_hv.b = b; g_hv.v = v; g_hv.floor = o->py;
    g_hv.x = clampd(o->px, o->work_l + 200 * o->s, o->work_r - 200 * o->s);
    pup_begin(&g_pets[a], PUP_HEAVE); pup_begin(&g_pets[b], PUP_HEAVE); pup_begin(o, PUP_HEAVE);
    say(&g_pets[a], L"grab the legs", 40);
    return 1;
}
static void heave_end(void) { stand_again(g_hv.a); stand_again(g_hv.b); stand_again(g_hv.v); g_hv.on = 0; }
static void heave_tick(void)
{
    if (!g_hv.on) return;
    if (!puppet_of(g_hv.v, PUP_HEAVE)) { heave_end(); return; }
    Pet *o = &g_pets[g_hv.v];
    double s = o->s, h = stand_height(o);
    if (g_hv.out) {                                      /* in the air */
        g_hv.vy += grav_px() / TPS; o->px += g_hv.vx / TPS; o->py += g_hv.vy / TPS;
        double out = half_w(o);
        if (o->px < o->work_l - out) o->px = o->work_r + out; else if (o->px > o->work_r + out) o->px = o->work_l - out;
        if (o->py < o->work_t + h && g_hv.vy < 0) { o->py = o->work_t + h; g_hv.vy = 0; }
        o->angle += (g_hv.vx < 0 ? -0.28 : 0.28) * (g_hv.flip ? -1 : 1); o->frame = XF_LEAP;
        if ((g_hv.vy > 0 && o->py >= g_hv.floor && o->px > o->work_l + out && o->px < o->work_r - out) || ++g_hv.t > 6 * TPS) {
            o->angle = 0; if (o->py > g_hv.floor) o->py = g_hv.floor;
            pup_drop(o, g_hv.vx * 0.35, -120 * s); g_hv.on = 0;
        }
        return;
    }
    if (!puppet_of(g_hv.a, PUP_HEAVE) || !puppet_of(g_hv.b, PUP_HEAVE)) { heave_end(); return; }
    Pet *a = &g_pets[g_hv.a], *b = &g_pets[g_hv.b];
    if (!g_hv.t) {                                       /* everyone walks to their spot */
        int here = near_walk(a, g_hv.x - h * 0.45, 5 * s);
        here &= near_walk(b, g_hv.x + h * 0.45, 5 * s);
        here &= near_walk(o, g_hv.x, 5 * s);
        if (!here) { if (++g_hv.wait > 15 * TPS) heave_end(); return; }
        say(o, L"wait what", 30);
    }
    double sec = ++g_hv.t / (double)TPS, lift = fmin(1.0, sec / 0.6), sw = sec > 0.6 ? sin((sec - 0.6) * 2 * M_PI / 0.6) * 34 * s : 0, ox, oy;
    a->facing = 1; b->facing = -1;
    a->frame = b->frame = XF_ANIM(AN_CHEER, 0);
    a->px = g_hv.x - h * 0.45 + sw * 0.6; b->px = g_hv.x + h * 0.45 + sw * 0.6;
    hand_off(a, a->frame, 0, &ox, &oy);
    double top = a->py + oy, ay = g_hv.floor - 25 * s + (top - g_hv.floor + 25 * s) * lift;
    hang_by_hand(o, XF_ANIM(AN_SWING, 0), g_hv.x - h * 0.42 + sw, ay, 1, 0.04);
    if (g_hv.t == (int)(0.9 * TPS)) say(a, L"one... two...", 40);
    if (sec >= 2.55) {
        g_hv.out = 1; g_hv.t = 1;
        g_hv.vx = (rnd(0, 1) ? 1 : -1) * rnd(600, 1300) * s; g_hv.vy = -rnd(350, 800) * s;
        o->px = g_hv.x; o->py = ay + 20 * s; o->angle = 0;
        say(b, L"THREE!!", 40); say(o, L"AAAAAA", 45);
        stand_again(g_hv.a); stand_again(g_hv.b);
    }
}

static unsigned g_cling_next;
static void tricks_tick(void)
{
    fly_tick();
    heli_tick();
    heave_tick();
    if (!g_uq_hold_random && !g_gun && g_tick >= g_hv.next) {
        int first = !g_hv.next;
        g_hv.next = g_tick + (unsigned)(rnd(45, 100) * TPS);
        if (!first) start_heave();
    }
    for (int i = 0; i < WHO_COUNT; i++) {
        Pet *p = &g_pets[i];
        if (!p->alive || p->st != ST_BRIDGE) continue;
        if (p->pup == PUP_HOP) hop_tick(p);
        else if (p->pup == PUP_CLING) cling_tick(p);
        else if (p->pup == PUP_CARRIED && !g_fly.on) { p->angle = 0; pup_drop(p, 0, 0); }
    }
    if (g_tick < g_cling_next || g_gun) return;                 /* somebody dangling is an invitation */
    g_cling_next = g_tick + (unsigned)(rnd(2, 5) * TPS);
    for (int i = 0; i < WHO_COUNT; i++) {
        if (!hanging(&g_pets[i]) || rnd(0, 99) >= 55) continue;
        int c[WHO_COUNT], n = 0;
        for (int k = 0; k < WHO_COUNT; k++) if (k != i && sc_free(&g_pets[k]) && !g_pets[k].uq) c[n++] = k;
        while (n) { int k = rand() % n; if (start_cling(&g_pets[c[k]], &g_pets[i], rnd(0, 2))) return; c[k] = c[--n]; }
    }
}
