/* The "Hang out with" menu: pick a friend (or how many) and something random happens with them. */
static void handle_cmd(Pet *p, int cmd);
static int hang_gang(Pet *p, int first_kind, const int *others, int n)
{
    int k = rand() % 5, ok = 0;
    g_ga_npick = n + 1; g_ga_pick[0] = p->who; for (int i = 0; i < n; i++) g_ga_pick[i + 1] = others[i];
    for (int i = 0; i < 5 && !ok; i++) ok = start_gang(first_kind + (k + i) % 5, p->who);
    g_ga_npick = 0;
    return ok;
}
static void hang_ready(Pet *p) { if (p->st == ST_SIT && !p->rb_on) set_state(p, ST_STAND, 40); }
static void hang_with(Pet *p, int other)
{
    Pet *o = &g_pets[other];
    if (!p->alive || !o->alive || o == p) return;
    hang_ready(p); hang_ready(o);
    int r = rand() % 10;                                     /* chat, hug, tag, wave, or one of the two-pet games */
    if (r >= 4 && !g_ga.kind && hang_gang(p, GX_HIGHFIVE, &other, 1)) return;
    handle_cmd(p, IDM_ACT + other * 4 + (r < 4 ? r : rand() % 4));
}
/* count: how many others (2, 3, 4), or 0 for as many as will come */
static void hang_group(Pet *p, int count)
{
    hang_ready(p);
    int c[WHO_COUNT], n = 0;                                  /* who can come, nearest first */
    for (int i = 0; i < WHO_COUNT; i++) { Pet *o = &g_pets[i]; if (i != p->who && o->alive) hang_ready(o); if (i != p->who && uq_free(o) && o->plat == p->plat) c[n++] = i; }
    for (int i = 1; i < n; i++) for (int j = i; j > 0 && fabs(g_pets[c[j]].px - p->px) < fabs(g_pets[c[j - 1]].px - p->px); j--) { int t = c[j]; c[j] = c[j - 1]; c[j - 1] = t; }
    if (!uq_free(p) || n < (count ? count : 2)) { say(p, L"not enough friends free right now", 50); return; }
    if ((count == 2 || count == 3) && !g_ga.kind && hang_gang(p, count == 2 ? GX_ROPE : GX_TUG, c, count)) return;
    if (!count && rand() % 3 == 0 && start_tower(rand() % 2 ? TW_HANG : TW_COLUMN)) return;
    if (g_ev.kind) ev_stop();
    static const int kinds[] = { EV_DANCE, EV_CONGA, EV_WAVE, EV_PYRAMID, EV_HUG, EV_CHAT };
    g_ev_cap = count ? count + 1 : 0;
    int k = rand() % 6, ok = 0;
    for (int i = 0; i < 6 && !ok; i++) ok = ev_start(p, kinds[(k + i) % 6]);
    g_ev_cap = 0;
    if (!ok) say(p, L"no room for that here", 45);
}
