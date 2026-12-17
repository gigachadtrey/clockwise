/* Stunts: piling up on each other's heads, warping through the sides of the screen, and swinging between apps on a
 * web. The pets doing them are puppets (ST_BRIDGE). Included by winplay.h; stunt_tick runs once per behaviour tick. */
#define STACK_MAX 4                                     /* a fifth one on top and the whole tower comes down */
static struct { int n, m[STACK_MAX + 1], t, landed; unsigned next; } g_st;

static void pup_begin(Pet *p, int kind)
{
    end_inter(p);
    p->pup = kind; p->pup_t = 0; p->pup_phase = 0; p->from_x = p->px; p->from_y = p->py;
    p->plat = 0; p->rb_on = 0; p->walk_follow = 0; p->walk_to = -1; p->angle = 0; p->hop = 0;
    set_state(p, ST_BRIDGE, 0);
}
static void pup_drop(Pet *p, double vx, double vy) { p->pup = PUP_NONE; p->web = 0; br_fling(p, vx, vy); }

/* ---- the tower: m[0] stands on the ground, the rest are on each other's heads */
static void stack_fall(void)
{
    if (!g_st.n) return;
    for (int i = 0; i < g_st.n; i++) {
        Pet *p = &g_pets[g_st.m[i]];
        if (!p->alive) continue;
        if (p->st == ST_BRIDGE && p->pup == PUP_STACK) { pup_drop(p, rnd(-420, 420), rnd(-380, -80)); if (p->b_life <= 0 && rnd(0, 1)) say(p, pick(CHARS[p->who].thrown), 50); }
        else if (i == 0 && p->st == ST_EVENT && p->act == ACT_SCENE) { p->act = 0; pet_knock(p, rnd(-200, 200), -200, p->plat); }
    }
    g_st.n = 0;
}
static int stack_free(Pet *p) { return sc_free(p) && p->st != ST_SIT && !p->plat_bot; }
static int stack_join(void)
{
    if (!g_st.n) {                                      /* a base to stand on */
        int c[WHO_COUNT], n = 0;
        for (int i = 0; i < WHO_COUNT; i++) if (stack_free(&g_pets[i])) c[n++] = i;
        if (n < 2) return 0;
        int b = c[rand() % n];
        act_begin(&g_pets[b], ACT_SCENE, 100000);
        g_st.m[0] = b; g_st.n = 1; g_st.t = 0; g_st.landed = 1;
    }
    Pet *base = &g_pets[g_st.m[0]];
    int best = -1; double bd = 1e18;
    for (int i = 0; i < WHO_COUNT; i++) {
        Pet *p = &g_pets[i];
        if (i == g_st.m[0] || !stack_free(p) || p->plat != base->plat) continue;
        double d = fabs(p->px - base->px); if (d < bd) { bd = d; best = i; }
    }
    if (best < 0 || bd > 900 * base->s) { if (g_st.n == 1) { act_end(base); g_st.n = 0; } return 0; }
    Pet *p = &g_pets[best];
    p->facing = base->px < p->px ? -1 : 1;
    pup_begin(p, PUP_STACK);
    g_st.m[g_st.n++] = best; g_st.landed = 0; g_st.t = 0;
    if (p->b_life <= 0) say(p, pick(CHARS[p->who].hop), 35);
    return 1;
}
static int near_walk(Pet *p, double x, double range);
static void jump_from_here(Pet *p);
static void stack_tick(void)
{
    if (!g_st.n) return;
    Pet *base = &g_pets[g_st.m[0]];
    if (!base->alive || base->st != ST_EVENT || base->act != ACT_SCENE) { stack_fall(); return; }
    for (int i = 1; i < g_st.n; i++) { Pet *p = &g_pets[g_st.m[i]]; if (!p->alive || p->st != ST_BRIDGE || p->pup != PUP_STACK) { stack_fall(); return; } }
    double top = base->py;                              /* feet height of the next one up */
    base->frame = g_st.n > 2 ? (g_tick / 10 % 2 ? XF_ANIM(AN_BALANCE, 0) : XF_ANIM(AN_BALANCE, 1)) : F_STAND;
    for (int i = 1; i < g_st.n; i++) {
        Pet *p = &g_pets[g_st.m[i]], *under = &g_pets[g_st.m[i - 1]];
        top -= stand_height(under) * 0.9;
        double x = base->px + sin(g_tick * 0.09 + i * 0.7) * i * (g_st.n - 1) * 1.1 * p->s;
        if (i == g_st.n - 1 && !g_st.landed) {          /* still on the way up */
            if (!p->pup_phase) {                        /* walks over before climbing */
                if (!near_walk(p, base->px, 150 * p->s)) { if (++g_st.t > 15 * TPS) { stack_fall(); return; } continue; }
                jump_from_here(p);
            }
            double u = ++p->pup_t / 24.0;
            br_fly(p, x, top, u, 110 * p->s); p->frame = XF_LEAP;
            if (u >= 1) { g_st.landed = 1; g_st.t = 0; if (g_st.n > STACK_MAX) { say(p, L"one more!!", 30); g_st.landed = 2; } }
            continue;
        }
        p->px = x; p->py = top; p->frame = i == g_st.n - 1 ? XF_ANIM(AN_BALANCE, (g_tick / 12) % 2) : XF_ANIM(AN_PULL, 0);
    }
    ++g_st.t;
    if (g_st.landed == 2 && g_st.t > 14) { say(base, L"TOO HEAVY!!", 45); stack_fall(); return; }
    for (int i = 0; i < WHO_COUNT; i++) {               /* something flying into the tower knocks it over */
        Pet *q = &g_pets[i];
        if (!q->alive || !q->rb_on || q->nrb <= 0 || q->st == ST_BRIDGE || hypot(q->vx, q->vy) < 250) continue;
        if (fabs(q->px - base->px) < half_w(base) * 1.6 && q->py > top - 40 && q->py - stand_height(q) * 0.5 < base->py) { stack_fall(); return; }
    }
    if (g_st.landed == 1 && g_st.t > 420) {             /* nobody else came: hop down one at a time */
        if (g_st.n > 1) { Pet *p = &g_pets[g_st.m[--g_st.n]]; pup_drop(p, (rnd(0, 1) ? 1 : -1) * rnd(180, 320), -220); g_st.t = 390; }
        if (g_st.n <= 1) { act_end(base); g_st.n = 0; }
    }
}

