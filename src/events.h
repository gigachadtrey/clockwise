/* Things pets do beyond the basics: group events (3 or more friends), solo tricks on windows, and jumping at each
 * other. Included by core.h just before step(). Everything here runs in ST_EVENT, a standing state, so riding a
 * moving window, falling off a closed one, being picked up or knocked over all work as usual. */
enum { ACT_BALANCE = 1, ACT_BOUNCE, ACT_KNOCK, ACT_PATROL, ACT_PEEK, ACT_SLIDE, ACT_DANCE, ACT_STOMP,
       ACT_FLIP, ACT_CARTWHEEL, ACT_HEADSTAND, ACT_PUSHUPS, ACT_SNEEZE, ACT_MOONWALK, ACT_SHIVER, ACT_LAUGH, ACT_SNEAK,
       ACT_PIROUETTE, ACT_VICTORY, ACT_BOW, ACT_KARATE, ACT_ANIM, ACT_SCENE = 99, ACT_GROUP = 100 };
enum { EV_NONE, EV_CHAT, EV_DANCE, EV_CONGA, EV_RACE, EV_HUG, EV_NAP, EV_LEAPFROG, EV_WAVE, EV_PYRAMID, EV_COUNT };
static struct { int kind, t, phase, dir, turn, n, m[WHO_COUNT]; unsigned next; double x; } g_ev;

static const wchar_t *EV_OPEN[] = { L"group meeting!!", L"okay everyone listen", L"so. who ate my snack", L"what's everyone doing later",
    L"best window on this screen?", L"ok hear me out", L"i have news", L"who keeps moving the windows", L"yams or sandwiches?",
    L"did anyone else see that cursor", L"i had the weirdest dream", L"rate my jump, be honest" };
static const wchar_t *EV_REPLY[] = { L"real", L"no way", L"wait what", L"agreed.", L"hard disagree", L"lol", L"tell me more",
    L"that was you", L"not this again", L"...fair", L"ok but why", L"seconded!!", L"i saw nothing", L"the big one, obviously", L"7 out of 10" };
static const wchar_t *EV_DANCE_L[] = { L"\x266a \x266a", L"dance party!!", L"go go go", L"\x266b", L"this is my song" };
static const wchar_t *EV_CONGA_L[] = { L"conga!!", L"follow me!", L"choo choo", L"keep up!" };
static const wchar_t *EV_WIN[] = { L"i win!!", L"too slow!", L"first place baby", L"undefeated" };
static const wchar_t *EV_LOSE[] = { L"rematch.", L"you cheated", L"my legs...", L"i let you win", L"so close!!" };
static const wchar_t *EV_HUG_L[] = { L"GROUP HUG", L"squeeze in!!", L"too warm", L"best day", L"ok this is nice" };
static const wchar_t *KNOCK_L[] = { L"knock knock", L"anyone in there?", L"hellooo, window?", L"let me in" };
static const wchar_t *PEEK_L[] = { L"whoa, high up", L"don't look down", L"what's down there", L"i can see my house" };
static const wchar_t *BALANCE_L[] = { L"tightrope time", L"don't move this window", L"steady...", L"look, no hands" };
static const wchar_t *BOUNCE_L[] = { L"boing!", L"trampoline!", L"higher!!", L"wheee" };
static const wchar_t *SLIDE_L[] = { L"sliiide!", L"watch this", L"no brakes" };
#define ANY_OF(a) a[rand() % (int)(sizeof a / sizeof a[0])]

static int sc_free(Pet *p);
static int g_ev_cap;                              /* a menu request for "with N": no more than this many */
static double ev_speed(Pet *p) { return (32.0 / 24.0) * p->s * 2.3; }
static void act_begin(Pet *p, int act, int ticks)
{
    end_inter(p);
    p->walk_follow = 0; p->walk_to = -1; p->pending = 0; p->edge_pending = 0; p->sit_sleep = 0;
    set_state(p, ST_EVENT, ticks);
    p->act = act; p->act_t = 0; p->act_n = 0;
    p->frame = F_STAND;
}
static int try_job_jump(Pet *p, Window w, int wall);
static void act_end(Pet *p) { p->act = 0; p->angle = 0; p->hop = 0; if (p->st == ST_EVENT) set_state(p, ST_STAND, rnd(30, 80)); }
/* one tick of walking towards x; returns 1 when there */
static int ev_walk(Pet *p, double x, double spd)
{
    double l, r; int el, er; walk_bounds(p, &l, &r, &el, &er);
    x = clampd(x, l, r);
    double d = x - p->px;
    if (fabs(d) <= spd) { p->px = x; p->frame = F_STAND; return 1; }
    p->facing = d < 0 ? -1 : 1;
    p->px += p->facing * spd;
    p->frame = F_WALK0 + (p->act_t / 3) % 6;
    return 0;
}

