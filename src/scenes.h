/* Short acted scenes. Actors stand in ST_EVENT (ACT_SCENE); the one being carried is a puppet (ST_BRIDGE).
 * 1: Trey asks "did you follow me on github yet" (no -> he picks them up and throws them at a top corner).
 * 2: two friends lift a third, squat, jump and boost them to the top of the screen. Included by winplay.h. */
static struct { int kind, phase, t, a, b, v, yes; double vx; } g_sc;

/* throw / boost: leave the ground so as to arrive at (tx,ty) near the top of the arc */
static void launch_to(Pet *v, double tx, double ty)
{
    double g = g_world.g > 100 ? g_world.g : 100, h = v->py - ty;
    if (h < 80) h = 80;
    double vy = sqrt(2 * g * h) * 1.04, T = vy / g, vx = (tx - v->px) / T * 1.03;
    br_fling(v, clampd(vx, -3200, 3200), -clampd(vy, 0, 3300));
    v->flight = FLIGHT_TARGET; v->tgt_kind = TGT_FLOOR; v->tgt_win = 0;
}
static void sc_end(void)
{
    if (!g_sc.kind) return;
    g_sc.kind = 0;
    Pet *a = &g_pets[g_sc.a], *v = &g_pets[g_sc.v];
    if (a->alive && a->st == ST_EVENT && a->act == ACT_SCENE) act_end(a);
    if (g_sc.b >= 0) { Pet *b = &g_pets[g_sc.b]; if (b->alive && b->st == ST_EVENT && b->act == ACT_SCENE) act_end(b); }
    if (v->alive && v->st == ST_BRIDGE) br_fling(v, 0, 0);
    else if (v->alive && v->st == ST_EVENT && v->act == ACT_SCENE) act_end(v);
}
static int sc_free(Pet *p) { return p->alive && !p->uq && !p->dead && !p->rope && !p->pressed && !p->rb_on && on_ground(p) && p->st != ST_PET; }
/* someone on the same surface as v (other than v and skip) */
static int sc_near(Pet *v, int skip)
{
    int best = -1; double bd = 1e18;
    for (int i = 0; i < WHO_COUNT; i++) {
        Pet *p = &g_pets[i];
        if (p == v || i == skip || !sc_free(p) || p->plat != v->plat || p->plat_bot != v->plat_bot) continue;
        double d = fabs(p->px - v->px); if (d < bd) { bd = d; best = i; }
    }
    return best;
}
static void spawn(int who, Pet *near_pet);
/* answer: 1 yes, 0 no, -1 up to them */
static int start_github(Pet *v, int answer)
{
    if (g_sc.kind) sc_end();
    Pet *t = &g_pets[WHO_TREY];
    if (!t->alive) { spawn(WHO_TREY, v); return 0; }           /* he has to get here first */
    if (!v || v == t) { int i = sc_near(t, -1); if (i < 0) return 0; v = &g_pets[i]; }
    if (!sc_free(t) || !sc_free(v) || t->plat != v->plat || t->plat_bot != v->plat_bot) return 0;
    act_begin(t, ACT_SCENE, 900); act_begin(v, ACT_SCENE, 900);
    g_sc.kind = 1; g_sc.phase = 0; g_sc.t = 0; g_sc.a = WHO_TREY; g_sc.b = -1; g_sc.v = v->who;
    g_sc.yes = answer < 0 ? rnd(0, 99) < 45 : answer;
    return 1;
}
static int start_boost(Pet *v)
{
    if (g_sc.kind) sc_end();
    if (!v) { int c[WHO_COUNT], n = 0; for (int i = 0; i < WHO_COUNT; i++) if (sc_free(&g_pets[i])) c[n++] = i; if (n < 3) return 0; v = &g_pets[c[rand() % n]]; }
    if (!sc_free(v)) return 0;
    int a = sc_near(v, -1); if (a < 0) return 0;
    int b = sc_near(v, a);  if (b < 0) return 0;
    if (g_pets[a].px > g_pets[b].px) { int t = a; a = b; b = t; }
    act_begin(v, ACT_SCENE, 900); act_begin(&g_pets[a], ACT_SCENE, 900); act_begin(&g_pets[b], ACT_SCENE, 900);
    g_sc.kind = 2; g_sc.phase = 0; g_sc.t = 0; g_sc.a = a; g_sc.b = b; g_sc.v = v->who;
    say(&g_pets[a], L"boost time!!", 55);
    return 1;
}
static void sc_lift(Pet *v)               /* the one being carried becomes a puppet */
{
    v->from_x = v->px; v->from_y = v->py;
    v->plat = 0; v->rb_on = 0; v->facing = 1;
    set_state(v, ST_BRIDGE, 0);
}
static void sc_tick(void)
{
    if (!g_sc.kind) return;
    Pet *a = &g_pets[g_sc.a], *v = &g_pets[g_sc.v], *b = g_sc.b >= 0 ? &g_pets[g_sc.b] : NULL;
    if (!a->alive || !v->alive || a->st != ST_EVENT || a->act != ACT_SCENE || (b && (!b->alive || b->st != ST_EVENT || b->act != ACT_SCENE))) { sc_end(); return; }
    int carried = v->st == ST_BRIDGE;
    if (!carried && (v->st != ST_EVENT || v->act != ACT_SCENE)) { sc_end(); return; }
    int t = ++g_sc.t;
    a->act_t++; if (b) b->act_t++;
    a->hop = 0; if (b) b->hop = 0;
    if (g_sc.kind == 1) {
        int side = a->px < v->px ? -1 : 1;
        switch (g_sc.phase) {
        case 0:                                                 /* walks over */
            v->frame = F_STAND; v->act_t++;
            if (fabs(a->px - v->px) > 75 * a->s) { double x = v->px + side * 70 * a->s; ev_walk(a, x, ev_speed(a)); if (t < 250) break; }
            face(a, v); face(v, a); a->frame = v->frame = F_STAND;
            say(a, L"hey, did you follow me on github yet", 95); g_sc.phase = 1; g_sc.t = 0;
            break;
        case 1:
            a->frame = F_STAND; v->frame = F_STAND; face(a, v); face(v, a);
            if (t == 85) say(v, g_sc.yes ? (rnd(0, 1) ? L"yeah i did!" : L"yes!! just now") : (rnd(0, 1) ? L"...no." : L"nah"), 55);
            if (g_sc.yes) {
                if (t > 120) { a->frame = F_WAVE0 + (t / 6) % 2; if (t == 121) say(a, L"W. you're goated", 70); v->hop = -fabs(sin(t * 0.2)) * 10 * v->s; }
                if (t > 180) { v->hop = 0; sc_end(); }
            } else if (t > 100) { g_sc.phase = 2; g_sc.t = 0; }
            break;
        case 2:                                                 /* steps in and grabs */
            a->frame = XF_CONGA0; face(a, v); v->frame = F_SURPRISED;
            if (ev_walk(a, v->px + side * 34 * a->s, ev_speed(a) * 1.6) || t > 40) {
                a->frame = XF_CONGA0; face(a, v); say(v, L"wait wait wait", 45);
                sc_lift(v); g_sc.phase = 3; g_sc.t = 0;
            } else a->frame = XF_ANIM(AN_CHEER, (t / 8) % 2);      /* carrying, arms overhead */
            break;
        case 3: {                                               /* over his head */
            double u = clampd(t / 18.0, 0, 1), h = stand_height(a);
            a->frame = XF_LEAP;
            br_fly(v, a->px - stand_height(v) * 0.5, a->py - h * 1.02, u, 0);
            v->angle = -M_PI / 2 * u; v->frame = F_FALL0;
            if (t >= 34) { g_sc.phase = 4; g_sc.t = 0; say(a, L"THEN GO.", 45); }
            break;
        }
        case 4: {                                               /* winds up and lets fly: the corner away from him */
            a->frame = t < 8 ? F_LAND : XF_LEAP;
            if (t < 8) { v->py += 3 * a->s; break; }
            int right = a->px < (a->work_l + a->work_r) / 2;
            a->facing = right ? 1 : -1;
            launch_to(v, right ? v->work_r - 40 * v->s : v->work_l + 40 * v->s, v->work_t + stand_height(v) * 0.7);
            say(v, pick(CHARS[v->who].thrown), 55);
            g_sc.phase = 5; g_sc.t = 0;
            break;
        }
        default:
            a->frame = F_STAND;
            if (t > 40) { if (a->b_life <= 0) say(a, L"should've followed", 60); g_sc.kind = 0; act_end(a); }
            break;
        }
        return;
    }
    /* boost */
    double h = stand_height(a), mid = v->px;
    switch (g_sc.phase) {
    case 0: {
        v->frame = F_STAND; v->act_t++;
        int ok = ev_walk(a, mid - 46 * a->s, ev_speed(a)) & ev_walk(b, mid + 46 * b->s, ev_speed(b));
        if (ok || t > 260) { a->facing = 1; b->facing = -1; sc_lift(v); g_sc.phase = 1; g_sc.t = 0; }
        break;
    }
    case 1:                                                     /* up into their arms */
    case 2: {                                                   /* squat ... */
        double u = g_sc.phase == 1 ? clampd(t / 18.0, 0, 1) : 1;
        a->facing = 1; b->facing = -1;
        a->frame = b->frame = g_sc.phase == 1 ? XF_CONGA0 : F_LAND;
        br_fly(v, mid, a->py - h * (g_sc.phase == 1 ? 0.55 : 0.32), u, 20 * v->s);
        v->from_y = a->py; v->frame = F_SIT;
        if (g_sc.phase == 1 && t > 28) { g_sc.phase = 2; g_sc.t = 0; say(b, L"three, two, one...", 40); }
        else if (g_sc.phase == 2 && t > 40) { g_sc.phase = 3; g_sc.t = 0; }
        break;
    }
    case 3: {                                                   /* ... and JUMP */
        double u = clampd(t / 10.0, 0, 1);
        a->frame = b->frame = XF_LEAP;
        a->hop = b->hop = -sin(u * M_PI * 0.5) * 50 * a->s;
        v->px = mid; v->py = a->py + a->hop - h * (0.32 + 0.6 * u); v->frame = XF_LEAP;
        if (t >= 10) {
            say(a, L"UP YOU GO!!", 45);
            br_fling(v, rnd(-60, 60), -clampd(sqrt(2 * (g_world.g > 100 ? g_world.g : 100) * (v->py - v->work_t)) * 1.12, 600, 3300));
            v->flight = FLIGHT_TARGET; v->tgt_kind = TGT_HANG; v->tgt_win = CEIL_WIN;    /* grabs the top of the screen */
            set_state(v, ST_FALL, 0); v->rb_on = 0; v->limbs = 0; v->angle = 0;      /* feet first, reaching up */
            v->vx = 0; v->vy = -clampd(sqrt(2 * (g_world.g > 100 ? g_world.g : 100) * (v->py - v->work_t - stand_height(v) * 0.7)) * 1.08, 600, 3300);
            g_sc.phase = 4; g_sc.t = 0;
        }
        break;
    }
    default:
        a->frame = b->frame = t < 14 ? F_LAND : F_WAVE0 + (t / 6) % 2;
        a->hop = b->hop = t < 8 ? -(8 - t) * 6 * a->s : 0;
        if (t > 70) { g_sc.kind = 0; act_end(a); act_end(b); }
        break;
    }
}
