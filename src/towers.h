/* Towers to the top of the screen. HANG: a chain dangling from the top bar, each one holding the ankles of the one above.
 * COLUMN: that chain, plus a stack built up from the floor underneath it, and one in the middle joining the two; after a
 * while they start to give out, or somebody takes a run-up and cannonballs the one in the middle. All are puppets
 * (PUP_TOWER): grab, hit or shoot any of them and the whole thing comes down. Nobody jumps the whole screen by
 * themselves: the ones heading for the top get thrown up by a friend until the chain hangs low enough to reach. */
enum { TW_OFF, TW_HANG, TW_COLUMN };
enum { TR_BOOST, TR_TOP, TR_BOTTOM, TR_MIDDLE, TR_BALL };
#define TW_PART 7                              /* five, and two more if that is what it takes to meet */
static struct { int kind, n, m[WHO_COUNT], role[WHO_COUNT], nt, nb, t, hold, step, ball, bt, swing; double x, floor, px[WHO_COUNT + 1], py[WHO_COUNT + 1], ox[WHO_COUNT + 1], oy[WHO_COUNT + 1], mid_x, mid_y; unsigned next; } g_tw;
static const wchar_t *TW_STRAIN[] = { L"i can barely hold on...", L"my arms!!", L"we're slipping", L"HURRY UP", L"i can't hold up anymore", L"who is so HEAVY", L"don't you DARE move", L"this was a bad idea" };

static void tw_fall(double blast_x)             /* blast_x < 0: they just give out */
{
    if (!g_tw.kind) return;
    g_tw.kind = TW_OFF;
    for (int i = 0; i < g_tw.n; i++) {
        if (!puppet_of(g_tw.m[i], PUP_TOWER)) continue;
        Pet *p = &g_pets[g_tw.m[i]];
        double away = p->px < g_tw.x ? -1 : 1;
        p->angle = 0;
        if (blast_x >= 0) pup_drop(p, (rnd(0, 1) ? 1 : -1) * rnd(250, 750) * p->s, -rnd(150, 520) * p->s);
        else if (g_tw.role[i] == TR_BOOST || (g_tw.role[i] == TR_BOTTOM && p->py > g_tw.floor - 20 * p->s)) { p->py = g_tw.floor; pup_drop(p, away * 90 * p->s, -90 * p->s); }
        else pup_drop(p, away * rnd(40, 260) * p->s, -rnd(0, 160) * p->s);
    }
}
static int tw_add(int who, int role) { g_tw.m[g_tw.n] = who; g_tw.role[g_tw.n] = role; return g_tw.n++; }
static double tw_link(int who) { return stand_height(&g_pets[who]) * 0.86; }

static int start_tower(int kind)
{
    if (g_tw.kind || g_gun) return 0;
    int c[WHO_COUNT], n = 0;
    for (int i = 0; i < WHO_COUNT; i++) { Pet *p = &g_pets[i]; if (sc_free(p) && !p->uq && p->st != ST_SIT && !p->plat && !p->plat_bot) c[n++] = i; }
    for (int i = n - 1; i > 0; i--) { int j = rand() % (i + 1), t = c[i]; c[i] = c[j]; c[j] = t; }
    if (n < 2) return 0;
    Pet *a = &g_pets[c[0]];
    double h = stand_height(a), floor = a->work_b - frame_low(a, F_STAND), room = floor - a->work_t, lo = a->work_l + 160 * a->s, hi = a->work_r - 160 * a->s;
    if (hi <= lo) return 0;
    memset(&g_tw, 0, offsetof(__typeof__(g_tw), next));
    g_tw.floor = floor; g_tw.x = clampd(a->px + rnd(-200, 200), lo, hi);
    int k = 0;
    if (kind == TW_HANG) {
        int links = n - 1 < 5 ? n - 1 : 5, fit = (int)((room - 0.3 * h) / (0.9 * h));
        if (links > fit) links = fit;
        if (links < 1) return 0;
        if (links > 1) links = rnd(2, links);
        tw_add(c[k++], TR_BOOST);
        for (int i = 0; i < links; i++) tw_add(c[k++], TR_TOP);
        g_tw.nt = links;
        g_tw.swing = links >= 4 && !g_hv.on && rnd(0, 99) < 65;
    } else {                                    /* as many from each end as it takes to leave one pet's gap */
        double top = 0, bot = 0; int top_[TW_PART], bot_[TW_PART], nt = 0, nb = 0;
        while (room - top - bot > 1.3 * h) {
            int up = nb <= nt ? 0 : 1;           /* floor first: somebody has to do the throwing */
            if (k >= n - 1 || (up ? nt : nb) >= TW_PART) return 0;
            int who = c[k++];
            if (up) { top_[nt++] = who; top += tw_link(who); } else { bot_[nb++] = who; bot += stand_height(&g_pets[who]) * 0.9; }
        }
        if (!nt || !nb || k >= n) return 0;
        for (int i = 0; i < nb || i < nt; i++) { if (i < nb) tw_add(bot_[i], TR_BOTTOM); if (i < nt) tw_add(top_[i], TR_TOP); }
        tw_add(c[k++], TR_MIDDLE);
        g_tw.nt = nt; g_tw.nb = nb;
    }
    g_tw.kind = kind; g_tw.ball = -1; g_tw.step = 0;
    for (int i = 0; i < g_tw.n; i++) pup_begin(&g_pets[g_tw.m[i]], PUP_TOWER);
    g_tw.px[0] = g_tw.x; g_tw.py[0] = a->work_t + 3 * a->s; g_tw.ox[0] = g_tw.px[0]; g_tw.oy[0] = g_tw.py[0];
    say(&g_pets[g_tw.m[0]], kind == TW_HANG ? L"up you go" : L"TOWER TIME", 45);
    return 1;
}