static void act_nudge_stomp(Pet *p, int step);
static int try_ceiling(Pet *p);
/* a turn about the middle of the body (the drawing rotates about the feet): th radians, feet `up` px off the ground */
static void spin_pose(Pet *p, double th, double up)
{
    double r = stand_height(p) * 0.5;
    p->angle = th; p->px = p->act_x - sin(th) * r; p->hop = -up - r * (1 - cos(th));
}
/* -------------------------------------------------------------- solo tricks, mostly on top of windows */
static int try_act(Pet *p)
{
    if (!on_ground(p) || p->st == ST_SIT || p->rb_on || p->partner >= 0 || p->rope) return 0;
    double l, r; int el, er; walk_bounds(p, &l, &r, &el, &er);
    int room = r - l > 90 * p->s;
    int act;
    if (p->plat && room) { static const int w[] = { ACT_BALANCE, ACT_BOUNCE, ACT_KNOCK, ACT_PATROL, ACT_PEEK, ACT_SLIDE, ACT_DANCE }; act = w[rnd(0, 6)]; }
    else act = rnd(0, 1) ? ACT_DANCE : ACT_BOUNCE;
    if (rnd(0, 99) < 60) {                                      /* a trick that works anywhere */
        static const int t[] = { ACT_FLIP, ACT_SNEEZE, ACT_MOONWALK, ACT_SHIVER, ACT_PIROUETTE, ACT_VICTORY };
        act = rnd(0, 99) < 70 ? ACT_ANIM : t[rnd(0, 5)];
    }
    if (p->plat && !p->plat_bot && rnd(0, 99) < 10) act = ACT_STOMP;
    act_begin(p, act, 600);
    p->act_x = p->px;
    if (act == ACT_ANIM) {
        static const wchar_t *al[AN_COUNT] = { L"bravo!", L"woooo!", L"look, balance", L"cardio time", L"over there!", L"*dabs*", L"check these out", L"hi-ya!",
                                               L"float like a butterfly", L"idk", L"\x266a shredding \x266a", L"hup two", L"biiig stretch", L"disco!" };
        p->act_dir = rnd(0, AN_IDLE - 1);
        if (p->b_life <= 0) say(p, al[p->act_dir], 45);
        return 1;
    }
    if (act == ACT_BALANCE || act == ACT_PATROL || act == ACT_PEEK || act == ACT_SLIDE) {
        p->act_dir = p->px - l < r - p->px ? 1 : -1;                 /* head for the far end */
        if (act == ACT_PEEK) p->act_dir = -p->act_dir;               /* (peeking: the near one) */
    }
    if (act >= ACT_FLIP) {
        static const wchar_t *tl[] = { L"watch this", L"ah... ah...", L"hee hee", L"brr", L"spin!", L"yesss!" };
        int k = act == ACT_FLIP ? 0 : act == ACT_SNEEZE ? 1 : act == ACT_MOONWALK ? 2 : act == ACT_SHIVER ? 3 : act == ACT_PIROUETTE ? 4 : 5;
        if (p->b_life <= 0) say(p, tl[k], 45);
        return 1;
    }
    if (p->b_life <= 0) say(p, act == ACT_STOMP ? L"STOMP!" : act == ACT_BALANCE ? ANY_OF(BALANCE_L) : act == ACT_BOUNCE ? ANY_OF(BOUNCE_L) : act == ACT_KNOCK ? ANY_OF(KNOCK_L) :
                              act == ACT_DANCE ? ANY_OF(EV_DANCE_L) : act == ACT_SLIDE ? ANY_OF(SLIDE_L) : pick(CHARS[p->who].window), 55);
    return 1;
}
static void solo_frame(Pet *p)
{
    double l, r; int el, er; walk_bounds(p, &l, &r, &el, &er);
    double end = p->act_dir > 0 ? r : l;
    int t = p->act_t;
    switch (p->act) {
    case ACT_BALANCE:                                       /* tightrope walk along the title bar, arms out */
        if (ev_walk(p, end, p->s * 0.8)) { say(p, L"ta-da!", 45); act_end(p); return; }
        p->frame = XF_ANIM(AN_BALANCE, (t / 10) % 2);
        break;
    case ACT_BOUNCE: {                                      /* trampolines on the spot, higher every time */
        int k = t / 22; double u = (t % 22) / 22.0;
        if (k >= 5) { p->hop = 0; act_end(p); if (rnd(0, 1)) try_jump(p); return; }
        p->hop = -4 * u * (1 - u) * (14 + 13 * k) * p->s;
        p->frame = u < 0.12 || u > 0.88 ? F_LAND : XF_LEAP;
        break;
    }
    case ACT_KNOCK:                                         /* stamps on the window to see who's in */
        p->frame = XF_ANIM(AN_PUNCH, (t % 16) < 8);
        if (t % 16 < 6 && (t / 16) % 3 != 2) p->hop = -4 * p->s; else p->hop = 0;
        if (t == 62 && p->b_life <= 0) say(p, ANY_OF(KNOCK_L), 50);
        if (t > 120) act_end(p);
        break;
    case ACT_PATROL:                                        /* guards the window: end to end, twice */
        if (ev_walk(p, end, p->s * 1.6)) {
            if (p->act_n >= 3) { say(p, L"all clear.", 45); act_end(p); return; }
            if (p->b_life <= 0) say(p, pick(CHARS[p->who].window), 45);
            p->act_n++; p->act_dir = -p->act_dir;
        }
        break;
    case ACT_PEEK:                                          /* goes to the edge and leans out over it */
        if (p->act_n == 0) { if (ev_walk(p, end, p->s * 1.4)) p->act_n = 1; return; }
        p->facing = p->act_dir;
        p->act_n++;
        p->frame = XF_ANIM(AN_POINT, (p->act_n / 12) % 2);
        if (p->act_n == 30 && p->b_life <= 0) say(p, ANY_OF(PEEK_L), 55);
        if (p->act_n > 75) act_end(p);
        break;
    case ACT_SLIDE:                                         /* to one end, then a run-up, a slide, and off the other */
        if (p->act_n == 0) { if (ev_walk(p, p->act_dir > 0 ? l : r, p->s * 1.8)) { p->act_n = 1; p->facing = p->act_dir; } return; }
        p->act_n++;
        if (p->act_n < 12) { p->frame = F_LAND; return; }
        p->facing = p->act_dir;
        p->px += p->act_dir * p->s * 6.0;
        p->frame = p->act_n < 24 ? XF_SPRINT0 + (p->act_n / 2) % 8 : F_LAND;
        if ((p->act_dir > 0 && p->px >= r) || (p->act_dir < 0 && p->px <= l)) {
            p->act = 0; p->angle = 0;
            p->leave_win = p->plat; p->leave_t = 0.5; p->plat = 0; p->rb_on = 0; p->popping = p->jumping = 0;
            p->flight = FLIGHT_ANY; p->tgt_kind = TGT_NONE;
            p->px += p->act_dir * 10 * p->s;
            p->vx = p->act_dir * 5.0 * p->s * TPS; p->vy = -3.0 * p->s * TPS;
            set_state(p, ST_FALL, 0); say(p, L"YAHOO!", 45);
        }
        break;
    case ACT_STOMP: {                                       /* jumps on the window again and again until it shakes */
        int u = t % 24, k = t / 24;
        if (k >= 6 || !p->plat) { p->hop = 0; act_end(p); return; }
        double v = u < 16 ? u / 16.0 : 0;
        p->hop = -4 * v * (1 - v) * 46 * p->s;
        p->frame = u < 16 ? XF_LEAP : F_LAND;
        if (u >= 16 && u < 24) act_nudge_stomp(p, u - 16);
        break;
    }
    case ACT_FLIP: {
        double u = clampd((t - 8) / 26.0, 0, 1);
        spin_pose(p, -p->facing * 2 * M_PI * u, 4 * u * (1 - u) * 90 * p->s);
        p->frame = t < 8 || u >= 1 ? F_LAND : F_SIT;
        if (t > 46) act_end(p);
        break;
    }
    case ACT_SNEEZE:
        p->frame = t < 30 ? XF_ANIM(AN_SNEEZE, 0) : t < 44 ? XF_ANIM(AN_SNEEZE, 1) : F_STAND;
        p->hop = t >= 30 && t < 38 ? -7 * p->s : 0;
        if (t == 30) say(p, L"ACHOO!!", 40);
        if (t > 60) act_end(p);
        break;
    case ACT_MOONWALK:
        p->act_x = clampd(p->act_x - p->facing * 1.5 * p->s, l, r);
        p->px = p->act_x; p->frame = F_WALK0 + (t / 4) % 6;
        if (t > 80) act_end(p);
        break;
    case ACT_SHIVER:
        p->px = p->act_x + (t % 4 < 2 ? 1.6 : -1.6) * p->s; p->frame = XF_ANIM(AN_SHIVER, (t / 6) % 2);
        if (t > 70) { p->px = p->act_x; act_end(p); }
        break;
    case ACT_PIROUETTE:
        if (t % 5 == 0) p->facing = -p->facing;
        p->hop = -fabs(sin(t * 0.2)) * 18 * p->s; p->frame = XF_LEAP;
        if (t > 60) act_end(p);
        break;
    case ACT_VICTORY: {
        double u = (t % 20) / 20.0;
        p->hop = -4 * u * (1 - u) * 26 * p->s; p->frame = XF_LEAP;
        if (t >= 80) act_end(p);
        break;
    }
    case ACT_ANIM:
        p->frame = XF_ANIM(p->act_dir, (t / 9) % 2);
        p->hop = p->act_dir == AN_JACKS || p->act_dir == AN_CHEER ? -fabs(sin(t * M_PI / 18)) * 10 * p->s : 0;
        if (t > 100) act_end(p);
        break;
    case ACT_DANCE:
        p->frame = (t / 24) % 2 ? F_WAVE0 + (t / 6) % 2 : (t / 8) % 2 ? XF_LEAP : F_STAND;
        p->hop = -fabs(sin(t * 0.26)) * 11 * p->s;
        if (t % 24 == 0) p->facing = -p->facing;
        if (t > 170) act_end(p);
        break;
    default: act_end(p); break;
    }
}

