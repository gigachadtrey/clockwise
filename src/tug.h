/* Pulling on a tower: it does not come apart at the first tug. Whoever you have hold of follows the pointer on elastic,
 * the rest stretch after them, everybody buzzes and complains; let go and it springs back, pull far enough and it breaks. */
static struct { int on, who, t, broke, base; double base_x; } g_tug;

static int in_stack(int i) { for (int k = 0; k < g_st.n; k++) if (g_st.m[k] == i) return k; return -1; }
static int in_tower(int i) { if (g_tw.kind) for (int k = 0; k < g_tw.n; k++) if (g_tw.m[k] == i) return k; return -1; }

/* begin_drag asks first: 1 = still stretching, not dragged yet */
static int stretch_hold(Pet *p)
{
    if (!p->pressed || (g_tug.on && g_tug.broke)) return 0;
    if (g_tug.on) return g_tug.who == p->who;
    int puppet = p->st == ST_BRIDGE && (p->pup == PUP_STACK || p->pup == PUP_TOWER);
    if (!puppet && !(g_st.n > 1 && g_st.m[0] == p->who)) return 0;
    g_tug.on = 1; g_tug.who = p->who; g_tug.t = 0; g_tug.broke = 0;
    say(p, L"HEY!! stop pulling", 40);
    return 1;
}
static void stretch_restore(void) { if (g_tug.base > 0) g_pets[g_tug.base - 1].px = g_tug.base_x; g_tug.base = 0; }
static void stretch_tick(void)
{
    if (!g_tug.on) return;
    Pet *p = &g_pets[g_tug.who];
    int tw = in_tower(g_tug.who), st = in_stack(g_tug.who), k = tw >= 0 ? tw : st;
    if (!p->alive || k < 0 || !p->pressed) {                          /* let go (or it fell down anyway) */
        if (p->alive && !p->pressed && k >= 0) say(p, L"phew...", 35);
        g_tug.on = 0; return;
    }
    int cx, cy; pointer_pos(&cx, &cy);
    double dx = cx - p->down_x, dy = cy - p->down_y, d = hypot(dx, dy), strain = d / (150 * p->s);
    if (strain >= 1) {                                                /* it gives */
        g_tug.broke = 1;
        int n = tw >= 0 ? g_tw.n : g_st.n; const int *m = tw >= 0 ? g_tw.m : g_st.m;
        say(&g_pets[m[(k + 1) % n]], L"NOOOO", 40);
        begin_drag(p);
        g_tug.on = 0; g_tug.broke = 0;
        if (tw >= 0) tw_fall(-1); else stack_fall();
        return;
    }
    ++g_tug.t;
    int n = tw >= 0 ? g_tw.n : g_st.n; const int *m = tw >= 0 ? g_tw.m : g_st.m;
    for (int i = 0; i < n; i++) {
        Pet *o = &g_pets[m[i]];
        double w = 0.55 * pow(0.62, abs(i - k)), buzz = (1.5 + 5 * strain) * o->s;
        double ox = dx * w + rnd(-10, 10) * 0.1 * buzz, oy = dy * w + rnd(-10, 10) * 0.1 * buzz;
        if (tw < 0 && i == 0) { g_tug.base = m[0] + 1; g_tug.base_x = o->px; o->px += ox; }       /* the one on the ground only slides */
        else { o->px += ox; o->py += oy; }
        o->gen++;
    }
    if (g_tug.t % (int)(TPS * 0.8) == 10) {
        static const wchar_t *ow[] = { L"we're STRETCHING", L"ow ow ow", L"hold ON", L"don't you dare", L"my legs are getting longer", L"let GO of them" };
        say(&g_pets[m[rand() % n]], ow[rand() % 6], 30);
    }
}
