/* Stunts: piling up on each other's heads, warping through the sides of the screen, and swinging between apps on a
 * web. The pets doing them are puppets (ST_BRIDGE). Included by winplay.h; stunt_tick runs once per behaviour tick. */
enum { PUP_NONE, PUP_STACK, PUP_WARP, PUP_SPIDER, PUP_SWING, PUP_BOUNCE };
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
    if (!g_cgrab || g_gun || !sc_free(p) || mouse_buttons()) return 0;
    int cx, cy; pointer_pos(&cx, &cy);
    double h = stand_height(p), feet = cy + h * 0.85;
    if (cx < p->work_l + 60 || cx > p->work_r - 60 || cy < p->work_t + h || cy > (p->work_t + p->work_b) / 2) return 0;    /* top half only */
    if (p->py - feet > max_rise(p) * 1.15 || fabs(cx - p->px) > 700 * p->s) return 0;
    pup_begin(p, PUP_SWING);
    p->facing = cx < p->px ? -1 : 1; p->sx[0] = cx; p->sy[0] = cy;
    say(p, L"gimme a swing!", 35);
    return 1;
#else
    (void)p; return 0;
#endif
}
static void swing_tick(Pet *p)
{
    int cx, cy; pointer_pos(&cx, &cy);
    int t = ++p->pup_t, dir = p->facing;
    double r = stand_height(p) * 0.85;
    if (hypot(cx - p->sx[0], cy - p->sy[0]) > 260 * p->s) { pup_drop(p, dir * 150, -100); say(p, L"hey, hold still!", 45); return; }
    p->sx[0] = cx; p->sy[0] = cy;
    if (!p->pup_phase) {                                /* leaps and catches the pointer */
        double u = t / 20.0;
        br_fly(p, cx, cy + r, u, 40 * p->s); p->frame = XF_LEAP;
        if (u >= 1) { p->pup_phase = 1; p->pup_t = 0; }
        return;
    }
    double u = clampd(t / 42.0, 0, 1), th = (2.5 * M_PI) * u * u * (0.6 + 0.4 * u);    /* a full circle, faster and faster, and a bit more */
    p->px = cx + dir * r * sin(th); p->py = cy + r * cos(th); p->angle = -dir * th; p->frame = XF_LEAP;
    if (u >= 1) { say(p, L"WHEEE!", 40); up_to_top(p, dir * 60); }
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

/* ---- web swinging */
static int spider_windows(Plat **out, int cap)          /* one visible top edge for each different app window */
{
    int n = 0;
    for (int i = 0; i < g_nplats && n < cap; i++) {
        Plat *q = &g_plats[i];
        if (q->bot || q->y < work_t + 40 || q->y > work_b - 160) continue;
        int dup = 0; for (int k = 0; k < n; k++) if (out[k]->win == q->win) dup = 1;
        if (!dup) out[n++] = q;
    }
    return n;
}
static int start_spider(Pet *p)
{
    Plat *w[16]; int n = spider_windows(w, 16);
    if (n < 3 || !sc_free(p) || g_gscale <= 0) return 0;
    for (int i = 1; i < n; i++) for (int j = i; j > 0 && w[j]->x0 + w[j]->x1 < w[j - 1]->x0 + w[j - 1]->x1; j--) { Plat *t = w[j]; w[j] = w[j - 1]; w[j - 1] = t; }
    int dir = p->px < (p->work_l + p->work_r) / 2 ? 1 : -1;
    Plat *a = dir > 0 ? w[0] : w[n - 1], *b = dir > 0 ? w[n - 1] : w[0];
    pup_begin(p, PUP_SPIDER);
    p->facing = dir;
    p->sx[0] = (a->x0 + a->x1) / 2.0; p->sy[0] = a->y; p->sx[1] = (b->x0 + b->x1) / 2.0; p->sy[1] = b->y;
    say(p, rnd(0, 1) ? L"thwip!" : L"spider time", 40);
    return 1;
}
static void web_line(Pet *p, double ex, double ey)      /* from his hand to (ex,ey) */
{
    double hx = p->px, hy = p->py - stand_height(p) * 0.8;
    for (int k = 0; k < ROPE_N; k++) { double u = k / (double)(ROPE_N - 1); p->rope_x[k] = hx + (ex - hx) * u; p->rope_y[k] = hy + (ey - hy) * u; }
    p->web = 1;
}
static void spider_tick(Pet *p)
{
    int t = ++p->pup_t, k = p->pup_phase / 2, dir = p->facing;
    double h = stand_height(p), floor = p->work_b - frame_low(p, F_STAND);
    if (p->pup_phase == 0 || p->pup_phase == 2) {       /* throws the web */
        double u = clampd(t / 9.0, 0, 1), hx = p->px, hy = p->py - h * 0.8;
        p->frame = XF_ANIM(AN_POINT, 0); p->angle = 0;
        web_line(p, hx + (p->sx[k] - hx) * u, hy + (p->sy[k] - hy) * u);
        if (t >= 11) { p->pup_phase++; p->pup_t = 0; p->from_x = p->px - p->sx[k]; p->from_y = p->py - h * 0.8 - p->sy[k]; }
    } else if (p->pup_phase == 1 || p->pup_phase == 3) {   /* swings under the anchor to its other side */
        double u = clampd(t / 30.0, 0, 1), e = u * u * (3 - 2 * u);
        double r0 = hypot(p->from_x, p->from_y), th0 = atan2(p->from_x, p->from_y);
        double th1 = dir * 1.15, r1 = r0 * 0.7, th = th0 + (th1 - th0) * e, r = r0 + (r1 - r0) * e;
        p->px = p->sx[k] + r * sin(th);
        p->py = p->sy[k] + r * cos(th) + h * 0.8;
        if (p->py > floor) p->py = floor;
        p->frame = XF_LEAP;
        web_line(p, p->sx[k], p->sy[k]);
        if (u >= 1) { p->web = 0; p->pup_phase++; p->pup_t = 0; p->from_x = p->px; p->from_y = p->py; }
    } else if (p->pup_phase == 4) {                     /* lets go, backflips out of the side of the screen */
        double edge = dir > 0 ? p->work_r + h * 0.6 : p->work_l - h * 0.6, u = t / 34.0;
        br_fly(p, edge, clampd(p->from_y - 60 * p->s, p->work_t + h, floor), u, 150 * p->s);
        double th = -dir * 4 * M_PI * clampd(u, 0, 1), r = h * 0.4;
        p->angle = th; p->px -= sin(th) * r; p->py += cos(th) * r - r; p->frame = F_SIT;
        if (t == 4) say(p, L"backflip!!", 30);
        if (u >= 1) { p->px = dir > 0 ? p->work_l - h * 0.3 : p->work_r + h * 0.3; p->angle = 0; p->pup_phase = 5; p->pup_t = 0; }
    } else {                                            /* ...and comes out of the other one */
        p->frame = XF_LEAP;
        if (t >= 2) { p->px = dir > 0 ? p->work_l + half_w(p) + 4 : p->work_r - half_w(p) - 4; pup_drop(p, dir * 520, -260); }
    }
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
            p->px += dir * spd; p->frame = XF_SPRINT0 + (++p->pup_t / 2) % 8; p->py = p->from_y;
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