/* -------------------------------------------------------------- jumping at each other (1 tackle, 2 leapfrog, 3 hug) */
static int try_pounce_at(Pet *p, Pet *o, int kind)
{
    if (!on_ground(p) || p->st == ST_SIT || p->rb_on || p->rope || !on_ground(o) || o->plat != p->plat || o->plat_bot != p->plat_bot || o->rope) return 0;
    double d = o->px - p->px, dir = d < 0 ? -1 : 1, s = p->s, g = GRAV;
    if (fabs(d) < 50 * s || fabs(d) > 620 * s) return 0;
    double l, r; int el, er; walk_bounds(p, &l, &r, &el, &er);
    double tx = o->px + (kind == 2 ? dir * 85 * s : kind == 3 ? -dir * 32 * s : 0);
    tx = clampd(tx, l, r);
    double H = kind == 2 ? stand_height(o) * 1.9 : kind == 3 ? 95 * s : 55 * s;
    double T = 2 * sqrt(2 * H / g);
    p->jvx = (tx - p->px) / T; p->jvy = -sqrt(2 * g * H);
    if (fabs(p->jvx) > 30 * s) return 0;
    end_inter(p);
    p->facing = (int)dir;
    p->flight = FLIGHT_TARGET; p->angvel = 0; p->angle = 0;
    p->tgt_kind = p->plat ? TGT_PLAT : TGT_FLOOR; p->tgt_win = p->plat; p->tgt_bot = p->plat_bot;
    p->hop_soft = 1; p->self_hop = 1;
    set_state(p, ST_CROUCH, 8);
    p->pounce = kind; p->pounce_who = o->who;
    static const wchar_t *yell[3][3] = { { L"INCOMING!", L"tackle!!", L"heads up!" }, { L"leapfrog!", L"over you!", L"stay still!" }, { L"HUG ATTACK", L"catch me!", L"hiii!!" } };
    say(p, yell[kind - 1][rnd(0, 2)], 40);
    return 1;
}
static int try_pounce(Pet *p)
{
    int o = pick_other(p);
    if (o < 0) return 0;
    int r = rnd(0, 99);
    return try_pounce_at(p, &g_pets[o], r < 40 ? 1 : r < 72 ? 2 : 3);
}
static void pounce_landed(Pet *p, int kind)
{
    Pet *o = &g_pets[p->pounce_who];
    if (!o->alive || o->rb_on || !on_ground(o) || o->plat != p->plat) return;
    if (kind == 3 && idle_for_company(o) && fabs(o->px - p->px) < 90 * p->s) { start_hug(p, o); return; }
    if (kind == 2 && idle_for_company(o)) { face(o, p); say(o, pick(CHARS[o->who].stare), 55); set_state(o, ST_SURPRISE, 24); face(p, o); }
}