/* ---- getting to the top of the screen in two goes */
static void up_to_top(Pet *p, double vx)                /* second half of the trip: fly up and grab the top edge */
{
    double need = p->py - p->work_t - stand_height(p) * 0.7, g = g_world.g > 100 ? g_world.g : 100;
    p->pup = PUP_NONE; p->angle = 0;
    set_state(p, ST_FALL, 0); p->rb_on = 0; p->limbs = 0; p->plat = 0;
    p->flight = FLIGHT_TARGET; p->tgt_kind = TGT_HANG; p->tgt_win = CEIL_WIN;
    p->vx = vx; p->vy = -clampd(sqrt(2 * g * (need > 0 ? need : 0)) * 1.08, 500, 3300);
}
static int try_swing(Pet *p)
{
#ifdef CW_CURSOR_GRAB
    if (!g_cgrab || g_gun || g_tick < g_cg_next || cursor_taken() || !sc_free(p) || mouse_buttons()) return 0;     /* same pause as the other grab */
    int cx, cy; pointer_pos(&cx, &cy);
    double h = stand_height(p), feet = cy + h * 0.85;
    if (cx < p->work_l + 60 || cx > p->work_r - 60 || cy < p->work_t + h || cy > (p->work_t + p->work_b) / 2) return 0;    /* top half only */
    if (p->py - feet > max_rise(p) * 1.15 || fabs(cx - p->px) > 700 * p->s) return 0;
    pup_begin(p, PUP_SWING);
    g_cg_next = g_tick + (unsigned)(rnd(20, 45) * TPS);
    p->facing = cx < p->px ? -1 : 1; p->sx[0] = cx; p->sy[0] = cy;
    say(p, L"gimme a swing!", 35);
    return 1;
#else
    (void)p; return 0;
#endif
}
/* where the pet's near hand is, measured from its feet, when drawn at angle a in frame fr */
static void hand_off(Pet *p, int fr, double a, double *dx, double *dy)
{
    int fi = p->facing > 0;
    need_frame(p, fi, fr);
    double rx = p->xhand[fi][fr - F_COUNT][0] - as_x(p), ry = p->xhand[fi][fr - F_COUNT][1] - as_y(p);
    *dx = rx * cos(a) + ry * sin(a); *dy = -rx * sin(a) + ry * cos(a);
}
/* draw it hanging by that hand from (hx,hy), the body pointing along (ux,uy) away from the hand */
static void hang_by_hand(Pet *p, int fr, double hx, double hy, double ux, double uy)
{
    double a = atan2(ux, uy), ox, oy;
    hand_off(p, fr, a, &ox, &oy);
    p->frame = fr; p->angle = a; p->px = hx - ox; p->py = hy - oy - p->hop;
}
/* a real giant swing: hands on the pointer, the body a weight on a stiff arm, gravity, and pumping */
static void swing_tick(Pet *p)
{
    int cx, cy; pointer_pos(&cx, &cy);
    int t = ++p->pup_t, dir = p->facing;
    double s = p->s, h = stand_height(p), L = h * 0.55, g = g_world.g > 100 ? g_world.g : 100;
    if (hypot(cx - p->sx[0], cy - p->sy[0]) > 260 * s) { p->angle = 0; pup_drop(p, p->pup_phase ? p->wvx : dir * 150, p->pup_phase ? p->wvy : -100); say(p, L"hey, hold still!", 45); return; }
    double avx = (cx - p->sx[0]) * TPS, avy = (cy - p->sy[0]) * TPS, ax0 = p->sx[0], ay0 = p->sy[0];
    p->sx[0] = cx; p->sy[0] = cy;
    if (!p->pup_phase) {                                /* leaps and catches hold */
        double u = t / 20.0, ox, oy;
        hand_off(p, XF_ANIM(AN_SWING, 0), 0, &ox, &oy);
        br_fly(p, cx - ox, cy - oy, u, 40 * s); p->frame = XF_ANIM(AN_SWING, 0);
        if (u >= 1) { p->pup_phase = 1; p->pup_t = 0; p->sx[1] = cx; p->sy[1] = cy + L; p->wvx = dir * 280 * s; p->wvy = 0; p->web_len = 0; }
        return;
    }
    double mx = p->sx[1], my = p->sy[1];                /* the weight */
    for (int k = 1; k <= 8; k++) {
        double dt = 1.0 / TPS / 8, hx = ax0 + (cx - ax0) * k / 8.0, hy = ay0 + (cy - ay0) * k / 8.0;
        p->wvy += g * dt;
        double v = hypot(p->wvx, p->wvy);
        if (v > 1 && p->web_len < 1) { p->wvx += p->wvx / v * 0.42 * g * dt; p->wvy += p->wvy / v * 0.42 * g * dt; }    /* kicking its legs */
        double px0 = mx, py0 = my;
        mx += p->wvx * dt; my += p->wvy * dt;
        double rx = mx - hx, ry = my - hy, d = hypot(rx, ry); if (d < 1) { rx = 0; ry = d = 1; }
        rx /= d; ry /= d; mx = hx + rx * L; my = hy + ry * L;                                   /* the arm doesn't stretch */
        double out = (p->wvx - avx) * rx + (p->wvy - avy) * ry; p->wvx -= out * rx; p->wvy -= out * ry;
        if (ry < -0.9) p->web_len = 1;                  /* over the top: that's the full circle */
        (void)px0; (void)py0;
    }
    double sp = hypot(p->wvx, p->wvy), top = 2.9 * sqrt(g * L);
    if (sp > top) { p->wvx *= top / sp; p->wvy *= top / sp; }
    p->sx[1] = mx; p->sy[1] = my;
    double ux = (mx - cx) / L, uy = (my - cy) / L;
    hang_by_hand(p, XF_ANIM(AN_SWING, p->wvx * dir > 0), cx, cy, ux, uy);
    if (p->web_len >= 1 && uy > -0.2 && uy < 0.6 && p->wvy < 0) {           /* on the way up again: let fly */
        double vx = p->wvx * 0.25, vy = p->wvy;
        say(p, L"WHEEE!", 40); up_to_top(p, vx);
        if (vy < p->vy) p->vy = vy;
        return;
    }
    if (t > 7 * TPS) { p->angle = 0; pup_drop(p, p->wvx, p->wvy); }
}
static int try_wallbounce(Pet *p)
{
    if (!sc_free(p) || p->st == ST_SIT) return 0;
    double h = stand_height(p), up = max_rise(p);
    for (int i = 0; i < g_nplats; i++) {
        Plat *q = &g_plats[i]; int x0, yt, x1, yb;
        if (q->bot || !win_rect(q->win, &x0, &yt, &x1, &yb)) continue;
        for (int side = -1; side <= 1; side += 2) {
            double wx = side < 0 ? x0 : x1, tx = wx + side * half_w(p) * 0.6;
            double hi = p->py - up; if (hi < yt + h * 0.5) hi = yt + h * 0.5;           /* as high up that side as he can */
            if (hi > yb || p->py - hi < 80 * p->s || fabs(tx - p->px) > 650 * p->s) continue;
            if (tx < p->work_l + half_w(p) || tx > p->work_r - half_w(p) || (p->px - wx) * side < 0) continue;
            if (hi - (p->work_t + h * 0.7) > up) continue;                              /* the rest has to be reachable too */
            pup_begin(p, PUP_BOUNCE);
            p->facing = -side; p->sx[0] = tx; p->sy[0] = hi;
            say(p, L"parkour!", 35);
            return 1;
        }
    }
    return 0;
}
static void bounce_tick(Pet *p)
{
    int t = ++p->pup_t;
    if (!p->pup_phase) {
        double u = t / 22.0;
        br_fly(p, p->sx[0], p->sy[0], u, 30 * p->s); p->frame = XF_LEAP;
        if (u >= 1) { p->pup_phase = 1; p->pup_t = 0; }
    } else if (t < 6) p->frame = F_LAND;                /* plants his feet on the side... */
    else { p->facing = -p->facing; up_to_top(p, p->facing * 200); }    /* ...and kicks off */
}