/* the dangling chain: points joined by one pet each, swinging under gravity */
static void tw_rope(int links, const int *who)
{
    for (int i = 1; i <= links; i++) {
        double vx = (g_tw.px[i] - g_tw.ox[i]) * 0.985, vy = (g_tw.py[i] - g_tw.oy[i]) * 0.985;
        g_tw.ox[i] = g_tw.px[i]; g_tw.oy[i] = g_tw.py[i];
        g_tw.px[i] += vx; g_tw.py[i] += vy + grav_px() / (TPS * TPS);
    }
    for (int it = 0; it < 12; it++)
        for (int i = 1; i <= links; i++) {
            double L = tw_link(who[i - 1]), dx = g_tw.px[i] - g_tw.px[i - 1], dy = g_tw.py[i] - g_tw.py[i - 1], d = hypot(dx, dy); if (d < 0.01) { d = 1; dy = 1; }
            double f = (d - L) / d, share = i == 1 ? 1 : 0.5;
            g_tw.px[i] -= dx * f * share; g_tw.py[i] -= dy * f * share;
            if (i > 1) { g_tw.px[i - 1] += dx * f * (1 - share); g_tw.py[i - 1] += dy * f * (1 - share); }
        }
}

static void tower_tick(void)
{
    if (g_tw.kind) {
        for (int i = 0; i < g_tw.n; i++) if (!puppet_of(g_tw.m[i], PUP_TOWER)) { tw_fall(-1); return; }
        int top[WHO_COUNT], nt = 0; double height = 0;
        int arrived = g_tw.step / 1;            /* members [0, step) are in place; `step` is on the way */
        double shake = g_tw.hold > 2 * TPS ? fmin(1.0, (g_tw.hold - 2 * TPS) / (3.0 * TPS)) : 0;
        for (int i = 0; i < arrived && i < g_tw.n; i++) if (g_tw.role[i] == TR_TOP) top[nt++] = g_tw.m[i];
        if (shake > 0 && g_tw.ball < 0) for (int i = 1; i <= nt; i++) g_tw.px[i] += rnd(-10, 10) * 0.25 * shake * g_pets[top[0]].s;
        if (nt) tw_rope(nt, top);
        int ti = 0;
        for (int i = 0; i < g_tw.n; i++) {
            Pet *p = &g_pets[g_tw.m[i]];
            double jit = shake * rnd(-10, 10) * 0.35 * p->s;
            int role = g_tw.role[i];
            double bh = height;
            if (role == TR_BOTTOM) height += stand_height(p) * 0.9;
            if (i > arrived || role == TR_BALL) continue;              /* still waiting their turn */
            if (i == arrived) {                                        /* on the way */
                if (!p->pup_phase) {                                   /* walks to the foot of it first */
                    if (!near_walk(p, g_tw.x, (role == TR_BOOST ? 40 : 150) * p->s)) continue;
                    jump_from_here(p);
                }
                double u = ++p->pup_t / (double)(role == TR_BOOST ? 12 : 26);
                if (role == TR_BOOST) { br_fly(p, g_tw.x + 6 * p->s, g_tw.floor, u, 20 * p->s); p->frame = XF_LEAP; }
                else if (role == TR_BOTTOM) { br_fly(p, g_tw.x, g_tw.floor - bh, u, 80 * p->s); p->frame = XF_LEAP; }
                else if (role == TR_MIDDLE) {
                    g_tw.mid_x = (g_tw.x + g_tw.px[g_tw.nt]) / 2; g_tw.mid_y = g_tw.floor - height;
                    br_fly(p, g_tw.mid_x, g_tw.mid_y, u, 70 * p->s); p->frame = XF_LEAP;
                } else {
                    double ax = g_tw.px[nt], ay = g_tw.py[nt], ox, oy; hand_off(p, XF_ANIM(AN_SWING, 0), 0, &ox, &oy);
                    br_fly(p, ax - ox, ay - oy, u, 40 * p->s); p->frame = XF_ANIM(AN_SWING, 0);
                    Pet *t = &g_pets[g_tw.m[0]]; if (u < 0.3) t->frame = XF_ANIM(AN_CHEER, 0);              /* heave! */
                }
                if (u >= 1) {
                    g_tw.step++; p->pup_t = 0; p->angle = 0;
                    if (role == TR_TOP) { g_tw.px[nt + 1] = g_tw.px[nt] + rnd(-30, 30) * p->s; g_tw.py[nt + 1] = g_tw.py[nt] + tw_link(p->who); g_tw.ox[nt + 1] = g_tw.px[nt + 1]; g_tw.oy[nt + 1] = g_tw.py[nt + 1]; }
                    if (rnd(0, 2) == 0) say(p, pick(CHARS[p->who].hop), 30);
                }
                continue;
            }
            if (role == TR_BOOST) { p->px = g_tw.x + 6 * p->s; p->py = g_tw.floor; p->frame = XF_ANIM(AN_CHEER, (g_tick / 12) % 2); }
            else if (role == TR_BOTTOM) { p->px = g_tw.x + jit + sin(g_tick * 0.09 + bh) * bh * 0.012; p->py = g_tw.floor - bh; p->frame = i + 1 < g_tw.n ? XF_ANIM(AN_PULL, 0) : F_STAND; }
            else if (role == TR_MIDDLE) {
                Pet *q = p; double x = (g_tw.x + g_tw.px[g_tw.nt]) / 2, y = g_tw.floor - height;
                q->px = x + jit; q->py = y; g_tw.mid_x = x; g_tw.mid_y = y; q->frame = XF_ANIM(AN_CHEER, 0);       /* hands up to the chain */
            } else {
                double ax = g_tw.px[ti], ay = g_tw.py[ti], L = tw_link(p->who);
                ti++;
                p->sx[0] = ax; p->sy[0] = ay;
                hang_by_hand(p, XF_ANIM(AN_SWING, 0), ax, ay, (g_tw.px[ti] - ax) / L, (g_tw.py[ti] - ay) / L);
            }
            if (g_tw.role[i] == TR_BOTTOM && i == 0) p->py = g_tw.floor;
        }
        ++g_tw.t;
        if (g_tw.step < g_tw.n) { if (g_tw.t > 90 * TPS) tw_fall(-1); return; }
        g_tw.hold++;
        if (g_tw.kind == TW_HANG && g_tw.swing && nt == g_tw.nt && !g_hv.on) {     /* the whole chain swings, and the bottom one is let go */
            int L = g_tw.nt;
            Pet *o = &g_pets[top[L - 1]];
            double vx = (g_tw.px[L] - g_tw.ox[L]), dir = vx < 0 ? -1 : 1;
            if (g_tw.hold == 1) { g_tw.ox[L] -= 5 * o->s; say(&g_pets[top[0]], L"SWING!!", 45); }
            if (fabs(g_tw.px[L] - g_tw.x) < 260 * o->s) for (int i = 1; i <= L; i++) g_tw.ox[i] -= dir * 0.22 * o->s * i / L;    /* pumping with the swing */
            if (g_tw.hold == 2 * (int)TPS) say(o, L"faster... FASTER", 40);
            if ((g_tw.hold > 4 * TPS && fabs(vx) > 5 * o->s && (g_tw.px[L] - g_tw.x) * dir > 30 * o->s) || g_tw.hold > 9 * TPS) {
                double side = dir > 0 ? o->work_r - o->px : o->px - o->work_l;
                memset(&g_hv, 0, offsetof(__typeof__(g_hv), next));
                g_hv.on = g_hv.out = g_hv.t = g_hv.flip = 1; g_hv.v = top[L - 1];
                g_hv.floor = o->work_b - frame_low(o, F_STAND);
                g_hv.vx = dir * fmax(1000 * o->s, side + 150 * o->s); g_hv.vy = -600 * o->s;
                o->pup = PUP_HEAVE; o->angle = 0;
                say(o, L"YEEEEET", 45);
                tw_fall(-1);
            }
            return;
        }
        if (g_tw.kind == TW_HANG) {
            if (g_tw.nt >= 5 && g_tw.hold == (int)TPS) { say(&g_pets[g_tw.m[1]], L"TOO HEAVY!!", 45); }
            if (g_tw.hold > (g_tw.nt >= 5 ? TPS * 3 / 2 : 7 * TPS)) tw_fall(-1);
            return;
        }
        if (g_tw.hold == (int)(2 * TPS) && g_tw.ball < 0) {              /* somebody left over? */
            int c[WHO_COUNT], n = 0;
            for (int i = 0; i < WHO_COUNT; i++) { Pet *p = &g_pets[i]; if (sc_free(p) && !p->uq && p->st != ST_SIT && !p->plat && !p->plat_bot) c[n++] = i; }
            if (n && rnd(0, 99) < 70) {
                int who = c[rand() % n]; Pet *b = &g_pets[who];
                g_tw.ball = tw_add(who, TR_BALL); g_tw.step = g_tw.n; g_tw.bt = 0; pup_begin(b, PUP_TOWER);
                say(b, L"hold that pose", 45);
            }
        }
        if (g_tw.ball >= 0) {
            Pet *b = &g_pets[g_tw.m[g_tw.ball]];
            int side = g_tw.x > (b->work_l + b->work_r) / 2 ? -1 : 1;             /* the far side from the tower */
            double start = side < 0 ? b->work_l + 70 * b->s : b->work_r - 70 * b->s, mark = g_tw.x + side * 260 * b->s;
            g_tw.hold = (int)(2 * TPS) + 1 + (int)(TPS * 0.8);                           /* shaky, but they hang on to see this */
            b->py = b->pup_phase < 2 ? g_tw.floor : b->py;
            if (b->pup_phase == 0) {                      /* strolls over to the far side */
                double d = start - b->px, v = 4.5 * b->s;
                if (fabs(d) <= v) { b->px = start; b->pup_phase = 1; b->pup_t = 0; say(b, L"here i come", 35); }
                else { b->facing = d < 0 ? -1 : 1; b->px += b->facing * v; b->frame = F_WALK0 + (++b->pup_t / 3) % 6; }
                if (++g_tw.bt > 20 * TPS) tw_fall(-1);
            } else if (b->pup_phase == 1) {               /* runs up */
                b->facing = -side; double v = (5 + fmin(8, ++b->pup_t * 0.35)) * b->s;
                b->px += b->facing * v; b->frame = F_WALK0 + (b->pup_t / 2) % 6;
                if ((b->px - mark) * side <= 0) { b->pup_phase = 2; b->pup_t = 0; b->from_x = b->px; b->from_y = b->py; say(b, L"CANNONBALLLL!!!", 45); }
            } else {
                double u = ++b->pup_t / 24.0;
                br_fly(b, g_tw.mid_x, g_tw.mid_y, u, 90 * b->s); b->frame = XF_ANIM(AN_SNEEZE, 0); b->angle = b->facing * u * 2 * M_PI;
                if (u >= 1) {
                    double x = g_tw.mid_x;
                    say(&g_pets[g_tw.m[0]], L"STRIKE!!", 45);
                    tw_fall(x);
                    for (int i = 0; i < WHO_COUNT; i++) { Pet *o = &g_pets[i]; if (sc_free(o) && !o->uq && fabs(o->px - x) < 220 * o->s) pet_knock(o, (o->px < x ? -1 : 1) * 420 * o->s, -320 * o->s, o->plat); }
                }
            }
            return;
        }
        if (g_tw.hold > TPS * 2 && g_tw.hold % (int)(TPS * 2 / 3) == 0) { Pet *p = &g_pets[g_tw.m[rand() % g_tw.n]]; say(p, TW_STRAIN[rand() % 8], 35); }
        if (g_tw.hold > 7 * TPS) tw_fall(-1);
        return;
    }
    if (g_uq_hold_random || g_tick < g_tw.next) return;
    int first = !g_tw.next;
    g_tw.next = g_tick + (unsigned)(rnd(35, 80) * TPS);
    if (first || g_ev.kind || g_sc.kind || g_br.on || g_st.n) return;
    static int want;
    if (!want) want = rnd(0, 99) < 55 ? TW_COLUMN : TW_HANG;
    if (start_tower(want)) want = 0;
    else g_tw.next = g_tick + (unsigned)(4 * TPS);       /* not enough free just now: the same one again shortly */
}