/* -------------------------------------------------------------- group events: three or more friends together */
static int ev_member(int i) { Pet *p = &g_pets[i]; return p->alive && !p->dead && p->st == ST_EVENT && p->act == ACT_GROUP; }
static void ev_stop(void)
{
    for (int i = 0; i < g_ev.n; i++) if (ev_member(g_ev.m[i])) act_end(&g_pets[g_ev.m[i]]);
    g_ev.kind = EV_NONE;
}
/* start one; near: the pet it was asked from (or NULL). kind 0 = surprise me */
static int ev_start(Pet *near_pet, int kind)
{
    if (g_ev.kind) ev_stop();
    int best[WHO_COUNT], nb = 0;
    for (int a = 0; a < WHO_COUNT; a++) {                  /* the biggest crowd standing on the same surface */
        Pet *q = near_pet ? near_pet : &g_pets[a];
        if (!q->alive) continue;
        int c[WHO_COUNT], n = 0;
        for (int i = 0; i < WHO_COUNT; i++) {
            Pet *p = &g_pets[i];
            if (p->alive && !p->dead && !p->rb_on && !p->rope && !p->pressed && on_ground(p) && p->st != ST_PET && p->plat == q->plat && p->plat_bot == q->plat_bot && p->work_l == q->work_l) c[n++] = i;
        }
        if (n > nb) { nb = n; memcpy(best, c, sizeof(int) * n); }
        if (near_pet) break;
    }
    if (nb < 3) return 0;
    for (int i = 1; i < nb; i++) for (int j = i; j > 0 && g_pets[best[j]].px < g_pets[best[j - 1]].px; j--) { int t = best[j]; best[j] = best[j - 1]; best[j - 1] = t; }
    if (nb > 8) nb = 8;
    Pet *f = &g_pets[best[0]];
    double l, r; int el, er; walk_bounds(f, &l, &r, &el, &er);
    if (!kind) kind = rnd(1, EV_COUNT - 1);
    if (g_ev_cap && nb > g_ev_cap) nb = g_ev_cap;
    if (kind == EV_CONGA && !g_ev_cap && nb > 3) nb = 3;                  /* a short line: the rest jump on one by one */
    double gap = half_w(f) * (kind == EV_HUG ? 1.2 : kind == EV_CONGA ? 2.0 : 2.6);
    if (gap * (nb - 1) > r - l) gap = (r - l) / (nb - 1);
    if (gap < half_w(f) * 0.8) return 0;                   /* window too narrow for a crowd */
    double mid = 0; for (int i = 0; i < nb; i++) mid += g_pets[best[i]].px; mid /= nb;
    double x0 = clampd(mid - gap * (nb - 1) / 2, l, r - gap * (nb - 1));
    if (kind == EV_RACE) x0 = l;
    int cdir = mid < (l + r) / 2 ? 1 : -1;
    if (kind == EV_CONGA) x0 = cdir > 0 ? l : r - gap * (nb - 1);       /* the whole line starts at one end and travels across */
    g_ev.kind = kind; g_ev.t = 0; g_ev.phase = 0; g_ev.turn = 0; g_ev.n = nb; g_ev.x = 0;
    g_ev.dir = mid < (l + r) / 2 ? 1 : -1;
    for (int i = 0; i < nb; i++) {
        Pet *p = &g_pets[best[i]]; g_ev.m[i] = best[i];
        act_begin(p, ACT_GROUP, 1200);
        p->act_x = kind == EV_RACE ? x0 + i * half_w(f) * 0.35 : x0 + i * gap;
    }
    if (kind == EV_CONGA && cdir > 0) for (int i = 0; i < nb / 2; i++) { int t = g_ev.m[i]; g_ev.m[i] = g_ev.m[nb - 1 - i]; g_ev.m[nb - 1 - i] = t; }   /* m[0] = the one in front */
    say(&g_pets[best[rnd(0, nb - 1)]], kind == EV_CHAT ? ANY_OF(EV_OPEN) : kind == EV_DANCE ? L"dance party!!" : kind == EV_CONGA ? L"conga line!!" :
        kind == EV_RACE ? L"race you all!" : kind == EV_HUG ? L"GROUP HUG" : kind == EV_NAP ? L"nap time..." :
        kind == EV_LEAPFROG ? L"leapfrog!!" : kind == EV_PYRAMID ? L"pyramid!!" : L"do the wave!", 60);
    return 1;
}
/* once per behaviour tick */
static void ev_tick(void)
{
    if (!g_ev.kind) {
        if (g_tick >= g_ev.next) {
            if (g_ev.next && !g_gun) ev_start(NULL, 0);
            g_ev.next = g_tick + (unsigned)(rnd(20, 45) * TPS);
        }
        return;
    }
    int n = 0; for (int i = 0; i < g_ev.n; i++) if (ev_member(g_ev.m[i])) g_ev.m[n++] = g_ev.m[i];
    g_ev.n = n;                                             /* anyone picked up or knocked over drops out */
    if (n < 2) { ev_stop(); return; }
    int t = ++g_ev.t;
    if (t > 900) { ev_stop(); return; }
    double mid = 0; for (int i = 0; i < n; i++) mid += g_pets[g_ev.m[i]].px; mid /= n;
    Pet *lead = &g_pets[g_ev.m[0]];
    if (g_ev.phase == 0) {                                  /* gather */
        int there = 0;
        for (int i = 0; i < n; i++) { Pet *p = &g_pets[g_ev.m[i]]; p->act_t++; if (ev_walk(p, p->act_x, ev_speed(p))) { there++; p->facing = p->px < mid ? 1 : -1; } }
        if (there == n || t > 260) { g_ev.phase = 1; g_ev.t = 0; g_ev.x = g_ev.kind == EV_PYRAMID ? mid : 0; }
        return;
    }
    for (int i = 0; i < n; i++) {
        Pet *p = &g_pets[g_ev.m[i]];
        p->act_t++; p->hop = 0; p->angle = 0;
        switch (g_ev.kind) {
        case EV_CHAT: p->facing = p->px < mid ? 1 : -1; p->frame = i == g_ev.turn % n && (t % 58) < 30 ? F_WAVE0 + (t / 6) % 2 : p->blink_t ? F_STAND_BLINK : F_STAND; break;
        case EV_DANCE:
            p->frame = ((t / 30) % 3 == 2) ? F_WAVE0 + (t / 6) % 2 : ((t / 9 + i) % 2) ? XF_LEAP : F_STAND;
            p->hop = -fabs(sin(t * 0.26 + i * 0.9)) * 13 * p->s;
            if (t % 30 == 0) p->facing = i % 2 ? (t / 30 % 2 ? 1 : -1) : (t / 30 % 2 ? -1 : 1);
            break;
        case EV_HUG: p->facing = p->px < mid ? 1 : -1; p->frame = F_PET0 + ((t + i * 3) / 9) % 2; break;
        case EV_NAP: p->frame = t < 60 + i * 25 ? F_SIT : F_SLEEP; break;
        case EV_WAVE: {
            int u = (t - i * 8) % (n * 8 + 30);
            if (u >= 0 && u < 18) { double k = u / 18.0; p->hop = -4 * k * (1 - k) * 30 * p->s; p->frame = XF_LEAP; } else p->frame = F_STAND;
            p->facing = 1;
            break;
        }
        default: break;
        }
    }
    switch (g_ev.kind) {
    case EV_CHAT:
        if (t % 58 == 1) {
            g_ev.turn = t / 58;
            Pet *sp = &g_pets[g_ev.m[g_ev.turn % n]];
            say(sp, g_ev.turn == 0 ? ANY_OF(EV_OPEN) : rnd(0, 1) ? ANY_OF(EV_REPLY) : pick(CHARS[sp->who].idle), 52);
        }
        if (t > 58 * (n + 3)) ev_stop();
        break;
    case EV_DANCE: if (t % 50 == 10) say(&g_pets[g_ev.m[rnd(0, n - 1)]], ANY_OF(EV_DANCE_L), 40); if (t > 260) ev_stop(); break;
    case EV_HUG:   if (t % 40 == 5)  say(&g_pets[g_ev.m[rnd(0, n - 1)]], ANY_OF(EV_HUG_L), 36); if (t > 170) ev_stop(); break;
    case EV_NAP:   if (t % 90 == 80) { Pet *p = &g_pets[g_ev.m[rnd(0, n - 1)]]; say(p, pick(CHARS[p->who].zzz), 50); } if (t > 520) ev_stop(); break;
    case EV_WAVE:  if (t > (n * 8 + 30) * 3) ev_stop(); break;
    case EV_CONGA: {                                        /* one behind the other, all facing the way they're going */
        double l, r; int el, er; walk_bounds(lead, &l, &r, &el, &er);
        double gap = half_w(lead) * 2.0;
        if (t % (int)(TPS / 2) == 0 && n < WHO_COUNT) {      /* every half second, somebody close by hops on the back */
            Pet *tail = &g_pets[g_ev.m[n - 1]]; int best = -1; double bd = 320 * tail->s;
            for (int i = 0; i < WHO_COUNT; i++) { Pet *p = &g_pets[i]; double d = fabs(p->px - tail->px); if (d < bd && p->plat == tail->plat && p->plat_bot == tail->plat_bot && sc_free(p) && !p->uq) { bd = d; best = i; } }
            if (best >= 0) { Pet *p = &g_pets[best]; act_begin(p, ACT_GROUP, 1200); p->act_n = t; g_ev.m[n++] = best; g_ev.n = n; g_ev.x = t; say(p, ANY_OF(EV_CONGA_L), 30); }
        }
        lead->px = clampd(lead->px + g_ev.dir * ev_speed(lead) * 0.45, l, r);
        for (int i = 0; i < n; i++) {
            Pet *p = &g_pets[g_ev.m[i]];
            double u = p->act_n ? (t - p->act_n) / 16.0 : 1;
            if (i) p->px += clampd(clampd(lead->px - g_ev.dir * gap * i, l, r) - p->px, -ev_speed(p) * (u < 1 ? 4 : 1.5), ev_speed(p) * (u < 1 ? 4 : 1.5));
            p->facing = g_ev.dir;
            int step = (t / 4) % 8;                        /* step, step, step, KICK (and again, other leg) */
            p->frame = XF_CONGA0 + step;
            p->hop = step % 4 == 3 ? -7 * p->s : -(step % 2) * 2 * p->s;
            if (u >= 0 && u < 1) { p->hop = -sin(u * M_PI) * 55 * p->s; p->frame = XF_LEAP; }      /* the jump in */
            p->angle = 0;
        }
        if (t % 60 == 20) say(&g_pets[g_ev.m[rnd(0, n - 1)]], ANY_OF(EV_CONGA_L), 36);
        if (t > 40 && t - g_ev.x > 2 * TPS && (g_ev.dir > 0 ? lead->px >= r - 2 : lead->px <= l + 2)) ev_stop();
        break;
    }
    case EV_PYRAMID: {                                      /* climb on each other: rows of n, n-1, ... */
        int base = n >= 6 ? 3 : 2, i = 0;
        double h = stand_height(lead) * 0.62, w = half_w(lead) * 2.0;
        for (int row = 0; i < n; row++) {
            int in_row = base - row > 0 ? base - row : 1;
            for (int k = 0; k < in_row && i < n; k++, i++) {
                Pet *p = &g_pets[g_ev.m[i]];
                double x = g_ev.x + (k - (in_row - 1) / 2.0) * w;
                double u = clampd((t - i * 14) / 22.0, 0, 1);
                p->px += (x - p->px) * (u >= 1 ? 1 : u * 0.3);
                p->hop = -u * row * h - 4 * u * (1 - u) * h * (row ? 1 : 0);
                p->frame = u < 1 && u > 0 ? XF_LEAP : row && t > n * 14 + 40 ? F_WAVE0 + (t / 8) % 2 : F_STAND;
            }
        }
        if (t == n * 14 + 40) say(&g_pets[g_ev.m[n - 1]], L"top of the world!!", 60);
        if (t > n * 14 + 150) { for (int k = 0; k < n; k++) g_pets[g_ev.m[k]].hop = 0; ev_stop(); }
        break;
    }
    case EV_RACE:
        if (t == 5) say(lead, L"3...", 22); else if (t == 29) say(lead, L"2...", 22); else if (t == 53) say(lead, L"1...", 22); else if (t == 77) say(lead, L"GO!!", 22);
        for (int i = 0; i < n; i++) {
            Pet *p = &g_pets[g_ev.m[i]];
            if (t < 77) { p->facing = 1; p->frame = t > 60 ? F_LAND : F_STAND; continue; }
            if (p->act_n == 0 || t % 14 == 0) p->act_n = rnd(75, 135);          /* bursts of speed */
            double l, r; int el, er; walk_bounds(p, &l, &r, &el, &er);
            double finish = l + (r - l < 900 * p->s ? r - l : 900 * p->s);
            if (ev_walk(p, finish, ev_speed(p) * p->act_n / 100.0)) {
                if (!g_ev.x) {
                    g_ev.x = t; say(p, ANY_OF(EV_WIN), 70);
                }
                p->frame = F_WAVE0 + (t / 6) % 2;
            } else { p->frame = XF_SPRINT0 + (t / 2) % 8; p->hop = -((t / 2) % 4 == 1) * 5 * p->s; }
        }
        if (g_ev.x && t > g_ev.x + 75) { Pet *p = &g_pets[g_ev.m[rnd(0, n - 1)]]; if (p->b_life <= 0) say(p, ANY_OF(EV_LOSE), 60); ev_stop(); }
        break;
    case EV_LEAPFROG: {                                     /* the one at the back hops over the whole line */
        int turn = g_ev.phase - 1;
        if (turn >= n * 2 || n < 2) { ev_stop(); break; }
        int back = 0, front = 0;
        for (int i = 1; i < n; i++) {
            if (g_pets[g_ev.m[i]].px * g_ev.dir < g_pets[g_ev.m[back]].px * g_ev.dir) back = i;
            if (g_pets[g_ev.m[i]].px * g_ev.dir > g_pets[g_ev.m[front]].px * g_ev.dir) front = i;
        }
        for (int i = 0; i < n; i++) { g_pets[g_ev.m[i]].frame = F_STAND; g_pets[g_ev.m[i]].facing = g_ev.dir; }
        Pet *j = &g_pets[g_ev.turn % WHO_COUNT];
        if (t == 1) {
            double l, r; int el, er; walk_bounds(lead, &l, &r, &el, &er);
            j = &g_pets[g_ev.m[back]];
            double to = g_pets[g_ev.m[front]].px + g_ev.dir * half_w(j) * 1.5;
            if (to < l || to > r) { g_ev.dir = -g_ev.dir; g_ev.t = 0; if (++lead->act_n > 3) ev_stop(); break; }
            g_ev.turn = j->who; j->act_x = j->px; g_ev.x = to;
            if (rnd(0, 2) == 0) say(j, pick(CHARS[j->who].hop), 30);
        }
        double u = clampd(t / 26.0, 0, 1);
        j->px = j->act_x + (g_ev.x - j->act_x) * u;
        j->hop = -4 * u * (1 - u) * stand_height(j) * 1.45;
        j->frame = u < 1 ? XF_LEAP : F_LAND;
        if (t >= 34) { g_ev.phase++; g_ev.t = 0; }
        break;
    }
    }
}
#include "winplay.h"