/* ---- warping: walk off one side of the screen and in from the other */
static int start_warp(Pet *p)
{
    if (!sc_free(p) || p->plat || p->st == ST_SIT) return 0;
    int dir = p->px - p->work_l < p->work_r - p->px ? -1 : 1;
    if (fabs((dir < 0 ? p->work_l : p->work_r) - p->px) > 800 * p->s) return 0;
    pup_begin(p, PUP_WARP);
    p->facing = dir;
    if (p->b_life <= 0) say(p, rnd(0, 1) ? L"brb" : L"shortcut!", 40);
    return 1;
}

/* ---- web swinging: the pet's hand is a weight on the end of a real rope (gravity, a fixed length, no pushing) */
#define WEB_REACH 340.0                                 /* the longest web, at size 1 */
static int spider_windows(Plat **out, int cap)          /* visible top edges of apps that don't fill the screen */
{
    int n = 0;
    for (int i = 0; i < g_nplats && n < cap; i++) {
        Plat *q = &g_plats[i]; int x0, yt, x1, yb;
        if (q->bot || q->y < work_t + 60 || q->y > work_b - 160 || !win_rect(q->win, &x0, &yt, &x1, &yb)) continue;
        if (x1 - x0 > (work_r - work_l) * 0.94 && yb - yt > (work_b - work_t) * 0.9) continue;        /* maximized */
        out[n++] = q;
    }
    return n;
}
/* a place on window q's top the web can get to from hand (hx,hy), a bit ahead of it */
static int web_spot(Pet *p, Plat *q, double hx, double hy, int dir, double *ax, double *ay)
{
    double x = clampd(hx + dir * 170 * p->s, q->x0 + 8, q->x1 - 8), y = q->y, d = hypot(x - hx, y - hy);
    if (hy - y < 50 * p->s || d > WEB_REACH * p->s) return 0;
    *ax = x; *ay = y;
    return 1;
}
static int web_find(Pet *p, double hx, double hy, int dir, Window not_win, double *ax, double *ay, Window *win)
{
    Plat *w[32]; int n = spider_windows(w, 32); double best = -1e18; int ok = 0;
    for (int i = 0; i < n; i++) {
        double x, y;
        if (w[i]->win == not_win || !web_spot(p, w[i], hx, hy, dir, &x, &y)) continue;
        double score = (x - hx) * dir - (y - (hy - 220 * p->s) > 0 ? y - (hy - 220 * p->s) : 0);
        if (score > best) { best = score; *ax = x; *ay = y; *win = w[i]->win; ok = 1; }
    }
    return ok;
}
static int start_spider(Pet *p)
{
    if (!sc_free(p) || p->st == ST_SIT || g_gscale <= 0) return 0;
    Plat *w[32]; int n = spider_windows(w, 32), apps = 0;
    for (int i = 0; i < n; i++) { int dup = 0; for (int k = 0; k < i; k++) dup |= w[k]->win == w[i]->win; apps += !dup; }
    if (apps < 2) return 0;
    double h = stand_height(p), ax, ay; Window win;
    for (int t = 0; t < 2; t++) {
        int dir = (p->px < (p->work_l + p->work_r) / 2) == !t ? 1 : -1;
        if (!web_find(p, p->px, p->py - h * 0.8, dir, 0, &ax, &ay, &win)) continue;
        pup_begin(p, PUP_SPIDER);
        p->facing = dir; p->sx[0] = ax; p->sy[0] = ay; p->web_win = win;
        say(p, L"thwip!", 30);
        return 1;
    }
    return 0;
}
static void web_line(Pet *p, double reach)              /* from his hand towards the anchor; it sags when slack */
{
    double hx, hy;
    hand_off(p, XF_ANIM(AN_SWING, 0), p->angle, &hx, &hy); hx += p->px; hy += p->py;
    double d = hypot(p->sx[0] - hx, p->sy[0] - hy), slack = p->web_len > d ? p->web_len - d : 0;
    for (int k = 0; k < ROPE_N; k++) {
        double u = k / (double)(ROPE_N - 1) * reach;
        p->rope_x[k] = hx + (p->sx[0] - hx) * u;
        p->rope_y[k] = hy + (p->sy[0] - hy) * u + 4 * u * (1 - u) * slack * 0.5;
    }
    p->web = 1;
}
static void web_attach(Pet *p, double hx, double hy)
{
    p->web_len = hypot(p->sx[0] - hx, p->sy[0] - hy);
    p->pup_t = 0;
}
static void web_let_go(Pet *p)
{
    p->web = 0; p->pup_t = 0;
}
/* phases: 0 first web going out, 1 swinging, 2 flying, 3 second web going out, 4 swinging, 5 flying (backflip) */
static void spider_tick(Pet *p)
{
    int t = ++p->pup_t, dir = p->facing, ph = p->pup_phase;
    double h = stand_height(p), s = p->s, g = g_world.g > 100 ? g_world.g : 100, dt = 1.0 / TPS;
    double a = p->angle, hx, hy;
    hand_off(p, XF_ANIM(AN_SWING, 0), a, &hx, &hy); hx += p->px; hy += p->py;
    if (ph == 0) {                                      /* aims and fires from where it stands */
        p->frame = XF_ANIM(AN_POINT, 0); p->web_len = 0;
        web_line(p, clampd(t / 8.0, 0, 1));
        if (t >= 8) {
            p->pup_phase = 1;
            web_attach(p, hx, hy);
            p->wvx = dir * 260 * s; p->wvy = -320 * s;  /* a hop to get going */
        }
        return;
    }
    int swinging = ph == 1 || ph == 4;
    double mx = hx, my = hy;                            /* the weight */
    for (int k = 0; k < 4; k++) {
        double st = dt / 4;
        p->wvy += g * st;
        if (swinging) {                                 /* pumps a little, along the way it is already going */
            double v = hypot(p->wvx, p->wvy);
            if (v > 1) { p->wvx += p->wvx / v * 420 * s * st; p->wvy += p->wvy / v * 420 * s * st; }
        }
        mx += p->wvx * st; my += p->wvy * st;
        if (swinging) {
            double rx = mx - p->sx[0], ry = my - p->sy[0], d = hypot(rx, ry);
            if (d > p->web_len && d > 1) {              /* rope taut: back onto the circle, lose the outward speed */
                rx /= d; ry /= d;
                mx = p->sx[0] + rx * p->web_len; my = p->sy[0] + ry * p->web_len;
                double out = p->wvx * rx + p->wvy * ry;
                if (out > 0) { p->wvx -= out * rx; p->wvy -= out * ry; }
            }
        }
    }
    double sp = hypot(p->wvx, p->wvy), top = 1900 * s;
    if (sp > top) { p->wvx *= top / sp; p->wvy *= top / sp; }
    if (swinging) {                                     /* body hangs along the rope; reels in so its feet clear the floor */
        double ux = p->sx[0] - mx, uy = p->sy[0] - my, d = hypot(ux, uy);
        if (d > 1) a = atan2(-ux, -uy);
        double room = p->work_b - p->sy[0] - h * 1.3;
        if (room > 60 * s && p->web_len > room) p->web_len -= 12 * s;
    } else if (ph == 5) a += dir * 2 * M_PI / (0.8 * TPS);      /* backflip */
    else a += wrap_pi(0 - a) * 0.15;
    p->angle = a;
    if (ph == 5) { p->px = mx + sin(a) * h * 0.5; p->py = my + cos(a) * h * 0.5; p->frame = F_SIT; }    /* spins about its middle */
    else { double ox, oy; int fr = XF_ANIM(AN_SWING, p->wvx * dir > 0); hand_off(p, fr, a, &ox, &oy); p->frame = fr; p->px = mx - ox; p->py = my - oy; }

    if (p->px > p->work_r + half_w(p)) p->px -= p->work_r - p->work_l;           /* out one side, in the other */
    else if (p->px < p->work_l - half_w(p)) p->px += p->work_r - p->work_l;
    if (my < p->work_t + 10) { p->py += p->work_t + 10 - my; if (p->wvy < 0) p->wvy = 0; }
    if (p->py >= p->work_b - frame_low(p, F_STAND) && p->wvy > 0 && !(swinging && t < 20)) {      /* touched down: that's the end of it */
        double vx = p->wvx, vy = p->wvy; p->angle = 0; p->web = 0; pup_drop(p, vx * 0.6, -vy * 0.2); return;
    }

    if (swinging) {
        web_line(p, 1);
        double side = (mx - p->sx[0]) * dir;
        int rising = p->wvy < 0 && p->wvx * dir > 0;
        double nx, ny; Window nw;
        int next = ph == 1 && rising && side > p->web_len * 0.45 && web_find(p, mx, my, dir, p->web_win, &nx, &ny, &nw);
        if (next || (rising && side > p->web_len * 0.72) || t > 3 * TPS) {
            web_let_go(p);
            p->pup_phase = ph == 1 ? 2 : 5;
            if (ph == 4) say(p, L"backflip!!", 30);
        }
    } else if (ph == 2) {                               /* in the air, looking for the next app */
        double nx, ny; Window nw;
        if (t > 4 && web_find(p, mx, my, dir, p->web_win, &nx, &ny, &nw)) { p->sx[0] = nx; p->sy[0] = ny; p->web_win = nw; p->pup_phase = 3; p->pup_t = 0; }
        else if (t > 2 * TPS) { p->angle = 0; pup_drop(p, p->wvx, p->wvy); }
    } else if (ph == 3) {
        p->web_len = 0; web_line(p, clampd(t / 5.0, 0, 1));
        if (t >= 5) { p->pup_phase = 4; web_attach(p, mx, my); say(p, L"thwip!", 25); }
    } else if (t > 1.2 * TPS) { p->angle = 0; p->web = 0; pup_drop(p, p->wvx, p->wvy); }
}
static void stunt_tick(void)
{
    stack_tick();
    for (int i = 0; i < WHO_COUNT; i++) {
        Pet *p = &g_pets[i];
        if (!p->alive) continue;
        if (p->st != ST_BRIDGE) { p->pup = PUP_NONE; p->web = 0; continue; }     /* grabbed out of it */
        if (p->pup == PUP_SPIDER) spider_tick(p);
        else if (p->pup == PUP_SWING) swing_tick(p);
        else if (p->pup == PUP_BOUNCE) bounce_tick(p);
        else if (p->pup == PUP_WARP) {
            int dir = p->facing; double out = half_w(p) * 2.2, spd = ev_speed(p);
            p->px += dir * spd * 0.45; p->frame = F_WALK0 + (++p->pup_t / 4) % 6; p->py = p->from_y;      /* strolls through */
            if (!p->pup_phase && (dir > 0 ? p->px > p->work_r + out : p->px < p->work_l - out)) { p->px = dir > 0 ? p->work_l - out : p->work_r + out; p->pup_phase = 1; }
            else if (p->pup_phase && (dir > 0 ? p->px > p->work_l + 90 * p->s : p->px < p->work_r - 90 * p->s)) {
                p->pup = PUP_NONE; p->py = p->work_b - frame_low(p, F_STAND); set_state(p, ST_STAND, rnd(40, 90));
            }
        }
    }
    if (g_tick >= g_st.next) {                          /* now and then, on their own */
        int wait = rnd(6, 14);
        if (g_st.next && !g_gun) {
            if (g_st.n) { if (g_st.landed == 1 && rnd(0, 99) < 75) stack_join(); wait = rnd(3, 6); }
            else if (!g_sc.kind && !g_ev.kind && !g_br.on) {
                int r = rnd(0, 99), c[WHO_COUNT], n = 0;
                for (int i = 0; i < WHO_COUNT; i++) if (sc_free(&g_pets[i])) c[n++] = i;
                if (r < 35) { if (stack_join()) wait = rnd(3, 6); }
                else if (n && r < 65) start_spider(&g_pets[c[rand() % n]]);
                else if (n && r < 80) start_warp(&g_pets[c[rand() % n]]);
                else if (n) try_ceiling(&g_pets[c[rand() % n]]);
            }
        }
        g_st.next = g_tick + (unsigned)(wait * TPS);
    }
}
