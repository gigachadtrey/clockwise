/*
 * core.h -- everything the pets DO, with no platform code in it:
 *   behaviour (walking, sitting, hopping between windows, hanging from them, sitting on ledges),
 *   real rigid-body physics (physics.h) with a jointed ragdoll, pet <-> pet collisions,
 *   talking to each other, accessories, gun mode with blood.
 * Most of the behaviour and all of the physics glue come from Trey's Linux port (main_linux.c).
 *
 * The platform file defines `Window`, includes this, then implements the plat_* functions declared below:
 *   win_main.c         -- Windows (layered windows, tray icon, menus)
 *   tests/test_core.c  -- headless test: a fake desktop rendered to a video
 */
#pragma once
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <wchar.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include "frames.h"
#include "pixels.h"
#include "puff.h"
#include "physics.h"
#include "sprites.h"
#include "lines.h"
#include "evil_data.h"     /* the Evil Gotham hat: tools/evil_render.m */
#define IDM_EVIL 900
#define FX_BEAMS 2
#define FX_IDS (FX_BEAMS + 12)
#define ROPE_IDS (WHO_COUNT + FX_IDS)   /* overlay slots: ropes, then laser beams, then dust */
static void plat_evil_sound(int which);        /* 0 the voice line, 1 the laser */
#include "wear.h"
#include "gore.h"

#define TICK_MS 30                 /* behaviour tick (walking, idling, timers) */
#define TPS     (1000.0 / TICK_MS) /* behaviour ticks per second */
static double g_dt = 1.0 / 60.0;     /* simulated seconds per frame (slow motion shrinks it) */
#define FRAME_DT g_dt              /* physics + drawing run at a fixed 60 Hz, independent of X events */
#define FRAME_REAL (1.0 / 60.0)    /* real seconds per frame */
#define SRC_W   (CW_GRID_W * CW_SS)
#define SRC_H   (CW_GRID_H * CW_SS)
#include "maxi_data.h"     /* Maxi: tools/maxi_render.m */
#include "aaden_data.h"    /* Aaden: tools/aaden_render.m */
#include "playerz_data.h"  /* Playerz: tools/playerz_render.m */
#include "dew_data.h"      /* Dew: tools/dew_render.m */
#include "kai_data.h"       /* Kai: drawn by tools/kai_render.m */
#include "rock_data.h"      /* Rock: drawn by tools/rock_render.m */
#include "pierre_data.h"    /* Pierre: drawn by tools/pierre_render.m */
#include "circuit_data.h"   /* Circuit: drawn by tools/circuit_render.m */
#include "trey_data.h"       /* Trey: drawn by tools/trey_render.m */
/* Physics is in pixels and seconds. g is a fixed screen-space acceleration (independent of the
   pet's size, like real gravity): ~1450 px/s^2, so he falls the height of the screen in ~1.4 s. */
#define G_PS    1450.0
#define GRAV    (G_PS * (g_gscale > 0.17 ? g_gscale : 0.17) / (TPS * TPS))   /* the same g in px/tick^2 for the hop planner */
#define HARD_LANDING 1150.0            /* px/s: faster than this and he crumples instead of landing softly */
/* A throw may only land on ONE window top chosen at release (see choose_throw_target).
   Set to 0 and every window top he flies over catches him, like real collision would. */
#define ONE_PLATFORM_PER_THROW 0
/* While thrown / crumpled, torso, head, arms and legs are separate jointed rigid bodies (set 0 for the
   old single-body tumble). */
#ifndef RAGDOLL_LIMBS
#define RAGDOLL_LIMBS 1
#endif

enum { IDM_SAY = 100, IDM_WAVE, IDM_SIT, IDM_FOLLOW, IDM_HEAD, IDM_TINY, IDM_MEDIUM, IDM_BIG,
       IDM_BYE_ONE, IDM_BYE_ALL, IDM_JUMP, IDM_HANG, IDM_EDGE, IDM_ACC_CLEAR, IDM_CUSTOM_LOAD, IDM_CUSTOM_DEL,
       IDM_GUN, IDM_GUNSND, IDM_CLEAN, IDM_REVIVE, IDM_PATCH, IDM_REVIVE_ALL, IDM_CGRAB,
       IDM_BRING = 200, IDM_SET = 300, IDM_ACT = 400, IDM_ACC = 500, IDM_CSLOT = 600, IDM_CSIZE = 610, IDM_WEAPON = 620, IDM_BYE_OTHERS = 701, IDM_MAKE_DEFAULT = 702,
       IDM_WITH = 950 /* + who */, IDM_WITH_N = 990 /* + 2,3,4, or 0 for a lot */ };     /* (700 is the front ends' "bring all") */
#define IDM_ROPE 850            /* + who: tie / untie that friend to the cursor */
#define IDM_ROPE_CLEAR 880
#define IDM_ROPE_LEN 890          /* + 0..4: rope length */
#define ROPE_LENS 5
#define IDM_CLIMB_UP 842
#define IDM_GROUP 901        /* start a group event */
#define IDM_TRICK 902
#define IDM_BRIDGE 903
#define IDM_SHAKE 904
#define IDM_PULL 905
#define IDM_STRETCH 906
#define IDM_BOTTOM 907
#define IDM_WINMOVE 908
#define IDM_GH 909
#define IDM_GHYES 910
#define IDM_GHNO 911
#define IDM_BOOST 912
#define IDM_CEIL 913
#define CEIL_WIN ((Window)(uintptr_t)0x7ffffff1)     /* the top edge of the screen, as a thing to hang from */
#define IDM_CLIMB_DOWN 843
enum { ST_STAND, ST_WALK, ST_SIT, ST_FALL, ST_LAND, ST_DRAG, ST_WAVE, ST_SURPRISE, ST_PET,
       ST_CROUCH, ST_BYE, ST_RAGDOLL, ST_GETUP, ST_WHANG, ST_EDGE, ST_TALK, ST_HUG, ST_CHASE, ST_FLEE, ST_CARRY, ST_EVENT, ST_BRIDGE };
/* extra poses built at run time from the ragdoll part layers (so every character gets them): arms up, and a run
   with one arm raised. They keep the head and torso of the standing pose, so head / joint tables are the standing ones. */
enum { AN_CLAP, AN_CHEER, AN_BALANCE, AN_JACKS, AN_POINT, AN_DAB, AN_FLEX, AN_KICK, AN_PUNCH, AN_SHRUG, AN_GUITAR, AN_MARCH, AN_STRETCH, AN_DISCO, AN_SNEEZE, AN_SHIVER, AN_PULL, AN_SWING, AN_HOLD, AN_SIP, AN_BROOM, AN_COUNT };
#define AN_IDLE AN_SNEEZE            /* the ones before this are also done just for fun */
#define XF_COUNT (23 + AN_COUNT * 2)
#define NF (F_COUNT + XF_COUNT)
enum { XF_LEAP = F_COUNT, XF_RUN0, XF_CONGA0 = XF_RUN0 + 6, XF_SPRINT0 = XF_CONGA0 + 8, XF_ANIM0 = XF_SPRINT0 + 8 };
#define XF_ANIM(a, f) (XF_ANIM0 + (a) * 2 + (f))
#define TBL(fr) ((fr) >= F_COUNT ? F_STAND : (fr))
enum { IT_NONE, IT_TALK, IT_HUG, IT_TAG, IT_COMFORT, IT_WAVE, IT_MOURN };
enum { SLOT_HEAD, SLOT_FACE, SLOT_NECK, SLOT_COUNT };
#define HP_MAX 4.0f
enum { FLIGHT_ANY, FLIGHT_TARGET };
enum { TGT_NONE, TGT_FLOOR, TGT_PLAT, TGT_HANG, TGT_WALL };

static const double SIZE_TINY = 0.72, SIZE_MEDIUM = 1.0, SIZE_BIG = 1.4;
/* ------------------------------------------------------------------ who says what (lines.h) */
static const CharDef CHARS[WHO_COUNT] = {
    { L"Clockwise", SET_CLOCK, CHAR_LINES(CW) },
    { L"Counterclockwise", SET_CCW, CHAR_LINES(CC) },
    { L"Mina", SET_MINA, CHAR_LINES(MI) },
    { L"Yottsu", SET_YOTTSU, CHAR_LINES(YO) },
    { L"Brandon", SET_BRANDON, CHAR_LINES(BR) },
    { L"Gabrielle", SET_GABRIELLE, CHAR_LINES(GA) },
    { L"Cici", SET_CICI, CHAR_LINES(CI) },
    { L"Elia", SET_ELIA, CHAR_LINES(EL) },
    { L"No Name", SET_NONAME, CHAR_LINES(NN) },
    { L"Trey", SET_TREY, CHAR_LINES(TR) },
    { L"Circuit", SET_CIRCUIT, CHAR_LINES(CT) },
    { L"Pierre", SET_PIERRE, CHAR_LINES(PE) },
    { L"Rock", SET_ROCK, CHAR_LINES(RK) },
    { L"Kai", SET_KAI, CHAR_LINES(KA) },
    { L"Playerz", SET_PLAYERZ, CHAR_LINES(PZ) },
    { L"Dew", SET_DEW, CHAR_LINES(DW) },
    { L"Maxi", SET_MAXI, CHAR_LINES(MX) },
    { L"Aaden", SET_AADEN, CHAR_LINES(AD) },
};
static const wchar_t *EVIL_LINES[WHO_COUNT] = {
    L"i'm j,ust a ch,ill g,uy wh,o c,an im,prove y,our ch,ess g,ame.",
    L"im just a chill guy who can improve ur chess game lol",
    L"...i'm just a chill guy who can improve your chess game.",
    L"im just a chill guy who can improve your chess game!! hehe",
    L"...im just a chill guy. i can improve your chess game.",
    L"hmph. i'm just a chill guy who can improve your chess game.",
    L"i'm just a chill guy who can improve your chess game :3",
    L"hehe~ i'm just a chill guy who can improve your chess game~",
    L"huh? im just a chill guy... who can improve your chess game",
    L"bro im just a chill guy who can improve your chess game",
    L"bro im just a chill guy who can improve your chess game lowkey",
    L"bonjour... im just a chill guy who can improve your chess game...",
    L"I'm just a chill guy who can improve your chess game! In RockOS!",
    L"Well, I'm just a chill guy who can improve your chess game. よろしく！",
    L"Im just a chill guy who can improve your chess game. See",
    L"im just a chill guy who can improve your chess game, dumbass",
    L"Hallå! I'm just a chill guy who can improve your Schack game.",
    L"guys im just a chill guy who can improve your chess game, get jumpline on itch.io" };
static int rnd(int a, int b) { return a + rand() % (b - a + 1); }
static const wchar_t *pick(Lines l) { return l.v[rand() % l.n]; }

/* ------------------------------------------------------------------ types */
#define ROPE_N 14
typedef struct { Window win; int x0, x1, y, wl, wt, bot; } Plat;   /* bot: the window's bottom edge (y = wt = that edge) */
static int g_winmove = 1;                  /* friends may move / resize real windows */
static Window g_quiet_win, g_want_hang; static unsigned g_quiet_until;
#define LIVE_N 12
static int work_l, work_t, work_r = 1920, work_b = 1040;     /* default work area (the platform keeps it current) */
static struct { Window w; unsigned frame; int ok, wl, wt, pwl, pwt, h, ph; } g_live[LIVE_N];   /* per-frame live window geometry */
#define MAX_PLATS 400
#define MAX_OCC 300
static Plat g_plats[MAX_PLATS]; static int g_nplats;
static struct { int x0, y0, x1, y1; } g_occ[MAX_OCC]; static int g_nocc;
/* which EDGES of each window are really visible (not covered by a window above it): bottom (kind 0, x range at y),
   left wall (1) / right wall (2) (y range at x). Used for hanging and wall-climbing. */
typedef struct { Window win; int kind, a, b, c; } HSeg;
static HSeg g_hseg[192]; static int g_nhseg;
static struct { Window win; int nocc; } g_winfo[64]; static int g_nwinfo;
/* free parts of [lo,hi] along one axis at a fixed other coordinate, given the first nocc occluders */
static int cut_free(int lo, int hi, int fixed, int axis, int nocc, int seg[][2], int maxn)
{
    int ns = 1; seg[0][0] = lo; seg[0][1] = hi;
    for (int i = 0; i < nocc && ns > 0; i++) {
        int f0 = axis ? g_occ[i].x0 : g_occ[i].y0, f1 = axis ? g_occ[i].x1 : g_occ[i].y1;
        int o0 = axis ? g_occ[i].y0 : g_occ[i].x0, o1 = axis ? g_occ[i].y1 : g_occ[i].x1;
        if (!(f0 <= fixed && fixed < f1)) continue;
        int nseg[32][2], nn = 0;
        for (int k = 0; k < ns; k++) {
            int a = seg[k][0], b = seg[k][1];
            if (o1 <= a || o0 >= b) { if (nn < 32) { nseg[nn][0] = a; nseg[nn][1] = b; nn++; } continue; }
            if (o0 > a && nn < 32) { nseg[nn][0] = a; nseg[nn][1] = o0; nn++; }
            if (o1 < b && nn < 32) { nseg[nn][0] = o1; nseg[nn][1] = b; nn++; }
        }
        if (nn > maxn) nn = maxn;
        memcpy(seg, nseg, sizeof(int) * 2 * nn); ns = nn;
    }
    return ns;
}
static void add_hsegs(Window w, int x0, int yt, int x1, int yb, int nocc)
{
    int seg[32][2], ns;
    if (g_nwinfo < 64) { g_winfo[g_nwinfo].win = w; g_winfo[g_nwinfo].nocc = nocc; g_nwinfo++; }
    ns = cut_free(x0, x1, yb - 2, 0, nocc, seg, 32);
    for (int k = 0; k < ns && g_nhseg < 192; k++) if (seg[k][1] - seg[k][0] >= 60) { HSeg *h = &g_hseg[g_nhseg++]; h->win = w; h->kind = 0; h->a = seg[k][0]; h->b = seg[k][1]; h->c = yb; }
    for (int side = 1; side <= 2; side++) {
        int xw = side == 1 ? x0 + 2 : x1 - 2;
        ns = cut_free(yt + 4, yb - 4, xw, 1, nocc, seg, 32);
        for (int k = 0; k < ns && g_nhseg < 192; k++) if (seg[k][1] - seg[k][0] >= 50) { HSeg *h = &g_hseg[g_nhseg++]; h->win = w; h->kind = side; h->a = seg[k][0]; h->b = seg[k][1]; h->c = side == 1 ? x0 : x1; }
    }
}
/* the visible edge segment of window w of that kind that contains v (x for bottom, y for walls), or NULL */
static HSeg *hseg_at(Window w, int kind, double v, double tol)
{
    if (w == CEIL_WIN) { static HSeg c; c.win = w; c.kind = 0; c.a = work_l; c.b = work_r; c.c = work_t; return kind == 0 ? &c : NULL; }
    for (int i = 0; i < g_nhseg; i++) if (g_hseg[i].win == w && g_hseg[i].kind == kind && v >= g_hseg[i].a - tol && v <= g_hseg[i].b + tol) return &g_hseg[i];
    return NULL;
}
/* is the point hidden behind a window that is above w? */
static int covered_by_above(Window w, double x, double y)
{
    for (int k = 0; k < g_nwinfo; k++) if (g_winfo[k].win == w) {
        for (int i = 0; i < g_winfo[k].nocc; i++) if (x >= g_occ[i].x0 && x < g_occ[i].x1 && y >= g_occ[i].y0 && y < g_occ[i].y1) return 1;
        return 0;
    }
    return 1;                                                      /* not a visible window at all */
}
static unsigned g_tick;

typedef struct { double lo, hi; } Rng;
#define HIST_N 8
#define UQ_BITS 14
typedef struct { float x, y, vx, vy; unsigned char kind, age; } UqBit;
typedef struct Pet {
    int alive, who, set;
    Window wnd, bub;
    uint32_t *frm[2][NF]; int fw, fh; double xhand[2][XF_COUNT][2];   /* xhand: the raised hand, sprite px */
    RBody shp[2][NF];                           /* whole-body collision shapes (outline points, COM, inertia) */
    double low[2][NF];                          /* lowest opaque edge of each frame, relative to the feet anchor */
    double s;
    int work_l, work_t, work_r, work_b;
    int st, st_t, st_dur;
    double pt;                               /* seconds spent in this state (physics clock) */
    double px, py, vx, vy, hop;              /* px,py = feet-centre anchor; v in px/s while airborne */
    double angle, angvel;                    /* draw rotation theta (rad, = -phi) and its rate */
    int facing, frame, shown_frame, shown_face, shown_angle_q, shown_alpha;
    int alpha, popping, first_landing;
    int sit_sleep, walk_follow, walk_to;
    int blink_t, next_blink, chatter_t, topmost_t;
    int pressed, dragging;
    int down_x, down_y;
    uint32_t *rot_buf; int rot_cap;          /* reusable rotation scratch buffer */
    int rub_dir, rub_rev, rub_idle, rub_x, rub_y; double rub_dist; int pet_say_t;
    Window plat; int plat_x0, plat_x1, plat_wl, plat_wt;   /* standing window (live geometry) */
    int pup, pup_t, pup_phase, web; double wvx, wvy, web_len; Window web_win; double sx[2], sy[2];   /* stunts.h */
    int plat_bot, tgt_bot, tgt_side, job; double tgt_y, from_x, from_y;   /* on a bottom edge / aiming at one; window jobs */
    double gvy;                              /* vertical velocity of the surface he stands on (px/s) */
    double wt_hist[4], wl_hist[4]; int wt_n;  /* last window-top / left-edge positions (velocity from a short baseline) */
    int jumping; double jvx, jvy;
    int flight;                              /* FLIGHT_ANY / FLIGHT_TARGET */
    int tgt_kind; Window tgt_win;            /* chosen landing surface */
    /* rigid-body state (whole body or limbs) */
    uint32_t *lay[6][L_COUNT];                       /* ragdoll part sprites (falling pose, one layer each) */
    uint32_t *lhalo[6][L_COUNT];                     /* per-part halo (same light rim the whole sprite has) */
    RBody part[6][L_COUNT];                          /* part shapes with real masses */
    double jnt[6][LJ_COUNT][2];                       /* neck / shoulders / hips in sprite px */
    int limbs;                                       /* ragdoll uses the jointed parts */
    int bidx[L_COUNT];                               /* layer -> body index (-1 if the character lacks it) */
    int rd_cw, rd_ch;                                /* limb canvas size (hysteresis, avoids resizing the window every frame) */
    int rd_valid, rd_ox, rd_oy;                      /* limb canvas origin: the X window stays put and only its picture changes */
    int lpose;                                       /* limb ragdoll built from the sitting pose (1) or the falling pose (0) */
    int grab_kind, grab_limb, grab_both, weld_on, hang_phase; double hang_t;   /* hang_phase: 1 pulling himself up to the cursor, 2 hanging from it by his arms */ double grab_t, grab_sx, grab_sy, grab_hx, grab_hy;   /* where he was picked up: 0 head, 1 torso, 2 limb */
    Window dec_win[12]; char dec_st[12];             /* thrown: per-window catch decision (1 catches, 2 lets him through) */
    double rg_t, calm_t, still_t, hang_fx, hang_fy;                             /* reassembly progress before getting up; calm timer while held */
    RBody rb[RB_MAXB]; int nrb, rb_on, rb_frame, rb_fi;
    RBJoint rj[RB_MAXJ]; int nrj;
    RBPin pin;
    double rest_t;                           /* how long he has been lying still */
    Window wh_win; int wh_wall; double wh_dx, wh_dy, wh_t, wh_dur, wh_pause, tg_x, tg_y; int wh_dir, wh_climb, edge_pending, hop_soft; /* hanging from a window / sitting on its edge */
    Window leave_win; double leave_t;        /* window he just left: it cannot catch him for a moment */
    int climb_kind, climb_wall; Window climb_win; double climb_x, climb_gy;      /* walking to a wall to climb it (1) / to a window's edge to climb down round it (2) */
    int wh_down;                             /* on a wall: climbing DOWN to hang under the window */
    int rope, rope_slack; double rope_len, rope_base, rope_cx, rope_cy, rope_vx, rope_vy; int rope_init;                          /* tied to the cursor by a rope */
    double rope_x[ROPE_N], rope_y[ROPE_N], rope_ox[ROPE_N], rope_oy[ROPE_N];
    double rd_phi0, rd_ax;                   /* get-up start angle / anchor x */
    /* bubble */
    int b_w, b_h, b_life;
    /* present cache */
    int pv_x, pv_y, pv_w, pv_h, pv_valid, shown_gen;
    void *pdat;                              /* the platform's own data (windows, bitmaps) */
    double dpi_k;                            /* screen scale (Windows: dpi / 96) */
    int mon_l, mon_t, mon_r, mon_b;          /* his whole screen */
    /* talking to each other */
    int partner, pending, lead, tag_left;
    const wchar_t *cv_line[8]; int cv_who[8], cv_n, cv_i, cv_wait;
    int hover_t, stare_cd, ride_cd, knock_cd, was_thrown, talk_anim, run_t, self_hop;
    /* accessories: built-in index per slot (-1 none), optional custom picture */
    int acc[SLOT_COUNT];
    uint32_t *cimg; int cimg_w, cimg_h, cslot, csize, cworn; wchar_t cpath[260];
    RSprite wear[SLOT_COUNT]; int wear_kind[SLOT_COUNT];
    int uq, uq_t, uq_ph, uq_with; double uq_a, uq_b, uq_x, uq_v, uq_len; UqBit bit[UQ_BITS];   /* uniques.h */
    uint32_t *dress; int dress_frame, dress_fi, dress_gen, gen;    /* frame with accessories and wounds drawn on */
    /* gun mode */
    float hp; int dead, dead_rest; Window dead_on; double pool_x, pool_y;
    Wound wounds[MAX_WOUNDS]; int nwounds, bleed_t, bleed_left, wound_tick;
    int flash_t; double flash_x, flash_y;
    int scared_cd, shot_cd;
    /* grabbing the real cursor: cg 1 = hanging from it, 2 = running off with it */
    int cg, cg_ph, cg_mode, cg_rev, cg_lx, cg_ly, cg_dir[2];
    double cg_t, cg_dur, cg_rt, cg_flip;
    int evil;                                /* wearing the Evil Gotham head */
    int act, act_t, act_n, act_dir; double act_x;          /* ST_EVENT: what he is doing (events.h) */
    int pounce, pounce_who, chain;           /* jumping at a friend (1 tackle, 2 leapfrog, 3 hug); window hops left */
} Pet;

static double g_size = 0.72;
static int g_debug;
static Pet g_pets[WHO_COUNT];
static unsigned g_zapq;                                 /* friends touched this frame, to be zapped */
static Pet *evil_wearer(void) { for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive && !g_pets[i].dead && g_pets[i].evil && g_pets[i].st != ST_BYE) return &g_pets[i]; return NULL; }
/* somebody touched / picked up / told this friend something: whoever wears the head zaps them */
static void evil_touch(Pet *p) { if (p->alive && !p->evil && !p->popping && p->st != ST_BYE && evil_wearer()) g_zapq |= 1u << p->who; }
static uint32_t *g_words[SET_COUNT];
const unsigned char *cw_blob(int i, unsigned long *len);   /* a character's compressed pixels: art_blobs.c, or main.c's resources */
static unsigned g_frame;
static int g_gun, g_weapon, g_gun_sound = 1;

static int alive_count(void) { int n = 0; for (int i = 0; i < WHO_COUNT; i++) n += g_pets[i].alive; return n; }
#define CW_PADX 40                              /* extra room round every picture, grid units */
#define CW_PADT 14
#define CW_PADB 16
#define CV_W (CW_GRID_W + 2 * CW_PADX)          /* the canvas pets are drawn on */
#define CV_H (CW_GRID_H + CW_PADT + CW_PADB)
#define CV_GROUND (CW_GROUND_Y + CW_PADT)
static const FrameSet *fs_raw(int set) { return set == SET_TREY ? &TREY_FS : set == SET_CIRCUIT ? &CIRCUIT_FS : set == SET_PIERRE ? &PIERRE_FS : set == SET_ROCK ? &ROCK_FS : set == SET_KAI ? &KAI_FS : set == SET_PLAYERZ ? &PLAYERZ_FS : set == SET_DEW ? &DEW_FS : set == SET_MAXI ? &MAXI_FS : set == SET_AADEN ? &AADEN_FS : &cw_sets[set]; }
static void fs_shift(short *xy) { xy[0] += CW_PADX * 10; xy[1] += CW_PADT * 10; }
static const FrameSet *fs_of(int set)          /* the set with every picture coordinate moved onto the canvas */
{
    static FrameSet *c[SET_COUNT];
    if (!c[set]) {
        FrameSet *f = (FrameSet *)malloc(sizeof *f); *f = *fs_raw(set);
        for (int d = 0; d < 2; d++) for (int i = 0; i < F_COUNT; i++) {
            fs_shift(f->head[d][i]);
            for (int j = 0; j < RD_NJOINT; j++) fs_shift(f->joint[d][i][j]);
        }
        for (int d = 0; d < 6; d++) for (int j = 0; j < LJ_COUNT; j++) fs_shift(f->ljoint[d][j]);
        c[set] = f;
    }
    return c[set];
}
static const FrameSet *FS(Pet *p) { return fs_of(p->set); }
static double wrap_pi(double a) { while (a > M_PI) a -= 2 * M_PI; while (a < -M_PI) a += 2 * M_PI; return a; }

/* ------------------------------------------------------------------ provided by the platform */
static int  win_rect(Window w, int *x0, int *yt, int *x1, int *yb);    /* visible frame of a window; 0 = gone/hidden */
static int hang_rect(Window w, int *x0, int *yt, int *x1, int *yb);    /* the same, plus CEIL_WIN */
static void pointer_pos(int *x, int *y);
enum { PUP_NONE, PUP_STACK, PUP_WARP, PUP_SPIDER, PUP_SWING, PUP_BOUNCE, PUP_FLY, PUP_CARRIED, PUP_HOP, PUP_CLING, PUP_TOWER, PUP_HELI, PUP_HEAVE };   /* what a puppet (ST_BRIDGE) is doing: stunts.h */
#ifdef CW_CURSOR_GRAB
static void cursor_warp(int x, int y);                                  /* move the real mouse pointer */
static int  mouse_buttons(void);                                        /* nonzero while a mouse button is held */
static int g_cg_force;                                                  /* test: 1 always swing, 2 always carry */
static int g_cgrab = 1;                                                 /* pets may jump on the cursor */
static unsigned g_cg_next;                                              /* behaviour tick before which no one tries again */
static int try_cgrab(Pet *p);
static int cursor_taken(void);
static void cg_frame(Pet *p);
static void cg_swing(Pet *p);
#endif
static void plat_present(Pet *p, const uint32_t *bits, int W, int H, int x, int y, int alpha);   /* premultiplied BGRA */
static void plat_move(Pet *p, int x, int y);                            /* same picture, new place */
static void plat_say(Pet *p, const wchar_t *text, int ticks);           /* show a speech bubble */
static void plat_bubble_place(Pet *p);
static void plat_bubble_hide(Pet *p);
static void plat_pet_create(Pet *p);
static void plat_pet_destroy(Pet *p);
static void plat_pet_monitor(Pet *p);                                   /* p->work_* and p->dpi_k for his screen */
static Blood *plat_blood(Pet *p, float *ox, float *oy);                 /* blood layer of his screen (NULL = none) */
static void plat_blood_release(Pet *p);                                 /* his pool stops growing */
static void plat_shot_sound(int weapon);
static void laser_beams(Pet *w, Pet *v);        /* Evil Gotham's two eye beams and the laser sound, from w to v (does not hurt v) */
static uint32_t *plat_load_image(const wchar_t *path, int *w, int *h);  /* premultiplied BGRA, or NULL */
static int  ini_get(const wchar_t *sec, const wchar_t *key, int def);
static void ini_put(const wchar_t *sec, const wchar_t *key, int v);
static void ini_gets(const wchar_t *sec, const wchar_t *key, wchar_t *out, int cap);
static void ini_puts(const wchar_t *sec, const wchar_t *key, const wchar_t *v);
static void plat_quit(void);
static void plat_win_nudge(Window w, int dx, int dy, int dw, int dh);   /* move / resize another app's window */

static void say(Pet *p, const wchar_t *text, int ticks)
{
    if (!p->alive || p->dead || !text || !text[0]) return;
    plat_say(p, text, ticks);
}
static void bubble_tick(Pet *p) { if (p->b_life > 0 && --p->b_life == 0) plat_bubble_hide(p); }

/* ------------------------------------------------------------------ accessories and wounds */
static double cw_scale(Pet *p) { (void)p; return 1.0; }
static void acc_rebuild(Pet *p)
{
    const FrameSet *fs = FS(p);
    double r_px = fs->acc_r10 * 0.1 * p->s * cw_scale(p);
    for (int k = 0; k < SLOT_COUNT; k++) {
        RSprite *w = &p->wear[k];
        free(w->px); memset(w, 0, sizeof(*w));
        p->wear_kind[k] = -1;
        if (p->evil && k != SLOT_NECK) {
            if (k == SLOT_HEAD) {                          /* a whole head over his own, centred on it */
                double kk = r_px * 2.6 / EVIL_W; int dw = (int)(EVIL_W * kk + 0.5), dh = (int)(EVIL_H * kk + 0.5);
                if (dw < 1) dw = 1;
                if (dh < 1) dh = 1;
                Taps *tx = (Taps *)malloc(sizeof(Taps) * dw), *ty = (Taps *)malloc(sizeof(Taps) * dh);
                make_taps(EVIL_W, dw, tx); make_taps(EVIL_H, dh, ty);
                w->px = scale_img((uint32_t *)EVIL_PX, EVIL_W, EVIL_H, dw, dh, tx, ty);
                free(tx); free(ty);
                w->w = dw; w->h = dh; w->ax = dw * 0.5f; w->ay = dh * 0.47f; p->wear_kind[k] = 9;
                wear_set_axis(w);
            }
        } else if (p->cworn && p->cslot == k && p->cimg) {
            static const double sz[3] = { 1.7, 2.5, 3.5 };
            double target_w = r_px * sz[p->csize < 0 || p->csize > 2 ? 1 : p->csize];
            double kk = target_w / p->cimg_w;
            int dw = (int)(p->cimg_w * kk + 0.5), dh = (int)(p->cimg_h * kk + 0.5);
            if (dw < 1) dw = 1;
            if (dh < 1) dh = 1;
            Taps *tx = (Taps *)malloc(sizeof(Taps) * dw), *ty = (Taps *)malloc(sizeof(Taps) * dh);
            make_taps(p->cimg_w, dw, tx); make_taps(p->cimg_h, dh, ty);
            w->px = scale_img(p->cimg, p->cimg_w, p->cimg_h, dw, dh, tx, ty);
            free(tx); free(ty);
            w->w = dw; w->h = dh; w->ax = dw * 0.5f;
            w->ay = k == SLOT_HEAD ? dh * 0.88f : (k == SLOT_FACE ? dh * 0.5f : dh * 0.08f);
            p->wear_kind[k] = k == SLOT_HEAD ? ACC_TOP : (k == SLOT_FACE ? ACC_FACE : ACC_NECK);
        } else if (p->acc[k] >= 0 && p->acc[k] < ACC_COUNT) {
            const AccSprite *a = &cw_acc[p->acc[k]];
            uint32_t *src = (uint32_t *)malloc((size_t)a->w * a->h * 4);
            rle_decode(cw_accw + a->off, src, a->w * a->h);
            double kk = r_px / (ACC_RREF * CW_SS);
            int dw = (int)(a->w * kk + 0.5), dh = (int)(a->h * kk + 0.5);
            if (dw < 1) dw = 1;
            if (dh < 1) dh = 1;
            Taps *tx = (Taps *)malloc(sizeof(Taps) * dw), *ty = (Taps *)malloc(sizeof(Taps) * dh);
            make_taps(a->w, dw, tx); make_taps(a->h, dh, ty);
            w->px = scale_img(src, a->w, a->h, dw, dh, tx, ty);
            free(src); free(tx); free(ty);
            w->w = dw; w->h = dh;
            w->ax = (float)(a->ax10 * 0.1 * dw / a->w); w->ay = (float)(a->ay10 * 0.1 * dh / a->h);
            p->wear_kind[k] = a->kind;
        }
        if (w->px) wear_set_axis(w);
    }
    p->gen++;
}

/* draw what he's wearing (placement in wear.h). H = head centre, up = head's up, N = neck, dn = down the torso */
static void acc_draw(Pet *p, uint32_t *dst, int dw, int dh, int stride, float hx, float hy, float ux, float uy,
                     float nx, float ny, float dnx, float dny, int fi)
{
    const FrameSet *fs = FS(p);
    float k = 0.1f * (float)p->s;
    wear_draw(p->wear, p->wear_kind, SLOT_COUNT, dst, dw, dh, stride, fs->acc_r10 * k, fs->acc_top10 * k, fs->acc_eye10 * k,
              fi ? 1.0f : -1.0f, hx, hy, ux, uy, nx, ny, dnx, dny);
}
static void unit2(float *x, float *y)
{
    float l = sqrtf(*x * *x + *y * *y);
    if (l < 1e-4f) { *x = 0; *y = -1; return; }
    *x /= l; *y /= l;
}
static void acc_save(Pet *p)
{
    const wchar_t *sec = CHARS[p->who].name;
    static const wchar_t *keys[SLOT_COUNT] = { L"head", L"face", L"neck" };
    for (int k = 0; k < SLOT_COUNT; k++)
        ini_puts(sec, keys[k], p->acc[k] >= 0 ? cw_acc[p->acc[k]].name : L"");
    ini_puts(sec, L"custom", p->cimg ? p->cpath : L"");
    ini_put(sec, L"custom_slot", p->cslot);
    ini_put(sec, L"custom_size", p->csize);
    ini_put(sec, L"custom_on", p->cworn);
    ini_put(sec, L"evil", p->evil);
}
static void acc_load(Pet *p)
{
    const wchar_t *sec = CHARS[p->who].name;
    static const wchar_t *keys[SLOT_COUNT] = { L"head", L"face", L"neck" };
    wchar_t b[260];
    for (int k = 0; k < SLOT_COUNT; k++) {
        p->acc[k] = -1;
        ini_gets(sec, keys[k], b, 260);
        for (int i = 0; b[0] && i < ACC_COUNT; i++) if (!wcscmp(b, cw_acc[i].name) && cw_acc[i].slot == k) p->acc[k] = i;
    }
    p->cslot = ini_get(sec, L"custom_slot", SLOT_HEAD); p->csize = ini_get(sec, L"custom_size", 1); p->cworn = ini_get(sec, L"custom_on", 0);
    p->evil = ini_get(sec, L"evil", 0) != 0;
    if (p->cslot < 0 || p->cslot >= SLOT_COUNT) p->cslot = SLOT_HEAD;
    ini_gets(sec, L"custom", p->cpath, 260);
    if (p->cpath[0]) p->cimg = plat_load_image(p->cpath, &p->cimg_w, &p->cimg_h);
    if (!p->cimg) p->cworn = 0;
}

/* frame joints (11, in sprite pixels) of frame fr / facing fi */
static int frame_pts(Pet *p, int fi, int fr, float pts[11][2], float ox, float oy)
{
    const FrameSet *fs = FS(p);
    const short (*j)[2] = fs->joint[fi][TBL(fr)];
    float k = 0.1f * (float)p->s;
    if (fs->rigid) {                                     /* one-piece body: head and feet */
        pts[0][0] = j[J_H][0] * k - ox; pts[0][1] = j[J_H][1] * k - oy;
        pts[1][0] = (j[J_AF][0] + j[J_AN][0]) * 0.5f * k - ox; pts[1][1] = (j[J_AF][1] > j[J_AN][1] ? j[J_AF][1] : j[J_AN][1]) * k - oy;
        return 1;
    }
    for (int i = 0; i < 11; i++) { pts[i][0] = j[i][0] * k - ox; pts[i][1] = j[i][1] * k - oy; }
    return 0;
}

static int has_extras(Pet *p) { return p->nwounds || p->wear[0].px || p->wear[1].px || p->wear[2].px; }

static void need_frame(Pet *p, int fi, int i);      /* poses are drawn when first used */
static void uq_draw(Pet *p, uint32_t *buf, int fr);   /* uniques.h: the props of its own action */
/* the frame he shows, with wounds and accessories drawn on (cached until something changes) */
static const uint32_t *dressed(Pet *p, int fi, int fr)
{
    need_frame(p, fi, fr);
    const uint32_t *src = p->frm[fi][fr];
    if ((!has_extras(p) && !p->uq) || !src) return src;
    if (p->dress && p->dress_frame == fr && p->dress_fi == fi && p->dress_gen == p->gen) return p->dress;
    if (!p->dress) p->dress = (uint32_t *)malloc((size_t)p->fw * p->fh * 4);
    memcpy(p->dress, src, (size_t)p->fw * p->fh * 4);
    if (!has_extras(p)) { uq_draw(p, p->dress, fr); p->dress_frame = fr; p->dress_fi = fi; p->dress_gen = p->gen; return p->dress; }
    float pts[11][2];
    int rigid = frame_pts(p, fi, fr, pts, 0, 0), clip[4] = { 0, 0, p->fw, p->fh };
    for (int i = 0; i < p->nwounds; i++) {
        float x, y;
        wound_xy(&p->wounds[i], (const float(*)[2])pts, rigid, fi, (float)p->s, &x, &y);
        wound_draw(p->dress, p->fw, clip, &p->wounds[i], x, y, (float)p->s);
    }
    const short (*j)[2] = FS(p)->joint[fi][TBL(fr)];
    float k = 0.1f * (float)p->s;
    float hx = j[J_H][0] * k, hy = j[J_H][1] * k, nx = j[J_N][0] * k, ny = j[J_N][1] * k;
    float ux = hx - nx, uy = hy - ny, dnx = j[J_P][0] * k - nx, dny = j[J_P][1] * k - ny;
    unit2(&ux, &uy); unit2(&dnx, &dny);
    acc_draw(p, p->dress, p->fw, p->fh, p->fw, hx, hy, ux, uy, nx, ny, dnx, dny, fi);
    if (p->uq) uq_draw(p, p->dress, fr);
    p->dress_frame = fr; p->dress_fi = fi; p->dress_gen = p->gen;
    return p->dress;
}

/* ------------------------------------------------------------------ frames */
static const uint32_t *set_words(int set)
{
    if (!g_words[set]) {
        static const int own[] = { SET_TREY, SET_CIRCUIT, SET_PIERRE, SET_ROCK, SET_KAI, SET_PLAYERZ, SET_DEW, SET_MAXI, SET_AADEN };   /* res/art/*.bin */
        static const unsigned long count[] = { TREY_WORDS, CIRCUIT_WORDS, PIERRE_WORDS, ROCK_WORDS, KAI_WORDS, PLAYERZ_WORDS, DEW_WORDS, MAXI_WORDS, AADEN_WORDS };
        for (int i = 0; i < 9; i++) if (set == own[i]) {
            unsigned long dlen = count[i] * 4, slen = 0;
            const unsigned char *z = cw_blob(i, &slen);
            uint32_t *w = (uint32_t *)malloc(dlen);
            if (!z || puff((unsigned char *)w, &dlen, z, &slen) != 0) { free(w); return NULL; }
            return g_words[set] = w;
        }
        const FrameSet *fs = &cw_sets[set];
        unsigned long dlen = (unsigned long)fs->words * 4, slen = fs->zlen;
        uint32_t *w = (uint32_t *)malloc(dlen);
        if (puff((unsigned char *)w, &dlen, cw_z + fs->zoff, &slen) != 0) { free(w); return NULL; }
        g_words[set] = w;
    }
    return g_words[set];
}

static void build_extra_frames(Pet *p);
#define PSRC_W (CV_W * CW_SS)
#define PSRC_H (CV_H * CW_SS)
static uint32_t *scale_padded(const uint32_t *src, int fw, int fh, Taps *tx, Taps *ty)
{
    uint32_t *big = (uint32_t *)calloc((size_t)PSRC_W * PSRC_H, 4);
    for (int y = 0; y < SRC_H; y++) memcpy(big + (size_t)(y + CW_PADT * CW_SS) * PSRC_W + CW_PADX * CW_SS, src + (size_t)y * SRC_W, (size_t)SRC_W * 4);
    uint32_t *out = scale_img(big, PSRC_W, PSRC_H, fw, fh, tx, ty);
    free(big);
    return out;
}
static void rescale(Pet *p)
{
    p->s = g_size * (p->dpi_k > 0 ? p->dpi_k : 1.0);
    int fw = (int)lround(CV_W * p->s), fh = (int)lround(CV_H * p->s);
    if (fw < 8) fw = 8; if (fh < 8) fh = 8;
    const uint32_t *words = set_words(p->set);
    uint32_t *src = (uint32_t *)malloc((size_t)SRC_W * SRC_H * 4);
    Taps *tx = (Taps *)malloc(sizeof(Taps) * fw), *ty = (Taps *)malloc(sizeof(Taps) * fh);
    make_taps(PSRC_W, fw, tx); make_taps(PSRC_H, fh, ty);
    for (int f = 0; f < 2; f++)
        for (int i = 0; i < F_COUNT; i++) {
            free(p->frm[f][i]);
            if (words) {
                rle_decode(words + FS(p)->off[f][i], src, SRC_W * SRC_H);
                p->frm[f][i] = scale_padded(src, fw, fh, tx, ty);
            } else p->frm[f][i] = (uint32_t *)calloc((size_t)fw * fh, 4);
        }
    free(src); free(tx); free(ty);
    p->fw = fw; p->fh = fh;
    /* pixel-accurate collision shapes: the dense silhouette outline of every frame, plus the
       centre of mass / inertia of its opaque pixels (alpha > 110) */
    for (int f = 0; f < 2; f++)
        for (int i = 0; i < F_COUNT; i++) {
            rb_free(&p->shp[f][i]);
            uint32_t *fr = p->frm[f][i];
            double lowest = 0;
            for (int y = fh - 1; y >= 0 && lowest == 0; y--)
                for (int x = 0; x < fw; x++) if ((fr[(size_t)y * fw + x] >> 24) > 110) { lowest = y + 1; break; }
            p->low[f][i] = lowest - CV_GROUND * p->s;
            if (!rb_shape_from_alpha(&p->shp[f][i], fr, fw, fh, 110, NULL)) {
                /* empty frame: a 1px body so nothing divides by zero */
                static uint32_t one = 0xff000000u; rb_shape_from_alpha(&p->shp[f][i], &one, 1, 1, 110, NULL);
            }
        }
    p->rb_on = 0; p->nrb = 0; p->limbs = 0;
    /* ragdoll parts: decode each layer of the falling pose, scale like the frames, build shape + halo */
    for (int f = 0; f < 6; f++) {
        double total = 0;
        for (int l = 0; l < L_COUNT; l++) {
            free(p->lay[f][l]); p->lay[f][l] = NULL; free(p->lhalo[f][l]); p->lhalo[f][l] = NULL; rb_free(&p->part[f][l]);
            if (!words) continue;
            uint32_t *s2 = (uint32_t *)malloc((size_t)SRC_W * SRC_H * 4);
            Taps *tx2 = (Taps *)malloc(sizeof(Taps) * fw), *ty2 = (Taps *)malloc(sizeof(Taps) * fh);
            make_taps(PSRC_W, fw, tx2); make_taps(PSRC_H, fh, ty2);
            rle_decode(words + FS(p)->loff[f][l], s2, SRC_W * SRC_H);
            p->lay[f][l] = scale_padded(s2, fw, fh, tx2, ty2);
            free(s2); free(tx2); free(ty2);
            if (rb_shape_from_alpha(&p->part[f][l], p->lay[f][l], fw, fh, 110, NULL)) total += p->part[f][l].area;
            else { free(p->lay[f][l]); p->lay[f][l] = NULL; }
        }
        for (int l = 0; l < L_COUNT; l++) if (p->lay[f][l]) {
            rb_set_mass(&p->part[f][l], p->part[f][l].area / total);
            /* halo: alpha dilated 2px, softened, light colour -- drawn UNDER every part so it only shows around the outline */
            uint32_t *h = (uint32_t *)calloc((size_t)fw * fh, 4);
            float *a = (float *)calloc((size_t)fw * fh, sizeof(float)), *b2 = (float *)calloc((size_t)fw * fh, sizeof(float));
            for (int i = 0; i < fw * fh; i++) a[i] = (p->lay[f][l][i] >> 24) / 255.0f;
            for (int pass = 0; pass < 2; pass++) {              /* separable 5-tap max */
                for (int y = 0; y < fh; y++) for (int x = 0; x < fw; x++) { float m = 0; for (int d = -2; d <= 2; d++) { int xx = x + d; if (xx >= 0 && xx < fw && a[y * fw + xx] > m) m = a[y * fw + xx]; } b2[y * fw + x] = m; }
                for (int y = 0; y < fh; y++) for (int x = 0; x < fw; x++) { float m = 0; for (int d = -2; d <= 2; d++) { int yy = y + d; if (yy >= 0 && yy < fh && b2[yy * fw + x] > m) m = b2[yy * fw + x]; } a[y * fw + x] = m; }
                break;
            }
            for (int y = 0; y < fh; y++) for (int x = 0; x < fw; x++) {        /* 3x3 soften */
                float sacc = 0; int n = 0;
                for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { int xx = x + dx, yy = y + dy; if (xx >= 0 && xx < fw && yy >= 0 && yy < fh) { sacc += a[yy * fw + xx]; n++; } }
                float ha = sacc / n * 0.42f;
                unsigned A = (unsigned)(ha * 255.0f + 0.5f);
                h[y * fw + x] = (A << 24) | ((unsigned)(236 * ha + 0.5f) << 16) | ((unsigned)(222 * ha + 0.5f) << 8) | (unsigned)(206 * ha + 0.5f);
            }
            free(a); free(b2);
            p->lhalo[f][l] = h;
        }
        for (int j = 0; j < LJ_COUNT; j++) { p->jnt[f][j][0] = FS(p)->ljoint[f][j][0] * 0.1 * p->s; p->jnt[f][j][1] = FS(p)->ljoint[f][j][1] * 0.1 * p->s; }
    }
    free(p->dress); p->dress = NULL;    /* sized for the old fw x fh */
    p->shown_frame = -1; p->pv_valid = 0;
    build_extra_frames(p);
    acc_rebuild(p);
}

/* ------------------------------------------------------------------ run-time poses
   The standing pose's parts (torso, head, two arms, two legs) are put back together with the limbs turned about their
   joints. angle: degrees from hanging straight down, positive = swung forward (the way he faces) / up. */
static int limb_joint(int l);
static void compose_pose(Pet *p, int fi, int xf, double a_far, double a_near, double l_far, double l_near)
{
    int fw = p->fw, fh = p->fh, f = 4 + fi;
    uint32_t *out = (uint32_t *)calloc((size_t)fw * fh, 4);
    double d = fi ? 1 : -1;
    if (!p->lay[f][L_TORSO]) { memcpy(out, p->frm[fi][F_STAND], (size_t)fw * fh * 4); p->frm[fi][F_COUNT + xf] = out; p->xhand[fi][xf][0] = fw * 0.5; p->xhand[fi][xf][1] = fh * 0.3; return; }
    double ang[L_COUNT] = { 0, 0, a_far, a_near, l_far, l_near };
    for (int l = 0; l < L_COUNT; l++) {
        const uint32_t *src = p->lay[f][l];
        if (!src) continue;
        double th = -d * ang[l] * M_PI / 180.0, c = cos(th), sn = sin(th);
        double jx = 0, jy = 0;
        if (l >= L_ARM_FAR) { jx = p->jnt[f][limb_joint(l)][0]; jy = p->jnt[f][limb_joint(l)][1]; }
        if (l == L_ARM_NEAR) {                                     /* the raised hand: farthest opaque pixel from the shoulder */
            double best = -1, tx = jx, ty = jy;
            for (int y = 0; y < fh; y++) for (int x = 0; x < fw; x++)
                if ((src[(size_t)y * fw + x] >> 24) > 110) { double dd = (x - jx) * (x - jx) + (y - jy) * (y - jy); if (dd > best) { best = dd; tx = x; ty = y; } }
            p->xhand[fi][xf][0] = jx + c * (tx - jx) - sn * (ty - jy);
            p->xhand[fi][xf][1] = jy + sn * (tx - jx) + c * (ty - jy);
        }
        for (int y = 0; y < fh; y++) for (int x = 0; x < fw; x++) {
            uint32_t v;
            if (l < L_ARM_FAR || ang[l] == 0) v = src[(size_t)y * fw + x];
            else {
                double vx = x + 0.5 - jx, vy = y + 0.5 - jy;
                double sx = jx + c * vx + sn * vy - 0.5, sy = jy - sn * vx + c * vy - 0.5;
                int x0 = (int)floor(sx), y0 = (int)floor(sy); double ax = sx - x0, ay = sy - y0;
                double ch[4] = { 0, 0, 0, 0 };
                for (int q = 0; q < 4; q++) {
                    int xx = x0 + (q & 1), yy = y0 + (q >> 1);
                    if (xx < 0 || xx >= fw || yy < 0 || yy >= fh) continue;
                    double w = ((q & 1) ? ax : 1 - ax) * ((q >> 1) ? ay : 1 - ay); uint32_t u = src[(size_t)yy * fw + xx];
                    ch[0] += w * (u >> 24); ch[1] += w * ((u >> 16) & 255); ch[2] += w * ((u >> 8) & 255); ch[3] += w * (u & 255);
                }
                v = ((uint32_t)(ch[0] + 0.5) << 24) | ((uint32_t)(ch[1] + 0.5) << 16) | ((uint32_t)(ch[2] + 0.5) << 8) | (uint32_t)(ch[3] + 0.5);
            }
            unsigned sa = v >> 24; if (!sa) continue;
            uint32_t o = out[(size_t)y * fw + x]; unsigned ia = 255 - sa;
            unsigned A = sa + ((o >> 24) * ia + 127) / 255, R = ((v >> 16) & 255) + (((o >> 16) & 255) * ia + 127) / 255;
            unsigned G = ((v >> 8) & 255) + (((o >> 8) & 255) * ia + 127) / 255, B = (v & 255) + ((o & 255) * ia + 127) / 255;
            out[(size_t)y * fw + x] = ((A > 255 ? 255 : A) << 24) | ((R > 255 ? 255 : R) << 16) | ((G > 255 ? 255 : G) << 8) | (B > 255 ? 255 : B);
        }
    }
    /* the same light rim the ordinary frames have, drawn under the picture */
    float *a = (float *)calloc((size_t)fw * fh, sizeof(float)), *b2 = (float *)calloc((size_t)fw * fh, sizeof(float));
    for (int i = 0; i < fw * fh; i++) a[i] = (out[i] >> 24) / 255.0f;
    for (int y = 0; y < fh; y++) for (int x = 0; x < fw; x++) { float m = 0; for (int dd = -2; dd <= 2; dd++) { int xx = x + dd; if (xx >= 0 && xx < fw && a[y * fw + xx] > m) m = a[y * fw + xx]; } b2[y * fw + x] = m; }
    for (int y = 0; y < fh; y++) for (int x = 0; x < fw; x++) { float m = 0; for (int dd = -2; dd <= 2; dd++) { int yy = y + dd; if (yy >= 0 && yy < fh && b2[yy * fw + x] > m) m = b2[yy * fw + x]; } a[y * fw + x] = m; }
    for (int y = 0; y < fh; y++) for (int x = 0; x < fw; x++) {
        float sacc = 0; int n = 0;
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { int xx = x + dx, yy = y + dy; if (xx >= 0 && xx < fw && yy >= 0 && yy < fh) { sacc += a[yy * fw + xx]; n++; } }
        float ha = sacc / n * 0.42f; uint32_t o = out[(size_t)y * fw + x]; float ia = 1.0f - (o >> 24) / 255.0f; if (ia <= 0) continue;
        unsigned A = (o >> 24) + (unsigned)(ha * ia * 255 + 0.5f), R = ((o >> 16) & 255) + (unsigned)(236 * ha * ia + 0.5f);
        unsigned G = ((o >> 8) & 255) + (unsigned)(222 * ha * ia + 0.5f), B = (o & 255) + (unsigned)(206 * ha * ia + 0.5f);
        out[(size_t)y * fw + x] = ((A > 255 ? 255 : A) << 24) | ((R > 255 ? 255 : R) << 16) | ((G > 255 ? 255 : G) << 8) | (B > 255 ? 255 : B);
    }
    free(a); free(b2);
    p->frm[fi][F_COUNT + xf] = out;
}
static void build_extra_frames(Pet *p)          /* forget them all: need_frame draws each one when it is first wanted */
{
    for (int f = 0; f < 2; f++)
        for (int i = F_COUNT; i < NF; i++) { free(p->frm[f][i]); p->frm[f][i] = NULL; rb_free(&p->shp[f][i]); p->low[f][i] = 0; }
}
static void need_frame(Pet *p, int fi, int i)
{
    if (i < F_COUNT || i >= NF || p->frm[fi][i]) return;
    int x = i - F_COUNT;
        static const double cg[8][4] = { { 82, 96, 20, -14 }, { 86, 92, 4, 2 }, { 82, 96, -16, 20 }, { 92, 104, -6, 58 },   /* conga: hands on the shoulders in front */
                                         { 82, 96, -14, 20 }, { 86, 92, 2, 4 }, { 82, 96, 20, -16 }, { 92, 104, -48, 4 } };
        static const double an[AN_COUNT][2][4] = {      /* far arm, near arm, far leg, near leg (degrees) */
            { { 55, 72, 0, 0 }, { 88, 104, 0, 0 } },        { { 150, -150, 0, 0 }, { 168, -168, -10, 10 } },
            { { -82, 82, 0, 0 }, { -96, 96, 0, 0 } },       { { -18, 18, 0, 0 }, { 155, -155, -30, 30 } },
            { { 0, 92, -6, 8 }, { 0, 104, -6, 8 } },        { { 112, 128, -8, 12 }, { 122, 140, -8, 12 } },
            { { 115, -115, -12, 12 }, { 140, -140, -12, 12 } }, { { 45, -35, 0, 0 }, { -35, 65, -8, 82 } },
            { { -25, 92, -16, 20 }, { 92, -25, -16, 20 } }, { { -48, 48, 0, 0 }, { -30, 30, 0, 0 } },
            { { 68, 30, -18, 18 }, { 74, 56, -18, 18 } },   { { 34, -34, 0, 62 }, { -34, 34, 62, 0 } },
            { { 178, 182, 0, 0 }, { -140, 140, -6, 6 } },   { { -40, 155, -24, 0 }, { -155, 40, 0, 24 } },
            { { 20, 140, 0, 0 }, { 45, 65, -10, 10 } },     { { -42, 42, -4, 4 }, { -58, 58, 4, -4 } },     /* sneeze, shiver */
            { { 72, 88, -18, 26 }, { 46, 62, -28, 38 } },
            { { 176, 184, -30, -14 }, { 176, 184, 32, 48 } },
            { { 0, 48, 0, 0 }, { 0, 70, 0, 0 } },           { { 0, 104, 0, 0 }, { 0, 118, 0, 0 } },           /* hold, sip */
            { { 30, 40, -10, 12 }, { 55, 66, -10, 12 } } };                                       /* broom */                                        /* hanging by the hands */                                             /* pull */
    if (x == 0) compose_pose(p, fi, x, 165, 205, -26, 20);                              /* leap: reaching up, legs trailing */
    else if (x < 7) { double ph = 2 * M_PI * (x - 1) / 6; compose_pose(p, fi, x, 14 + 30 * sin(ph), 205 + 6 * sin(2 * ph), 30 * sin(ph), -30 * sin(ph)); }   /* one hand held up high */
    else if (x < 15) compose_pose(p, fi, x, cg[x - 7][0], cg[x - 7][1], cg[x - 7][2], cg[x - 7][3]);
    else if (x < 23) { double ph = 2 * M_PI * (x - 15) / 8; compose_pose(p, fi, x, -62 * sin(ph) + 18, 62 * sin(ph) + 18, 52 * sin(ph), -52 * sin(ph)); }   /* sprint */
    else { int k = (x - 23) / 2, q = (x - 23) % 2; compose_pose(p, fi, x, an[k][q][0], an[k][q][1], an[k][q][2], an[k][q][3]); }
    uint32_t *fr = p->frm[fi][i];
    double lowest = 0;
    for (int y = p->fh - 1; y >= 0 && lowest == 0; y--)
        for (int xx = 0; xx < p->fw; xx++) if ((fr[(size_t)y * p->fw + xx] >> 24) > 110) { lowest = y + 1; break; }
    p->low[fi][i] = lowest - CV_GROUND * p->s;
    if (!rb_shape_from_alpha(&p->shp[fi][i], fr, p->fw, p->fh, 110, NULL)) { static uint32_t one = 0xff000000u; rb_shape_from_alpha(&p->shp[fi][i], &one, 1, 1, 110, NULL); }
}

/* ------------------------------------------------------------------ geometry */
static void rot2(double phi, double x, double y, double *ox, double *oy);
static double half_w(Pet *p) { return FS(p)->half_w * p->s; }
static double ground_y(Pet *p) { return p->plat ? (double)p->plat_wt : (double)p->work_b; }
static double win_x(Pet *p) { return p->px - CV_W * 0.5 * p->s; }
static double win_y(Pet *p) { return p->py - CV_GROUND * p->s + p->hop; }
static double as_x(Pet *p) { return p->fw * 0.5; }               /* feet anchor in sprite pixels */
static double as_y(Pet *p) { return CV_GROUND * p->s; }
/* how far below the feet anchor this frame's lowest opaque pixel is (pixel-exact standing) */
static double frame_low(Pet *p, int frame) { need_frame(p, p->facing > 0, frame); return p->low[p->facing > 0][frame]; }

/* sprite point (sx,sy) -> world, given the feet anchor and the draw angle theta:
   M(theta) = [[c,s],[-s,c]] about the anchor (the same transform present() uses) */
static void sprite_to_world(Pet *p, double sx, double sy, double *wx, double *wy)
{
    double rx = sx - as_x(p), ry = sy - as_y(p);
    double c = cos(p->angle), sn = sin(p->angle);
    *wx = p->px + rx * c + ry * sn;
    *wy = p->py + p->hop - rx * sn + ry * c;
}
/* picked up while sitting: he keeps the sitting pose as one rigid body through the whole ragdoll */
static int stand_body(Pet *p) { return p->rb_on && (p->rb_frame == F_STAND || p->rb_frame == F_STAND_BLINK || p->rb_frame == F_IDLE2); }
static int sit_body(Pet *p) { return p->rb_on && (p->rb_frame == F_SIT || p->rb_frame == F_SIT_BLINK || p->rb_frame == F_SLEEP); }
static void head_center(Pet *p, double *hx, double *hy)
{
    int fi = p->facing > 0;
    if (p->limbs && p->bidx[L_HEAD] >= 0) {          /* the head is its own body in a limb ragdoll */
        RBody *b = &p->rb[p->bidx[L_HEAD]];
        double rx, ry;
        int hf = p->lpose == 1 ? F_SIT : p->lpose == 2 ? F_STAND : F_FALL0;
        rot2(b->phi, FS(p)->head[p->rb_fi & 1][hf][0] * 0.1 * p->s - b->com_sx, FS(p)->head[p->rb_fi & 1][hf][1] * 0.1 * p->s - b->com_sy, &rx, &ry);
        *hx = b->x + rx; *hy = b->y + ry; return;
    }
    sprite_to_world(p, FS(p)->head[fi][TBL(p->frame)][0] * 0.1 * p->s, FS(p)->head[fi][TBL(p->frame)][1] * 0.1 * p->s, hx, hy);
}

/* ---- rigid-body glue. phi (body angle, clockwise) = -theta (draw angle). The body lives at its
   centre of mass; the feet anchor (what present() draws around) is derived from it. */
static void rot2(double phi, double x, double y, double *ox, double *oy)
{ double c = cos(phi), s = sin(phi); *ox = x * c - y * s; *oy = x * s + y * c; }

/* body 0 := whole-body shape of `frame`, placed so the feet anchor is at (ax,ay) with draw angle
   theta; (vax,vay) is the anchor's velocity in px/s and w the spin in rad/s (clockwise) */
static void rb_begin_body(Pet *p, int frame, double ax, double ay, double theta, double vax, double vay, double w)
{
    int fi = p->facing > 0;
    RBody *b = &p->rb[0];
    need_frame(p, fi, frame);
    rb_borrow_shape(b, &p->shp[fi][frame]);
    b->phi = -theta; b->w = w;
    double rx, ry; rot2(b->phi, b->com_sx - as_x(p), b->com_sy - as_y(p), &rx, &ry);
    b->x = ax + rx; b->y = ay + ry;
    b->vx = vax - w * ry; b->vy = vay + w * rx;
    p->nrb = 1; p->nrj = 0; p->rb_on = 1; p->rb_frame = frame; p->rb_fi = fi; p->limbs = 0;
    rb_update_world(b); rb_sync_prev(b);
}
/* feet anchor + its velocity from body 0 */
static void rb_anchor(Pet *p, double *ax, double *ay, double *vax, double *vay)
{
    RBody *b = &p->rb[0];
    double rx, ry; rot2(b->phi, b->com_sx - as_x(p), b->com_sy - as_y(p), &rx, &ry);
    *ax = b->x - rx; *ay = b->y - ry;
    if (vax) { *vax = b->vx + b->w * ry; *vay = b->vy - b->w * rx; }
}
static void rb_sync_pet(Pet *p)
{
    double ax, ay; rb_anchor(p, &ax, &ay, NULL, NULL);
    p->px = ax; p->py = ay; p->hop = 0;
    p->angle = -p->rb[0].phi; p->angvel = -p->rb[0].w;
    p->vx = p->rb[0].vx; p->vy = p->rb[0].vy;
}
/* switch body 0 to another frame's shape keeping the feet anchor and its velocity */
static void rb_switch_frame(Pet *p, int frame)
{
    double ax, ay, vax, vay; rb_anchor(p, &ax, &ay, &vax, &vay);
    double theta = -p->rb[0].phi, w = p->rb[0].w;
    rb_begin_body(p, frame, ax, ay, theta, vax, vay, w);
}
static int hang_rect(Window w, int *x0, int *yt, int *x1, int *yb)
{
    if (w != CEIL_WIN) return win_rect(w, x0, yt, x1, yb);
    *x0 = work_l; *x1 = work_r; *yt = work_t - 4000; *yb = work_t;    /* its "bottom edge" is the top of the screen */
    return 1;
}
/* lowest point (sprite shape of `frame`) when drawn at angle theta about the feet anchor, relative to it */
static double hull_bottom(Pet *p, int frame, double theta)
{
    need_frame(p, p->facing > 0, frame);
    RBody *s = &p->shp[p->facing > 0][frame];
    double c = cos(theta), sn = sin(theta), best = -1e18;
    for (int i = 0; i < s->n; i++) {
        double rx = s->lx[i] + s->com_sx - as_x(p), ry = s->ly[i] + s->com_sy - as_y(p);
        double y = -rx * sn + ry * c; if (y > best) best = y;
    }
    return best;
}

static void walk_bounds(Pet *p, double *l, double *r, int *edge_l, int *edge_r)
{
    double hw = half_w(p), L = p->work_l + hw, Rr = p->work_r - hw;
    *edge_l = *edge_r = 0;
    if (p->plat) {
        double a = p->plat_x0 + 6 * p->s, b = p->plat_x1 - 6 * p->s;
        if (a > L) { L = a; *edge_l = 1; }
        if (b < Rr) { Rr = b; *edge_r = 1; }
        if (L > Rr) L = Rr = (L + Rr) / 2;
    }
    *l = L; *r = Rr;
}

/* live geometry of one window, fetched at most once per frame; also last frame's, so the
   platform's velocity is known (a window being dragged or bounced carries/launches the pet) */
static int live_get(Window w, int bot, int *wl, int *wt, int *pwl, int *pwt)
{
    int slot = -1;
    for (int i = 0; i < LIVE_N; i++) if (g_live[i].w == w) { slot = i; break; }
    if (slot < 0) {
        unsigned oldest = 0xffffffffu;
        for (int i = 0; i < LIVE_N; i++) { if (!g_live[i].w) { slot = i; break; } if (g_live[i].frame < oldest) { oldest = g_live[i].frame; slot = i; } }
        memset(&g_live[slot], 0, sizeof g_live[slot]); g_live[slot].w = w; g_live[slot].frame = g_frame - 1;
    }
    if (g_live[slot].frame != g_frame) {
        int x0, yt, x1, yb;
        int had = g_live[slot].ok, ol = g_live[slot].wl, ot = g_live[slot].wt;
        int oh = g_live[slot].h;
        g_live[slot].ok = win_rect(w, &x0, &yt, &x1, &yb);
        if (g_live[slot].ok) { g_live[slot].wl = x0; g_live[slot].wt = yt; g_live[slot].h = yb - yt; }
        g_live[slot].ph = had ? oh : g_live[slot].h;
        g_live[slot].pwl = had ? ol : g_live[slot].wl; g_live[slot].pwt = had ? ot : g_live[slot].wt;
        g_live[slot].frame = g_frame;
    }
    if (!g_live[slot].ok) return 0;
    *wl = g_live[slot].wl; *wt = g_live[slot].wt; *pwl = g_live[slot].pwl; *pwt = g_live[slot].pwt;
    if (bot) { *wt += g_live[slot].h; *pwt += g_live[slot].ph; }
    return 1;
}
static void plats_begin(void) { g_nplats = 0; g_nocc = 0; g_nhseg = 0; g_nwinfo = 0; }
/* one window, in top-to-bottom order. is_plat: an ordinary app window he may stand on */
static void plats_window(Window w, int x0, int yt, int x1, int yb, int is_plat)
{
    is_plat = is_plat && x1 - x0 >= 120 && yb - yt >= 80;
        if (is_plat) {
            add_hsegs(w, x0, yt, x1, yb, g_nocc);
            int seg[32][2], nseg[32][2]; int ns = 1;
            seg[0][0] = x0; seg[0][1] = x1;
            for (int i = 0; i < g_nocc && ns > 0; i++) {
                if (!(g_occ[i].y0 <= yt && yt < g_occ[i].y1)) continue;
                int nn = 0;
                for (int k = 0; k < ns; k++) {
                    int a = seg[k][0], b = seg[k][1];
                    if (g_occ[i].x1 <= a || g_occ[i].x0 >= b) { if (nn < 32) { nseg[nn][0] = a; nseg[nn][1] = b; nn++; } continue; }
                    if (g_occ[i].x0 > a && nn < 32) { nseg[nn][0] = a; nseg[nn][1] = g_occ[i].x0; nn++; }
                    if (g_occ[i].x1 < b && nn < 32) { nseg[nn][0] = g_occ[i].x1; nseg[nn][1] = b; nn++; }
                }
                memcpy(seg, nseg, sizeof(int) * 2 * nn); ns = nn;
            }
            for (int k = 0; k < ns && g_nplats < MAX_PLATS; k++)
                if (seg[k][1] - seg[k][0] >= 40) {
                    Plat *q = &g_plats[g_nplats++];
                    q->win = w; q->x0 = seg[k][0]; q->x1 = seg[k][1]; q->y = yt; q->wl = x0; q->wt = yt; q->bot = 0;
                }
            ns = cut_free(x0, x1, yb - 2, 0, g_nocc, seg, 32);       /* and its bottom edge, where that is visible */
            for (int k = 0; k < ns && g_nplats < MAX_PLATS; k++)
                if (seg[k][1] - seg[k][0] >= 80) {
                    Plat *q = &g_plats[g_nplats++];
                    q->win = w; q->x0 = seg[k][0]; q->x1 = seg[k][1]; q->y = yb; q->wl = x0; q->wt = yb; q->bot = 1;
                }
        }
        if (g_nocc < MAX_OCC) { g_occ[g_nocc].x0 = x0; g_occ[g_nocc].y0 = yt; g_occ[g_nocc].x1 = x1; g_occ[g_nocc].y1 = yb; g_nocc++; }
}
/* the visible segment of window w nearest to x (segments are as of the last full refresh) */
static Plat *find_seg(Window w, double near_x, int bot)
{
    Plat *best = NULL; double bd = 1e18;
    for (int i = 0; i < g_nplats; i++) {
        if (g_plats[i].win != w || g_plats[i].bot != bot) continue;
        double d = (near_x >= g_plats[i].x0 && near_x <= g_plats[i].x1) ? 0 : fabs(near_x - (g_plats[i].x0 + g_plats[i].x1) / 2.0);
        if (d < bd) { bd = d; best = &g_plats[i]; }
    }
    return best;
}
/* ------------------------------------------------------------------ physics world */
static RBWorld g_world;
static unsigned char g_sfbot[MAX_PLATS + 8];
static Window g_sfwin[MAX_PLATS + 8];      /* surface id -> window (0 = not a window) */
#define SF_MAX (MAX_PLATS + 8)

/* ---- fun physics settings (right-click menu -> saved in ~/.config/clockwise.conf) */
static const wchar_t *SET_NAME[5] = { L"Gravity", L"Bounciness", L"Throw power", L"Ragdoll sensitivity", L"Time speed" };
static const wchar_t *SET_OPT[5][5] = {
    { L"Normal", L"Moon", L"Heavy", L"Zero-G (float)", 0 },
    { L"Dead weight", L"Low", L"Normal", L"Bouncy", L"Super bouncy" },
    { L"Gentle", L"Normal", L"Strong", L"Cannon", 0 },
    { L"Stiff", L"Normal", L"Floppy", L"Very floppy", 0 },
    { L"Normal", L"Half speed", L"Quarter speed", L"Slow motion (0.1x)", 0 } };
static const double SET_VAL[5][5] = { { 1, 0.17, 2.2, 0, 0 }, { 0.15, 0.5, 1, 1.6, 2.4 }, { 0.5, 1, 1.7, 2.6, 0 },
                                      { 0.5, 1, 2, 4, 0 }, { 1, 0.5, 0.25, 0.1, 0 } };
static int g_set_sel[5] = { 0, 2, 1, 1, 0 };
static double g_gscale = 1, g_bounce = 1, g_throwp = 1, g_sens = 1, g_tscale = 1;
static const wchar_t *SET_KEY[5] = { L"gravity", L"bounce", L"throw", L"sens", L"speed" };
static void settings_save(void) { for (int i = 0; i < 5; i++) ini_put(L"Physics", SET_KEY[i], g_set_sel[i]); }
static void settings_load(void)
{
    for (int i = 0; i < 5; i++) { int v = ini_get(L"Physics", SET_KEY[i], g_set_sel[i]); if (v >= 0 && v < 5 && SET_OPT[i][v]) g_set_sel[i] = v; }
}
static void settings_apply(void)
{
    g_gscale = SET_VAL[0][g_set_sel[0]]; g_bounce = SET_VAL[1][g_set_sel[1]]; g_throwp = SET_VAL[2][g_set_sel[2]];
    g_sens = SET_VAL[3][g_set_sel[3]]; g_tscale = SET_VAL[4][g_set_sel[4]];
    g_world.g = G_PS * g_gscale;
    g_world.air_lin = g_gscale > 0 ? 0.05 : 0.004;          /* zero-g: nothing slows him down, he floats forever */
    g_world.air_ang = g_gscale > 0 ? 0.30 : 0.03;
    g_world.e = 0.42 * g_bounce; if (g_world.e > 0.95) g_world.e = 0.95;
    g_dt = FRAME_REAL * g_tscale;
}
static void world_init(void)
{
    memset(&g_world, 0, sizeof g_world);
    g_world.g = G_PS;
    g_world.air_lin = 0.05;       /* gentle air drag: a throw keeps its horizontal speed */
    g_world.air_ang = 0.30;
    g_world.mu = 0.62;            /* friction */
    g_world.e = 0.42;             /* bounce */
    g_world.e_thresh = 150;       /* gentle touches don't bounce */
    g_world.nsub = 4; g_world.iters = 10;
    g_world.vmax = 3400; g_world.wmax = 14;
    settings_load(); settings_apply();
}

/* a window-top surface for a visible segment, with its motion this frame (live for the window
   he is standing on / aiming at, so riding and bouncing are smooth) */
static RBSurf plat_surface(Pet *p, const Plat *q, int id)
{
    double dx = 0, dy = 0, pdy = 0, vsx = 0, vsy = 0;
    /* live geometry for the window he stands on / aims at, and any window close to him; far ones
       use the (cheap, ~60 ms old) list values */
    int nearby = fabs(p->py - q->y) < 700 && p->px > q->x0 - 220 && p->px < q->x1 + 220;
    if (q->win == p->plat || q->win == p->tgt_win || nearby) {
        int wl, wt, pwl, pwt;
        if (live_get(q->win, q->bot, &wl, &wt, &pwl, &pwt)) {
            dx = wl - q->wl; dy = wt - q->wt;
            double ddx = wl - pwl, ddy = wt - pwt;
            pdy = dy - ddy; vsx = ddx / FRAME_DT; vsy = ddy / FRAME_DT;
        }
    }
    g_sfwin[id] = q->win; g_sfbot[id] = (unsigned char)q->bot;
    return rb_top(q->y + pdy, q->y + dy, q->x0 + dx, q->x1 + dx, vsx, vsy, id);
}

/* floor, walls, ceiling -- always solid */
static int world_surfaces(Pet *p, RBSurf *out)
{
    int n = 0;
    out[n++] = rb_floor(p->work_b, p->work_b, -1e9, 1e9, -1);
    out[n++] = rb_wall_l(p->work_l);
    out[n++] = rb_wall_r(p->work_r);
    out[n++] = rb_ceil(p->work_t);
    return n;
}
/* + the window tops he can land on during this flight */
static int flight_surfaces(Pet *p, RBSurf *out)
{
    int n = world_surfaces(p, out), id = 0;
    if (p->flight == FLIGHT_TARGET && p->tgt_kind != TGT_PLAT) return n;   /* floor only */
    for (int i = 0; i < g_nplats && id < SF_MAX && n < SF_MAX; i++) {
        Plat *q = &g_plats[i];
        if (p->flight == FLIGHT_TARGET && (q->win != p->tgt_win || q->bot != p->tgt_bot)) continue;
        if (p->flight != FLIGHT_TARGET && q->bot) continue;      /* a bottom edge only catches someone aiming for it */
        if (q->y < p->work_t + 40 * p->s || q->y >= p->work_b - 4) continue;
        out[n++] = plat_surface(p, q, id++);
    }
    return n;
}

/*
 * Pick the ONE window top a thrown pet may land on: simulate the coming flight with the real
 * engine (floor and walls only), note every window top his whole body comes down onto, then
 * choose among them and the floor by weighted chance (wider + lower tops weigh more).
 * Returns 1 if a window was picked, 0 if the floor won.
 */
static int choose_throw_target(Pet *p)
{
    p->tgt_kind = TGT_FLOOR; p->tgt_win = 0;
    if (!ONE_PLATFORM_PER_THROW) { p->flight = FLIGHT_ANY; return 0; }
    RBody save = p->rb[0];
    RBSurf sf[8]; int ns = world_surfaces(p, sf);
    RBWorld w = g_world; w.nsub = 2; w.iters = 6;
    double weights[MAX_PLATS]; int cand[MAX_PLATS]; int ncand = 0;
    static double prevlow[MAX_PLATS]; static char seen[MAX_PLATS];
    memset(seen, 0, sizeof seen);
    RBody *b = &p->rb[0];
    rb_update_world(b);
    for (int i = 0; i < g_nplats; i++) {
        double lo = -1e18; for (int k = 0; k < b->n; k++) if (b->wx[k] >= g_plats[i].x0 && b->wx[k] <= g_plats[i].x1 && b->wy[k] > lo) lo = b->wy[k];
        prevlow[i] = lo;
    }
    for (int f = 0; f < 420; f++) {
        RBStats st; rb_step(b, 1, NULL, 0, sf, ns, &w, NULL, FRAME_DT, &st);
        for (int i = 0; i < g_nplats; i++) {
            Plat *q = &g_plats[i];
            if (q->bot || q->y < p->work_t + 40 * p->s || q->y >= p->work_b - 4) continue;
            double lo = -1e18; for (int k = 0; k < b->n; k++) if (b->wx[k] >= q->x0 && b->wx[k] <= q->x1 && b->wy[k] > lo) lo = b->wy[k];
            if (!seen[i] && prevlow[i] > -1e17 && prevlow[i] <= q->y + 2 && lo > q->y && b->vy > 0) {
                seen[i] = 1;
                double widthf = clampd((q->x1 - q->x0) / 320.0, 0.25, 1.6);
                double deepf = 1.0 + clampd((q->y - save.y) / (double)(p->work_b - p->work_t), -0.3, 1.0) * 0.9;
                cand[ncand] = i; weights[ncand] = widthf * (0.7 + deepf * 0.6) * (0.6 + 0.8 * (rand() / (double)RAND_MAX)); ncand++;
            }
            prevlow[i] = lo;
        }
        if (st.touching && st.hit_id == -1 && st.impact > 60) break;
    }
    *b = save;                                 /* restore the real body */
    rb_update_world(b); rb_sync_prev(b);
    double total = 1.1;
    for (int i = 0; i < ncand; i++) total += weights[i];
    double r = (rand() / (double)RAND_MAX) * total;
    p->flight = FLIGHT_TARGET;
    if (r < 1.1 || !ncand) return 0;
    r -= 1.1;
    for (int i = 0; i < ncand; i++) {
        if (r < weights[i]) { p->tgt_kind = TGT_PLAT; p->tgt_win = g_plats[cand[i]].win; p->tgt_bot = 0; return 1; }
        r -= weights[i];
    }
    return 0;
}

/* ------------------------------------------------------------------ the jointed ragdoll's 11 joints in the world
   Every joint belongs to one body part; its place on that part's sprite comes from the pose the parts were cut from. */
static const int JOINT_LAYER[11] = { L_HEAD, L_TORSO, L_TORSO, L_ARM_FAR, L_ARM_FAR, L_ARM_NEAR, L_ARM_NEAR,
                                     L_LEG_FAR, L_LEG_FAR, L_LEG_NEAR, L_LEG_NEAR };
static int limb_pose_frame(Pet *p) { return p->lpose == 1 ? F_SIT : p->lpose == 2 ? F_STAND : F_FALL0; }
static void body_point(Pet *p, int layer, double sx, double sy, double *wx, double *wy)
{
    int bi = p->bidx[layer] >= 0 ? p->bidx[layer] : p->bidx[L_TORSO];
    if (bi < 0) bi = 0;
    RBody *b = &p->rb[bi];
    double c = cos(b->phi), s = sin(b->phi), rx = sx - b->com_sx, ry = sy - b->com_sy;
    *wx = b->x + rx * c - ry * s; *wy = b->y + rx * s + ry * c;
}
/* world points minus (ox, oy); returns rigid (then pts = head, feet) */
static int limb_pts(Pet *p, float pts[11][2], double ox, double oy)
{
    int fi = p->rb_fi & 1, fr = limb_pose_frame(p);
    float sp[11][2];
    int rigid = frame_pts(p, fi, fr, sp, 0, 0);
    double wx, wy;
    if (rigid) {
        body_point(p, L_HEAD, sp[0][0], sp[0][1], &wx, &wy); pts[0][0] = (float)(wx - ox); pts[0][1] = (float)(wy - oy);
        body_point(p, L_TORSO, sp[1][0], sp[1][1], &wx, &wy); pts[1][0] = (float)(wx - ox); pts[1][1] = (float)(wy - oy);
        return 1;
    }
    for (int j = 0; j < 11; j++) { body_point(p, JOINT_LAYER[j], sp[j][0], sp[j][1], &wx, &wy); pts[j][0] = (float)(wx - ox); pts[j][1] = (float)(wy - oy); }
    return 0;
}
/* the same 11 joints wherever he is: limp parts, a whole tumbling sprite, or standing */
static int world_pts(Pet *p, float pts[11][2])
{
    if (p->limbs && p->rb_on) return limb_pts(p, pts, 0, 0);
    int fi = p->facing > 0, fr = p->rb_on ? p->rb_frame : p->frame;
    float sp[11][2];
    int rigid = frame_pts(p, fi, fr, sp, 0, 0), n = rigid ? 2 : 11;
    for (int i = 0; i < n; i++) { double x, y; sprite_to_world(p, sp[i][0], sp[i][1], &x, &y); pts[i][0] = (float)x; pts[i][1] = (float)y; }
    return rigid;
}
/* wounds, accessories and the muzzle flash on the limb canvas (canvas origin ox, oy) */
static void limbs_extras(Pet *p, uint32_t *buf, int W, int H, int ox, int oy)
{
    int clip[4] = { 0, 0, W, H };
    if (p->nwounds) {
        float pts[11][2];
        int rigid = limb_pts(p, pts, ox, oy);
        for (int i = 0; i < p->nwounds; i++) {
            float x, y;
            wound_xy(&p->wounds[i], (const float(*)[2])pts, rigid, p->rb_fi & 1, (float)p->s, &x, &y);
            wound_draw(buf, W, clip, &p->wounds[i], x, y, (float)p->s);
        }
    }
    if (p->wear[0].px || p->wear[1].px || p->wear[2].px) {
        int fi = p->rb_fi & 1, fr = limb_pose_frame(p);
        const short (*j)[2] = FS(p)->joint[fi][fr];
        double k = 0.1 * p->s, hx, hy, nhx, nhy, nx, ny, px_, py_;
        body_point(p, L_HEAD, j[J_H][0] * k, j[J_H][1] * k, &hx, &hy);
        body_point(p, L_HEAD, j[J_N][0] * k, j[J_N][1] * k, &nhx, &nhy);      /* the neck as the head sees it: head's own up */
        body_point(p, L_TORSO, j[J_N][0] * k, j[J_N][1] * k, &nx, &ny);
        body_point(p, L_TORSO, j[J_P][0] * k, j[J_P][1] * k, &px_, &py_);
        float ux = (float)(hx - nhx), uy = (float)(hy - nhy), dnx = (float)(px_ - nx), dny = (float)(py_ - ny);
        unit2(&ux, &uy); unit2(&dnx, &dny);
        acc_draw(p, buf, W, H, W, (float)(hx - ox), (float)(hy - oy), ux, uy, (float)(nx - ox), (float)(ny - oy), dnx, dny, fi);
    }
    if (p->flash_t > 0) {                            /* muzzle flash where the bullet hit */
        float fx = (float)(p->flash_x - ox), fy = (float)(p->flash_y - oy), k = (float)p->s * (p->flash_t / 3.0f + 0.4f);
        bl_ellipse(buf, W, clip, fx, fy, 8 * k, 8 * k, 255, 120, 20, 0.25f, 0);
        bl_ellipse(buf, W, clip, fx, fy, 5.5f * k, 5.5f * k, 255, 190, 60, 0.6f, 0);
        bl_ellipse(buf, W, clip, fx, fy, 3 * k, 3 * k, 255, 245, 210, 0.95f, 0);
    }
}

/* ------------------------------------------------------------------ drawing a pet */
/* Limb ragdoll: composite every part at its own position/angle onto one transparent canvas.
   Halos first (so they only show around the outline), then the parts back to front. */
static void present_limbs(Pet *p)
{
    int fi = p->rb_fi;
    double minx = 1e18, miny = 1e18, maxx = -1e18, maxy = -1e18;
    for (int i = 0; i < p->nrb; i++) {
        RBody *b = &p->rb[i];
        for (int k = 0; k < b->n; k++) {
            if (b->wx[k] < minx) minx = b->wx[k]; if (b->wx[k] > maxx) maxx = b->wx[k];
            if (b->wy[k] < miny) miny = b->wy[k]; if (b->wy[k] > maxy) maxy = b->wy[k];
        }
    }
    if (minx > maxx) return;
    int need_w = (int)ceil(maxx - minx) + 12 + 160, need_h = (int)ceil(maxy - miny) + 12 + 160;     /* + slack to move around in */
    /* quantised canvas with hysteresis: the X window is only resized when it really must be */
    if (need_w > p->rd_cw || need_w * 2 < p->rd_cw) p->rd_cw = (need_w + 63) / 64 * 64;
    if (need_h > p->rd_ch || need_h * 2 < p->rd_ch) p->rd_ch = (need_h + 63) / 64 * 64;
    int W = p->rd_cw, H = p->rd_ch;
    /* The window is NOT moved every frame (a compositor can show the old picture at the new place for a
       frame = a visible 20 px jump at speed). It stays where it is and only its picture changes; it is
       re-centred on the body only when the body gets near the edge of the canvas. */
    if (!p->rd_valid || W != p->pv_w || H != p->pv_h || minx - 6 < p->rd_ox + 4 || miny - 6 < p->rd_oy + 4 ||
        maxx + 6 > p->rd_ox + W - 4 || maxy + 6 > p->rd_oy + H - 4) {
        p->rd_ox = (int)floor((minx + maxx) * 0.5 - W * 0.5); p->rd_oy = (int)floor((miny + maxy) * 0.5 - H * 0.5); p->rd_valid = 1;
        /* never let the canvas hang off the screen (the compositor may shove/clamp a window that does,
           which looks like a huge jitter near the screen corners) */
        if (p->mon_r > p->mon_l && W <= p->mon_r - p->mon_l) { if (p->rd_ox > p->mon_r - W) p->rd_ox = p->mon_r - W; if (p->rd_ox < p->mon_l) p->rd_ox = p->mon_l; }
        if (p->mon_b > p->mon_t && H <= p->mon_b - p->mon_t) { if (p->rd_oy > p->mon_b - H) p->rd_oy = p->mon_b - H; if (p->rd_oy < p->mon_t) p->rd_oy = p->mon_t; }
    }
    int ox = p->rd_ox, oy = p->rd_oy;
    if (p->rot_cap < W * H) { free(p->rot_buf); p->rot_cap = W * H; p->rot_buf = (uint32_t *)malloc((size_t)p->rot_cap * 4); }
    memset(p->rot_buf, 0, (size_t)W * H * 4);
    for (int pass = 0; pass < 2; pass++) {
        for (int l = 0; l < L_COUNT; l++) {
            int bi = p->bidx[l]; if (bi < 0) continue;
            const uint32_t *src = pass == 0 ? p->lhalo[fi][l] : p->lay[fi][l];
            if (!src) continue;
            RBody *b = &p->rb[bi];
            double bx0 = 1e18, by0 = 1e18, bx1 = -1e18, by1 = -1e18;
            for (int k = 0; k < b->n; k++) {
                if (b->wx[k] < bx0) bx0 = b->wx[k]; if (b->wx[k] > bx1) bx1 = b->wx[k];
                if (b->wy[k] < by0) by0 = b->wy[k]; if (b->wy[k] > by1) by1 = b->wy[k];
            }
            int x0 = (int)floor(bx0 - ox) - 4, x1 = (int)ceil(bx1 - ox) + 4, y0 = (int)floor(by0 - oy) - 4, y1 = (int)ceil(by1 - oy) + 4;
            if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > W - 1) x1 = W - 1; if (y1 > H - 1) y1 = H - 1;
            double c = cos(b->phi), sn = sin(b->phi);
            for (int y = y0; y <= y1; y++) {
                double dx = (x0 + ox + 0.5) - b->x, dy = (y + oy + 0.5) - b->y;
                double sx = b->com_sx + dx * c + dy * sn, sy = b->com_sy - dx * sn + dy * c;
                uint32_t *row = p->rot_buf + (size_t)y * W;
                for (int x = x0; x <= x1; x++, sx += c, sy -= sn) {
                    int ix = (int)floor(sx), iy = (int)floor(sy);
                    if (ix < 0 || ix >= p->fw || iy < 0 || iy >= p->fh) continue;
                    uint32_t q = src[(size_t)iy * p->fw + ix], a = q >> 24;
                    if (!a) continue;
                    if (a == 255) { row[x] = q; continue; }
                    uint32_t d = row[x], ia = 255 - a;
                    uint32_t na = a + (d >> 24) * ia / 255;
                    uint32_t nr = ((q >> 16) & 255) + ((d >> 16) & 255) * ia / 255;
                    uint32_t ng = ((q >> 8) & 255) + ((d >> 8) & 255) * ia / 255;
                    uint32_t nb = (q & 255) + (d & 255) * ia / 255;
                    row[x] = (na << 24) | (nr << 16) | (ng << 8) | nb;
                }
            }
        }
    }
    limbs_extras(p, p->rot_buf, W, H, ox, oy);
    plat_present(p, p->rot_buf, W, H, ox, oy, p->alpha);
    p->pv_valid = 0; p->pv_w = W; p->pv_h = H; p->pv_x = ox; p->pv_y = oy;
    plat_bubble_place(p);
}

static void present(Pet *p)
{
    if (p->limbs && p->rb_on && (p->st == ST_RAGDOLL || p->st == ST_GETUP || p->st == ST_DRAG || p->st == ST_WHANG || p->st == ST_EDGE)) { present_limbs(p); return; }
    int fi = p->facing > 0;
    double ang = wrap_pi(p->angle);
    int aq = (int)lround(ang * 180.0 / M_PI);
    int rotating = fabs(ang) > 0.004 || fabs(p->angvel) > 0.004 || p->st == ST_DRAG;
    double piv_wx, piv_wy, piv_sx, piv_sy;
    if (p->st == ST_DRAG) {
        /* draw from the physics anchor (includes collision lifts), not the raw
           cursor: identical transform when nothing is clamped, and release
           is perfectly continuous instead of snapping ~40px */
        piv_sx = p->fw * 0.5; piv_sy = CV_GROUND * p->s;
        piv_wx = p->px; piv_wy = p->py;
    } else {
        piv_sx = p->fw * 0.5; piv_sy = CV_GROUND * p->s;
        piv_wx = p->px; piv_wy = p->py + p->hop;
        if (!rotating) { piv_wx = win_x(p) + piv_sx; piv_wy = win_y(p) + piv_sy; }
    }
    const uint32_t *src = dressed(p, fi, p->frame);
    int W, H; double dst_piv_x, dst_piv_y;
    if (!rotating) {
        W = p->fw; H = p->fh; dst_piv_x = piv_sx; dst_piv_y = piv_sy;
    } else {
        /* constant canvas while rotating (size depends only on the pivot, so
           no resizes mid-swing/flight), but it must be big enough for the
           FARTHEST sprite corner from the pivot: when grabbed by the head the
           pivot is near the top, so a plain diagonal/2 canvas would clip his
           legs. side = 2 * max corner distance from pivot. */
        double maxr = 0;
        {
            double ccx[4] = { -piv_sx, p->fw - piv_sx, -piv_sx, p->fw - piv_sx };
            double ccy[4] = { -piv_sy, -piv_sy, p->fh - piv_sy, p->fh - piv_sy };
            for (int i = 0; i < 4; i++) { double d = sqrt(ccx[i] * ccx[i] + ccy[i] * ccy[i]); if (d > maxr) maxr = d; }
        }
        int diag = (int)ceil(2 * maxr) + 2;
        W = H = diag; dst_piv_x = W * 0.5; dst_piv_y = H * 0.5;
    }
    int wx = (int)lround(piv_wx - dst_piv_x), wy = (int)lround(piv_wy - dst_piv_y);
    int content_same = p->pv_valid && p->frame == p->shown_frame && fi == p->shown_face &&
                       aq == p->shown_angle_q && p->alpha == p->shown_alpha && W == p->pv_w && H == p->pv_h && p->gen == p->shown_gen;
    if (content_same) {
        /* pure move: cheap XMoveWindow only, no re-upload */
        if (wx != p->pv_x || wy != p->pv_y) plat_move(p, wx, wy);
        p->pv_x = wx; p->pv_y = wy;
        plat_bubble_place(p);
        return;
    }
    const uint32_t *out;
    if (!rotating) {
        out = src;
    } else {
        if (p->rot_cap < W * H) { free(p->rot_buf); p->rot_cap = W * H; p->rot_buf = (uint32_t *)malloc((size_t)p->rot_cap * 4); }
        out = p->rot_buf;
        memset(p->rot_buf, 0, (size_t)W * H * 4);
        double c = cos(ang), sn = sin(ang);
        /* tight rotated bbox (in canvas pixels) so the fill loop only touches
           the area the sprite actually covers on this big canvas */
        double mnx = 1e18, mxx = -1e18, mny = 1e18, mxy = -1e18;
        {
            double ccx[4] = { -piv_sx, p->fw - piv_sx, -piv_sx, p->fw - piv_sx };
            double ccy[4] = { -piv_sy, -piv_sy, p->fh - piv_sy, p->fh - piv_sy };
            for (int i = 0; i < 4; i++) {
                double rx = ccx[i] * c + ccy[i] * sn, ry = -ccx[i] * sn + ccy[i] * c;
                if (rx < mnx) mnx = rx; if (rx > mxx) mxx = rx;
                if (ry < mny) mny = ry; if (ry > mxy) mxy = ry;
            }
        }
        int bx0 = (int)floor(mnx + dst_piv_x), bx1 = (int)ceil(mxx + dst_piv_x);
        int by0 = (int)floor(mny + dst_piv_y), by1 = (int)ceil(mxy + dst_piv_y);
        if (bx0 < 0) bx0 = 0; if (by0 < 0) by0 = 0;
        if (bx1 > W - 1) bx1 = W - 1; if (by1 > H - 1) by1 = H - 1;
        /* inverse map src_rel = M^-1 * dst_rel, incrementally per pixel:
           M=[[c,s],[-s,c]], M^-1=[[c,-s],[s,c]] */
        for (int y = by0; y <= by1; y++) {
            double dry = (y + 0.5) - dst_piv_y;
            double drx0 = (bx0 + 0.5) - dst_piv_x;
            double srx = drx0 * c - dry * sn + piv_sx;
            double sry = drx0 * sn + dry * c + piv_sy;
            uint32_t *row = p->rot_buf + (size_t)y * W;
            for (int x = bx0; x <= bx1; x++, srx += c, sry += sn) {
                int sx = (int)floor(srx), sy = (int)floor(sry);
                if (sx >= 0 && sx < p->fw && sy >= 0 && sy < p->fh)
                    row[x] = src[(size_t)sy * p->fw + sx];
            }
        }
    }
    plat_present(p, out, W, H, wx, wy, p->alpha);
    p->pv_valid = 1; p->pv_x = wx; p->pv_y = wy; p->pv_w = W; p->pv_h = H;
    p->shown_frame = p->frame; p->shown_face = fi; p->shown_angle_q = aq; p->shown_alpha = p->alpha; p->shown_gen = p->gen;
    plat_bubble_place(p);
}

static int any_dead(void);
static void bleed_tick(Pet *p);
static void body_box(Pet *p, double *mnx, double *mny, double *mxx, double *mxy);

/* ------------------------------------------------------------------ behaviour */
static const char *st_names[] = { "STAND", "WALK", "SIT", "FALL", "LAND", "DRAG", "WAVE", "SURPRISE", "PET", "CROUCH", "BYE", "RAGDOLL", "GETUP", "WHANG", "EDGE", "TALK", "HUG", "CHASE", "FLEE", "CARRY", "EVENT", "BRIDGE" };
static void set_state(Pet *p, int s, int dur)
{
    if (g_debug && p->st != s)
        fprintf(stderr, "[t%u] %s -> %s pos=%.0f,%.0f v=%.1f,%.1f ang=%.2f w=%.3f flight=%d tgt=%d plat=%lu\n",
                g_tick, CHARS[p->who].name ? st_names[p->st] : "?", st_names[s], p->px, p->py, p->vx, p->vy,
                p->angle, p->angvel, p->flight, p->tgt_kind, (unsigned long)(uintptr_t)p->plat);
    p->st = s; p->st_t = 0; p->st_dur = dur; p->hop = 0; p->pt = 0;
    if (s != ST_WALK) p->climb_kind = 0;
    if (s != ST_CROUCH && s != ST_FALL && s != ST_LAND) { p->pounce = 0; p->chain = 0; }
    if (s != ST_CROUCH && s != ST_FALL && s != ST_WHANG) p->job = 0;
}
static int on_ground(Pet *p)
{
    return p->st == ST_STAND || p->st == ST_WALK || p->st == ST_SIT || p->st == ST_LAND || p->st == ST_WAVE ||
           p->st == ST_SURPRISE || p->st == ST_PET || p->st == ST_CROUCH ||
           p->st == ST_TALK || p->st == ST_HUG || p->st == ST_CHASE || p->st == ST_FLEE || p->st == ST_EVENT;
}
static int idle_for_company(Pet *p)
{
    return p->alive && !p->rb_on && !p->dead && p->partner < 0 && p->st != ST_BYE &&
           (p->st == ST_STAND || p->st == ST_WALK || p->st == ST_LAND || p->st == ST_WAVE || (p->st == ST_SIT && !p->sit_sleep));
}
static int pick_other(Pet *p)
{
    int c[WHO_COUNT], n = 0;
    for (int i = 0; i < WHO_COUNT; i++)
        if (&g_pets[i] != p && idle_for_company(&g_pets[i]) && g_pets[i].plat == p->plat && g_pets[i].plat_bot == p->plat_bot) c[n++] = i;
    return n ? c[rand() % n] : -1;
}
static void drop_off(Pet *p)
{
    if (p->plat) { p->leave_win = p->plat; p->leave_t = 0.5; }
    p->plat = 0;
    if (on_ground(p)) { p->vx = p->vy = 0; p->rb_on = 0; p->popping = p->jumping = 0; p->flight = FLIGHT_ANY; p->tgt_kind = TGT_NONE; set_state(p, ST_FALL, 0); }
}

static int try_hang(Pet *p);
static int try_edge(Pet *p);
static int try_climb_wall(Pet *p, int kind);
static int hang_win_try(Pet *p);
static int wall_grab_try(Pet *p);
static void begin_edge_sit(Pet *p, int side);
/* planned hop: choose target plat (or floor) up front, fly only to it */
static int g_only_bot;
/* how high anyone can get in one jump: never the whole screen */
static double max_rise(const Pet *p) { double a = 560 * p->s, b = 0.45 * (p->work_b - p->work_t); return a < b ? a : b; }
static int try_jump(Pet *p)
{
    static int cand[MAX_PLATS]; static double ctx_[MAX_PLATS];
    int only_bot = g_only_bot;
    double g = GRAV;
    int n = 0;
    for (int i = 0; i < g_nplats; i++) {
        Plat *q = &g_plats[i];
        if (only_bot && !q->bot) continue;
        if (q->win == p->plat && q->bot == p->plat_bot) continue;
        if (q->y < p->work_t + 70 * p->s || q->y > p->work_b - 30 * p->s) continue;
        double lo = q->x0 + 18 * p->s, hi = q->x1 - 18 * p->s;
        if (lo < p->work_l + half_w(p)) lo = p->work_l + half_w(p);
        if (hi > p->work_r - half_w(p)) hi = p->work_r - half_w(p);
        if (hi - lo < 10 * p->s) continue;
        double h = p->py - q->y;
        if (h > max_rise(p) || h < -900 * p->s) continue;                       /* up to ~560 px up, any drop down */
        double tx = clampd(p->px + rnd(-420, 420) * p->s, lo, hi);
        if (fabs(tx - p->px) > 760 * p->s) continue;
        cand[n] = i; ctx_[n] = tx; n++;
    }
    int total = n + (p->plat && !only_bot ? 1 : 0);
    if (!total) return 0;
    int k = rnd(0, total - 1);
    double tx, ty;
    p->flight = FLIGHT_TARGET; p->angvel = 0; p->angle = 0;
    if (k < n) {
        Plat *q = &g_plats[cand[k]];
        tx = ctx_[k]; ty = q->y;
        p->tgt_kind = TGT_PLAT; p->tgt_win = q->win; p->tgt_bot = q->bot;
        if (q->win == p->plat) p->self_hop = 1;
    } else {
        ty = p->work_b;
        tx = clampd(p->px + (rnd(0, 1) ? 1 : -1) * rnd(120, 460) * p->s, p->work_l + half_w(p), p->work_r - half_w(p));   /* a leap off the ledge */
        p->tgt_kind = TGT_FLOOR; p->tgt_win = 0;
    }
    double h = p->py - ty;
    double H = (h > 0 ? h : 0) + 90 * p->s;                                  /* clears the target by a good 90 px */
    double T = sqrt(2 * H / g) + sqrt(2 * (H - h) / g);
    p->jvx = (tx - p->px) / T;
    p->jvy = -sqrt(2 * g * H);
    if (fabs(p->jvx) > 30 * p->s) return 0;
    if (fabs(p->jvx) > 0.3) p->facing = p->jvx < 0 ? -1 : 1;
    if (getenv("CLOCKWISE_DEBUG_HANG")) fprintf(stderr, "[jump] from %.0f,%.0f to tx=%.0f ty=%.0f jvx=%.2f jvy=%.2f T=%.0f ticks\n", p->px, p->py, tx, ty, p->jvx, p->jvy, T);
    p->hop_soft = 1;
    set_state(p, ST_CROUCH, 7);
    return 1;
}

/* ------------------------------------------------------------------ hanging out together */
static int day_part(void)
{
    time_t now = time(NULL); struct tm *t = localtime(&now);
    if (!t) return 0;
    if (t->tm_hour >= 5 && t->tm_hour < 11) return 1;
    if (t->tm_hour >= 22 || t->tm_hour < 5) return 2;
    return 0;
}
static Pet *partner_of(Pet *p)
{
    if (p->partner < 0) return NULL;
    Pet *o = &g_pets[p->partner];
    if (!o->alive || o->rb_on || o->partner != p->who || o->st == ST_BYE) return NULL;
    if (o->st != ST_TALK && o->st != ST_HUG && o->st != ST_CHASE && o->st != ST_FLEE) return NULL;
    return o;
}
static void end_inter(Pet *p)
{
    if (p->partner >= 0) {
        Pet *o = &g_pets[p->partner];
        if (o->alive && o->partner == p->who) {
            o->partner = -1;
            if (!o->rb_on && (o->st == ST_TALK || o->st == ST_HUG || o->st == ST_CHASE || o->st == ST_FLEE)) set_state(o, ST_STAND, rnd(40, 100));
        }
    }
    p->partner = -1; p->cv_n = p->cv_i = 0;
    if (p->st == ST_TALK || p->st == ST_HUG || p->st == ST_CHASE || p->st == ST_FLEE) set_state(p, ST_STAND, rnd(40, 100));
}
static void face(Pet *p, Pet *o) { p->facing = o->px < p->px ? -1 : 1; }
static void script_add(Pet *lead, Pet *speaker, const wchar_t *t)
{
    if (lead->cv_n < 8) { lead->cv_line[lead->cv_n] = t; lead->cv_who[lead->cv_n] = speaker->who; lead->cv_n++; }
}
static void pair_up(Pet *a, Pet *b, int st, int dur)
{
    end_inter(a); end_inter(b);
    a->partner = b->who; b->partner = a->who;
    a->lead = 1; b->lead = 0;
    a->cv_n = a->cv_i = 0; a->cv_wait = 4;
    a->walk_to = b->walk_to = -1; a->walk_follow = b->walk_follow = 0; b->sit_sleep = 0; a->edge_pending = b->edge_pending = 0;
    set_state(a, st, dur); set_state(b, st, dur);
    face(a, b); face(b, a);
}
static void start_talk(Pet *a, Pet *b)
{
    int idx[CONVO_COUNT], n = 0;
    for (int i = 0; i < CONVO_COUNT; i++)
        if ((CONVOS[i].a == a->who && CONVOS[i].b == b->who) || (CONVOS[i].a == b->who && CONVOS[i].b == a->who)) idx[n++] = i;
    pair_up(a, b, ST_TALK, 0);
    if (!n) {
        script_add(a, a, pick(CHARS[a->who].wave)); script_add(a, b, pick(CHARS[b->who].wave));
        return;
    }
    const Convo *c = &CONVOS[idx[rand() % n]];
    for (int i = 0; c->who[i] && i < 6; i++) {
        int w = c->who[i] == 'a' ? c->a : c->b;
        script_add(a, w == a->who ? a : b, c->l[i]);
    }
}
static void start_hug(Pet *a, Pet *b)
{
    pair_up(a, b, ST_HUG, 95);
    double d = b->px >= a->px ? 1 : -1;
    a->px = b->px - d * 20 * a->s;
    face(a, b); face(b, a);
    script_add(a, a, pick(CHARS[a->who].hug));
    script_add(a, b, pick(CHARS[b->who].hugback));
}
static void start_tag(Pet *a, Pet *b)
{
    pair_up(a, b, ST_FLEE, 0);
    set_state(b, ST_CHASE, 26);          /* b counts for a moment, then chases */
    a->tag_left = b->tag_left = 3;
    say(a, pick(CHARS[a->who].tag), 55);
}
static void start_comfort(Pet *a, Pet *b)
{
    pair_up(a, b, ST_TALK, 0);
    script_add(a, a, pick(CHARS[a->who].comfort));
    script_add(a, b, pick(CHARS[b->who].getup));
}
static void start_interaction(Pet *a, Pet *b, int it)
{
    if (!idle_for_company(b) || b->plat != a->plat) {
        set_state(a, ST_WAVE, 54); say(a, pick(CHARS[a->who].wave), 60); return;
    }
    switch (it) {
    case IT_TALK: start_talk(a, b); break;
    case IT_HUG: start_hug(a, b); break;
    case IT_TAG: start_tag(a, b); break;
    case IT_COMFORT: start_comfort(a, b); break;
    default: face(a, b); set_state(a, ST_WAVE, 54); say(a, pick(CHARS[a->who].wave), 60); break;
    }
}
static int random_interaction(Pet *a, Pet *b)
{
    int playful = a->who == WHO_YOTTSU || a->who == WHO_CCW || b->who == WHO_YOTTSU;
    int r = rnd(0, 99);
    if (r < 52) return IT_TALK;
    if (r < 72) return IT_HUG;
    if (r < 90 && playful) return IT_TAG;
    return r < 90 ? IT_TALK : IT_WAVE;
}
static void go_hang_out(Pet *p, int other, int it)
{
    end_inter(p);
    p->walk_follow = 0; p->walk_to = other; p->pending = it;
    set_state(p, ST_WALK, 420);
}

static int try_act(Pet *p);
static int try_pounce(Pet *p);
static void pounce_landed(Pet *p, int kind);
static void solo_frame(Pet *p);
static void ev_tick(void);
static int try_ceiling(Pet *p);
static int start_github(Pet *v, int answer);
static int start_boost(Pet *v);
static void wp_tick(void);
static int start_bridge(void);
static int start_shake(Pet *near_pet);
static int start_pull(void);
static int start_hang_party(void);
static int start_stretch(void);
static int ev_start(Pet *near_pet, int kind);
/* what to say when just talking: alone on the screen, often a lonely line (LONELY in lines.h), otherwise an idle one */
static const wchar_t *idle_line(Pet *p)
{
    int others = 0;
    for (int i = 0; i < WHO_COUNT; i++) if (&g_pets[i] != p && g_pets[i].alive) others++;
    if (!others && rnd(0, 99) < 45) return LONELY[p->who][rand() % 4];
    return pick(CHARS[p->who].idle);
}
static void choose_next(Pet *p)
{
    int r = rnd(0, 99);
    int other = pick_other(p);
#ifdef CW_CURSOR_GRAB
    if (rnd(0, 999) < 130 && try_cgrab(p)) return;                      /* now and then: leaps at the mouse pointer */
#endif
    if (rnd(0, 99) < 14 && try_pounce(p)) return;                       /* jumps at a friend */
    if (rnd(0, 99) < 7 && try_ceiling(p)) return;                       /* up to the top of the screen */
    if (rnd(0, 99) < 1) { p->walk_follow = 0; p->walk_to = -1; p->facing = rnd(0, 1) ? -1 : 1; p->run_t = 120; set_state(p, ST_WALK, 110); return; }   /* a sprint */                       /* jumps at a friend */
    if (rnd(0, 99) < 22 && try_act(p)) return;                          /* a trick, mostly on a window */
    if (rnd(0, 99) < 7 && try_jump(p)) { p->chain = rnd(2, 4); return; }   /* window parkour: several hops in a row */
    if (r < 24 && try_jump(p)) return;
    if (r < 31 && try_hang(p)) return;
    if (r < 36 && try_climb_wall(p, p->plat ? 2 : 1)) return;           /* walk up to a wall and climb it / go over the top edge and hang underneath */
    if (r < 40 && p->plat && try_edge(p)) return;
    if (other >= 0 && r < 34) { go_hang_out(p, other, random_interaction(p, &g_pets[other])); return; }
    if (r < 40)      { p->facing = rnd(0, 1) ? -1 : 1; p->walk_follow = 0; p->walk_to = -1; set_state(p, ST_WALK, rnd(60, 230)); }
    else if (r < 48) { p->walk_follow = 1; p->walk_to = -1; set_state(p, ST_WALK, rnd(90, 260)); }
    else if (r < 63) { p->sit_sleep = 0; set_state(p, ST_SIT, rnd(200, 560)); }
    else if (r < 70) { set_state(p, ST_WAVE, 54); }
    else if (r < 76) { say(p, idle_line(p), 85); set_state(p, ST_STAND, rnd(60, 120)); }
    else             { if (rnd(0, 2) == 0) p->facing = -p->facing; set_state(p, ST_STAND, rnd(40, 130)); }
}

static void land_soft(Pet *p, double impact)
{
    p->vx = p->vy = 0; p->angle = 0; p->angvel = 0; p->rb_on = 0;
    set_state(p, ST_LAND, impact > 870 ? 16 : 9);
    if (p->first_landing) {
        int dp = day_part();
        p->first_landing = 0;
        say(p, dp && rnd(0, 1) ? pick(dp == 1 ? CHARS[p->who].morning : CHARS[p->who].night) : pick(CHARS[p->who].hi), 70);
    }
    else if (p->plat && rnd(0, 3) == 0 && p->b_life <= 0) say(p, pick(CHARS[p->who].window), 60);
    else if (impact > 1070 && rnd(0, 1)) say(p, pick(CHARS[p->who].land), 60);
    if (p->pounce) { int k = p->pounce; p->pounce = 0; pounce_landed(p, k); }
}

/* stand on window w (0 = the desktop floor): record its live geometry */
static void attach_plat(Pet *p, Window w, int bot)
{
    p->plat_bot = bot; p->plat = 0; p->gvy = 0; p->wt_n = 0;
    if (!w) return;
    int wl, wt, pwl, pwt;
    Plat *q = find_seg(w, p->px, bot);
    if (q && live_get(w, bot, &wl, &wt, &pwl, &pwt)) {
        double dx = wl - q->wl;
        p->plat = w; p->plat_x0 = (int)(q->x0 + dx); p->plat_x1 = (int)(q->x1 + dx); p->plat_wl = wl; p->plat_wt = wt;
    } else if (q) {
        p->plat = w; p->plat_x0 = q->x0; p->plat_x1 = q->x1; p->plat_wl = q->wl; p->plat_wt = q->wt;
    }
}

static int seg_contains(Plat *q, double x) { return q && x >= q->x0 - 2 && x <= q->x1 + 2; }

static void pet_knock(Pet *v, double vx, double vy, Window keep);
/* Every frame while he stands on a window: ride its motion with real contact physics.
   The window is a moving surface. If it rises he is carried up at its speed; if it stops or
   drops away faster than gravity he keeps his velocity and leaves it (launched / free fall)
   and lands again later -- so bouncing a window under him bounces him. */
static void ride_platform(Pet *p)
{
    int wl, wt, pwl, pwt;
    if (!live_get(p->plat, p->plat_bot, &wl, &wt, &pwl, &pwt)) { drop_off(p); return; }
    if (p->plat == g_quiet_win && g_frame < g_quiet_until) {   /* moved by the friends themselves: just stay on it */
        int ddx = wl - p->plat_wl;
        p->px += ddx; p->plat_x0 += ddx; p->plat_x1 += ddx; p->plat_wl = wl; p->plat_wt = wt; p->gvy = 0; p->wt_n = 0;
        p->py = wt - frame_low(p, p->frame);
        return;
    }
    double dx = wl - p->plat_wl, dy = wt - p->plat_wt;
    /* surface velocity from a ~50 ms baseline: window moves arrive in uneven X updates, so a single
       frame's difference is too noisy to launch him with */
    if (p->wt_n == 0) for (int i = 0; i < 4; i++) { p->wt_hist[i] = p->plat_wt; p->wl_hist[i] = p->plat_wl; }
    for (int i = 3; i > 0; i--) { p->wt_hist[i] = p->wt_hist[i - 1]; p->wl_hist[i] = p->wl_hist[i - 1]; }
    p->wt_hist[0] = wt; p->wl_hist[0] = wl; p->wt_n++;
    {   /* the window is shoved around fast (a flick of the mouse): he is thrown off his feet into a ragdoll */
        double rvx = (p->wl_hist[0] - p->wl_hist[3]) / (3 * FRAME_REAL), rvy = (p->wt_hist[0] - p->wt_hist[3]) / (3 * FRAME_REAL);
        double rsp = hypot(rvx, rvy);
        if (p->wt_n > 4 && rsp > 1050.0 / g_sens && on_ground(p) && p->st != ST_BYE) {
            double sx = (p->wl_hist[0] - p->wl_hist[3]) / (3 * FRAME_DT), sy = (p->wt_hist[0] - p->wt_hist[3]) / (3 * FRAME_DT);
            Window w = p->plat;
            pet_knock(p, sx * 0.45, sy * 0.45 - 140, w);
            return;
        }
    }
    double vlong = (p->wt_hist[0] - p->wt_hist[3]) / (3 * FRAME_DT);
    double dy2 = (p->wt_hist[0] - p->wt_hist[2]) / 2.0;
    if (dx == 0 && dy == 0 && fabs(vlong) < 1) { p->gvy = 0; return; }
    if ((fabs(dx) + fabs(dy) > 6 * p->s) && p->ride_cd <= 0 && p->b_life <= 0) { say(p, pick(CHARS[p->who].ride), 50); p->ride_cd = 300; }
    double free_y = p->gvy * FRAME_DT + g_world.g * FRAME_DT * FRAME_DT;      /* where gravity alone would take his feet */
    p->plat_x0 += (int)dx; p->plat_x1 += (int)dx; p->plat_wl = wl; p->plat_wt = wt;
    p->px += dx;
    if (free_y < dy2 - 1.5) {
        /* the surface fell away (or stopped while he was moving up): he keeps his own velocity */
        Window w = p->plat;
        p->plat = 0; p->rb_on = 0; p->leave_win = 0;
        p->vx = dx / FRAME_DT * 0.6; p->vy = p->gvy;
        p->flight = FLIGHT_TARGET; p->tgt_kind = TGT_PLAT; p->tgt_win = w; p->tgt_bot = p->plat_bot;
        p->popping = p->jumping = 0;
        set_state(p, ST_FALL, 0);
        p->py = wt - frame_low(p, F_FALL0) + free_y;
        return;
    }
    p->gvy = vlong;
    p->py = wt - frame_low(p, p->frame);
}

/* 30 ms tick: is the part of the window he stands on still visible? */
static void track_plat(Pet *p, int refreshed)
{
    if (!p->plat || !refreshed) return;
    if (!on_ground(p) && p->st != ST_BYE && p->st != ST_GETUP) return;
    Plat *q = find_seg(p->plat, p->px, p->plat_bot);
    int wl, wt, pwl, pwt;
    /* he stands only on a part of the window that is actually visible:
       covered / minimised / closed top edge -> he falls */
    if (!q || !live_get(p->plat, p->plat_bot, &wl, &wt, &pwl, &pwt)) { if (p->st == ST_GETUP) { p->plat = 0; } else drop_off(p); return; }
    double sh = wl - q->wl;
    if (!seg_contains(q, p->px - sh)) { if (p->st == ST_GETUP) { p->plat = 0; } else drop_off(p); return; }
    p->plat_x0 = (int)(q->x0 + sh); p->plat_x1 = (int)(q->x1 + sh);
    if (q->y < p->work_t + 40 * p->s) { if (p->st != ST_GETUP) drop_off(p); }
}

/* ------------------------------------------------------------------ flight (rigid body) */
/* One 60 Hz step of the airborne body. locked = upright, no tumbling (FALL / BYE). */
/* Thrown pets: the moment his lowest point is about to reach a window top, roll whether that window
   catches him. Windows still ahead (this one and any lower ones he could reach) share the chance
   evenly -- 1 window: 90%, 5 windows: 1/5, then 1/4 ... -- so each is equally likely to be the one he
   lands on. The roll is redone on every new approach, so after a bounce he can land on another window. */
static void window_dice(Pet *p, RBSurf *sf, int *pns)
{
    double mnx = 1e18, mxx = -1e18, bot = -1e18, bvy = 0;
    for (int i = 0; i < p->nrb; i++) {
        RBody *b = &p->rb[i];
        for (int k = 0; k < b->n; k++) {
            if (b->wx[k] < mnx) mnx = b->wx[k]; if (b->wx[k] > mxx) mxx = b->wx[k];
            if (b->wy[k] > bot) { bot = b->wy[k]; bvy = b->vy; }
        }
    }
    if (mnx > mxx) return;
    double reach = fabs(p->rb[0].vx) * 0.35;
    int ns = *pns, out = 0;
    RBSurf keep[SF_MAX + 8];
    for (int i = 0; i < ns; i++) {
        RBSurf *s = &sf[i];
        if (!(s->oneway && s->id >= 0)) { keep[out++] = *s; continue; }
        Window win = g_sfwin[s->id];
        double top = -s->d1;
        int slot = -1, free_slot = -1;
        for (int q = 0; q < 12; q++) { if (p->dec_win[q] == win && p->dec_st[q]) slot = q; if (!p->dec_st[q] && free_slot < 0) free_slot = q; }
        if (bot < top - 25) { if (slot >= 0) p->dec_st[slot] = 0; slot = -1; }          /* well above it again: a fresh approach */
        int overlap = s->t1 > mnx && s->t0 < mxx;
        if (slot < 0 && overlap && bvy > 0 && bot >= top - 3 && bot <= top + 8 + bvy * FRAME_DT * 2 && free_slot >= 0) {
            int m = 0;                                       /* windows ahead: this one and lower ones within reach */
            for (int j = 0; j < ns; j++) {
                RBSurf *o = &sf[j];
                if (!(o->oneway && o->id >= 0) || -o->d1 < top - 1) continue;
                if (o->t1 > mnx - reach && o->t0 < mxx + reach) m++;
            }
            if (m < 1) m = 1;
            int pct = m == 1 ? 90 : 100 / m;
            int catches = rnd(0, 99) < pct;
            p->dec_win[free_slot] = win; p->dec_st[free_slot] = catches ? 1 : 2; slot = free_slot;
            if (g_debug) fprintf(stderr, "dice: window %lx top=%.0f ahead=%d chance=%d%% -> %s\n", (unsigned long)(uintptr_t)win, top, m, pct, catches ? "LAND" : "pass");
        }
        if (slot >= 0 && p->dec_st[slot] == 2) continue;      /* let through: drop this surface */
        keep[out++] = *s;
    }
    memcpy(sf, keep, (size_t)out * sizeof *sf); *pns = out;
}

static void flight_physics(Pet *p, int locked, RBStats *st)
{
    if (!p->rb_on) rb_begin_body(p, F_FALL0, p->px, p->py, p->angle, p->vx, p->vy, 0);
    RBody *b = &p->rb[0];
    double saveI = b->inv_I;
    if (locked) {
        double tgt = lround(b->phi / (2 * M_PI)) * 2 * M_PI;           /* nearest upright, never unwinding turns */
        b->phi += rb_clamp((tgt - b->phi) * 0.18, -0.15, 0.15);
        if (fabs(tgt - b->phi) < 0.01) b->phi = tgt;
        b->w = 0; b->inv_I = 0;
    }
    if (p->leave_t > 0) p->leave_t -= FRAME_DT; else p->leave_win = 0;
    RBSurf sf[SF_MAX + 8]; int ns = flight_surfaces(p, sf);
    if (p->leave_win) {                       /* the window he just stepped off cannot grab him back */
        int k = 0;
        for (int i = 0; i < ns; i++) if (!(sf[i].id >= 0 && g_sfwin[sf[i].id] == p->leave_win)) sf[k++] = sf[i];
        ns = k;
    }
    if (!locked) window_dice(p, sf, &ns);
    RBWorld w = g_world;
    if (locked) { w.e = 0; w.mu = 1.0; }
    if (p->limbs) { w.nsub = 6; w.iters = 16; w.e = 0.40 * g_bounce; if (w.e > 0.9) w.e = 0.9; }   /* jointed bodies soak up impacts: solve harder */
    /* a jointed ragdoll hitting something hard: the parts that arrive first are held back by the ones
       still flying in (rigid joints), so the whole body would crumple against the wall instead of
       bouncing. Track the body's overall motion and, after a hard impact, give it back a proper rebound
       (a fraction of the approach speed) as a plain translation -- joints stay intact, and the spin
       and part-by-part tumbling from the pixel-accurate contacts are kept. */
    double V0x = 0, V0y = 0, Mtot = 0;
    RBStats loc; if (!st) st = &loc;
    if (p->limbs && !locked) for (int i = 0; i < p->nrb; i++) { double m = 1.0 / p->rb[i].inv_m; V0x += m * p->rb[i].vx; V0y += m * p->rb[i].vy; Mtot += m; }
    rb_step(p->rb, p->nrb, p->rj, p->limbs ? p->nrj : 0, sf, ns, &w, NULL, FRAME_DT, st);
    if (p->limbs && !locked && Mtot > 0 && st->impact > 450 && fabs(st->hit_ny) < 0.7) {     /* walls and ceiling only: the floor already bounces */
        V0x /= Mtot; V0y /= Mtot;
        double nx = st->hit_nx, ny = st->hit_ny, vn0 = V0x * nx + V0y * ny;
        double V1x = 0, V1y = 0;
        for (int i = 0; i < p->nrb; i++) { double m = 1.0 / p->rb[i].inv_m; V1x += m * p->rb[i].vx; V1y += m * p->rb[i].vy; }
        double vn1 = (V1x * nx + V1y * ny) / Mtot;
        double want = -rb_clamp(0.32 * g_bounce, 0.0, 0.85) * vn0;                         /* e = 0.32 for the body as a whole */
        if (vn0 < -450 && vn1 < want) {
            double d = want - vn1;
            for (int i = 0; i < p->nrb; i++) { p->rb[i].vx += d * nx; p->rb[i].vy += d * ny; }
        }
    }
    b->inv_I = saveI;
    rb_sync_pet(p);
}
/* Turn the whole-body ragdoll into a jointed one: torso, head, two arms, two legs as separate rigid
   bodies (each with its own pixel-accurate outline, mass and inertia) hinged at the neck, shoulders
   and hips. They start exactly where the whole sprite was, so nothing visibly changes at that instant. */
static void limbs_begin(Pet *p)
{
    int pose = sit_body(p) ? 1 : stand_body(p) ? 2 : 0, fi = (p->facing > 0) + 2 * pose;       /* layer set: facing + 2*pose (0 falling, 1 sitting, 2 standing) */
    if (!RAGDOLL_LIMBS || !p->rb_on || !p->lay[fi][L_TORSO] || p->limbs) return;
    double ax, ay, vax, vay; rb_anchor(p, &ax, &ay, &vax, &vay);
    double phi = p->rb[0].phi, w = p->rb[0].w;
    int n = 0;
    for (int l = 0; l < L_COUNT; l++) {
        p->bidx[l] = -1;
        if (!p->lay[fi][l]) continue;
        RBody *b = &p->rb[n];
        rb_borrow_shape(b, &p->part[fi][l]);
        double rx, ry; rot2(phi, b->com_sx - as_x(p), b->com_sy - as_y(p), &rx, &ry);
        b->x = ax + rx; b->y = ay + ry; b->phi = phi; b->w = w;
        b->vx = vax - w * ry; b->vy = vay + w * rx;
        rb_update_world(b); rb_sync_prev(b);
        p->bidx[l] = n++;
    }
    p->nrb = n; p->nrj = 0;
    static const struct { int a, b, j; double lo, hi; } defs[] = {
        { L_TORSO, L_HEAD,     LJ_NECK,    -0.9, 0.9 },
        { L_TORSO, L_ARM_FAR,  LJ_SH_FAR,  -2.8, 2.8 },
        { L_TORSO, L_ARM_NEAR, LJ_SH_NEAR, -2.8, 2.8 },
        { L_TORSO, L_LEG_FAR,  LJ_HIP_FAR, -1.4, 1.4 },
        { L_TORSO, L_LEG_NEAR, LJ_HIP_NEAR,-1.4, 1.4 },
    };
    int sit_free_leg[8] = {0};
    for (unsigned k = 0; k < sizeof defs / sizeof defs[0]; k++) {
        int ia = p->bidx[defs[k].a], ib = p->bidx[defs[k].b];
        if (ia < 0 || ib < 0) continue;
        RBJoint *j = &p->rj[p->nrj++]; memset(j, 0, sizeof *j);
        j->a = ia; j->b = ib;
        double jx = p->jnt[fi][defs[k].j][0], jy = p->jnt[fi][defs[k].j][1];
        j->lax = jx - p->rb[ia].com_sx; j->lay = jy - p->rb[ia].com_sy;
        j->lbx = jx - p->rb[ib].com_sx; j->lby = jy - p->rb[ib].com_sy;
        j->limit = 1; j->lo = defs[k].lo; j->hi = defs[k].hi; j->ref = 0;
        if (pose == 1 && (defs[k].j == LJ_HIP_FAR || defs[k].j == LJ_HIP_NEAR)) {
            /* sitting: the two legs start stacked on top of each other. Let them settle slightly apart
               (a splayed, limp sit) and give them a little push in opposite directions */
            double sgn = (defs[k].j == LJ_HIP_FAR ? 1.0 : -1.0) * (p->facing > 0 ? -1.0 : 1.0);
            j->ref = 0.42 * sgn;
            p->rb[ib].w += 2.2 * sgn;
            j->lo = -2.5; j->hi = 2.5;                      /* full range: free legs, not a stiff sit */
            sit_free_leg[k] = 1;
        }
        double Ia = p->rb[ia].inv_I > 0 ? 1.0 / p->rb[ia].inv_I : 1e9, Ib = p->rb[ib].inv_I > 0 ? 1.0 / p->rb[ib].inv_I : 1e9;
        double Im = Ia < Ib ? Ia : Ib;
        j->k = 3.0 * Im;            /* a faint memory of the flailing pose */
        j->damp = 2.0 * Im;         /* limbs lose energy: no endless wobble */
        if (sit_free_leg[k]) { j->k = 0; j->damp = 0.6 * Im; }     /* sitting legs: no spring at all, just loose */
    }
    p->limbs = 1; p->rb_fi = fi; p->lpose = pose; p->rg_t = 0; p->rd_valid = 0; p->rd_cw = p->rd_ch = 0;
}
static double limb_speed(Pet *p)
{
    double m = 0;
    for (int i = 0; i < p->nrb; i++) { double s = hypot(p->rb[i].vx, p->rb[i].vy) + fabs(p->rb[i].w) * 12.0; if (s > m) m = s; }
    return m;
}

static int hit_is_floor_like(RBStats *st) { return st->touching && st->hit_ny < -0.5; }
static Window hit_window(RBStats *st) { return st->hit_id >= 0 ? g_sfwin[st->hit_id] : 0; }
static int hit_bot(RBStats *st) { return st->hit_id >= 0 ? g_sfbot[st->hit_id] : 0; }
static int job_wall_try(Pet *p);

static void fall_frame(Pet *p)
{
    RBStats st;
    flight_physics(p, 1, &st);
    p->frame = sit_body(p) ? p->rb_frame : F_FALL0;
    if (p->flight == FLIGHT_TARGET && p->tgt_kind == TGT_PLAT && p->tgt_win && p->rb_on && wall_grab_try(p)) return;     /* ran into the wall of his target window */
    if (p->tgt_kind == TGT_WALL && job_wall_try(p)) return;
    if (p->tgt_kind == TGT_HANG && hang_win_try(p)) return;        /* jumped up to a window: grabs its bottom edge */
    if (p->tgt_kind == TGT_HANG && p->vy > 80) { p->tgt_kind = TGT_FLOOR; p->tgt_win = 0; }    /* missed it */
    if (fabs(p->vx) > 50 && fabs(p->angle) < 0.4) p->facing = p->vx < 0 ? -1 : 1;
    if (hit_is_floor_like(&st) && p->vy > -30) {
        double imp = st.impact;
        Window sw = hit_window(&st);
        int sb = hit_bot(&st);
        attach_plat(p, sw, sb);
        p->popping = p->jumping = 0;
        p->py = ground_y(p) - frame_low(p, F_LAND);
        double hardv = p->hop_soft ? 1800.0 : HARD_LANDING;       /* a hop he chose himself is landed on his feet from higher up */
        p->hop_soft = 0;
        if (imp > hardv || fabs(wrap_pi(p->angle)) > 0.45) {
            /* a hard landing: he crumples, topples and tumbles (real rigid-body bounce) */
            p->flight = FLIGHT_TARGET;
            if (sw) { p->tgt_kind = TGT_PLAT; p->tgt_win = sw; p->tgt_bot = sb; } else { p->tgt_kind = TGT_FLOOR; p->tgt_win = 0; }
            p->plat = 0;
            RBody *b = &p->rb[0];
            b->vy = -imp * 0.22; b->vx = p->vx * 0.7 + (rnd(0, 1) ? 1 : -1) * imp * 0.12;
            b->w = (rnd(0, 1) ? 1 : -1) * (1.5 + imp / 700.0);
            p->rest_t = 0;
            set_state(p, ST_RAGDOLL, 0);
            limbs_begin(p);
            say(p, pick(CHARS[p->who].land), 60);
        } else land_soft(p, imp);
        p->frame = F_LAND;
    }
}

static void ragdoll_frame(Pet *p)
{
    RBStats st;
    flight_physics(p, 0, &st);
    p->frame = sit_body(p) ? p->rb_frame : F_FALL0;
    RBody *b = &p->rb[0];
    if (g_debug && getenv("CLOCKWISE_DEBUG_JUMP")) {               /* position glitch detector */
        static double lx_[WHO_COUNT][RB_MAXB], ly_[WHO_COUNT][RB_MAXB], lvx_[WHO_COUNT][RB_MAXB], lvy_[WHO_COUNT][RB_MAXB]; static unsigned lf_[WHO_COUNT];
        int pi = (int)(p - g_pets);
        if (lf_[pi] == g_frame - 1) for (int i = 0; i < p->nrb; i++) {
            double dx = p->rb[i].x - lx_[pi][i], dy = p->rb[i].y - ly_[pi][i];
            double a0 = lvx_[pi][i] * FRAME_DT, a1 = p->rb[i].vx * FRAME_DT, b0 = lvy_[pi][i] * FRAME_DT, b1 = p->rb[i].vy * FRAME_DT;
            double exx = dx < (a0 < a1 ? a0 : a1) ? (a0 < a1 ? a0 : a1) - dx : dx > (a0 > a1 ? a0 : a1) ? dx - (a0 > a1 ? a0 : a1) : 0;
            double exy = dy < (b0 < b1 ? b0 : b1) ? (b0 < b1 ? b0 : b1) - dy : dy > (b0 > b1 ? b0 : b1) ? dy - (b0 > b1 ? b0 : b1) : 0;
            if (hypot(exx, exy) > 6) fprintf(stderr, "JUMP f%u body %d moved %+.1f,%+.1f (v %.0f,%.0f -> %.0f,%.0f; excess %.1f,%.1f) touch=%d hit=%d imp=%.0f\n", g_frame, i, dx, dy, lvx_[pi][i], lvy_[pi][i], p->rb[i].vx, p->rb[i].vy, exx, exy, st.touching, st.hit_id, st.impact);
        }
        for (int i = 0; i < p->nrb; i++) { lx_[pi][i] = p->rb[i].x; ly_[pi][i] = p->rb[i].y; lvx_[pi][i] = p->rb[i].vx; lvy_[pi][i] = p->rb[i].vy; }
        lf_[pi] = g_frame;
    }
    double speed = p->limbs ? limb_speed(p) : hypot(b->vx, b->vy), spin = p->limbs ? 0 : fabs(b->w);
    if (g_debug && p->limbs && getenv("CLOCKWISE_DEBUG_WALL")) {
        int nearwall = 0; for (int i = 0; i < p->nrb; i++) if (p->rb[i].x < p->work_l + 140 || p->rb[i].x > p->work_r - 140) nearwall = 1;
        if (nearwall) {
            fprintf(stderr, "W f%u imp=%.0f hit=%d |", g_frame, st.impact, st.hit_id);
            for (int l = 0; l < L_COUNT; l++) if (p->bidx[l] >= 0) { RBody *q = &p->rb[p->bidx[l]]; fprintf(stderr, " %d:x%.0f vx%.0f", l, q->x, q->vx); }
            fprintf(stderr, "\n");
        }
    }
    if (g_debug && ((int)lround(p->pt * 60)) % 6 == 0)
        fprintf(stderr, "[f%u] ragdoll t=%.2f anchor=%.0f,%.0f v=%.0f,%.0f w=%.2f phi=%.2f touch=%d imp=%.0f hit=%d\n", g_frame, p->pt, p->px, p->py, b->vx, b->vy, b->w, b->phi, st.touching, st.impact, st.hit_id);
    if (st.touching && speed < 90 && spin < 2.5)         /* rolling resistance */
        for (int i = 0; i < p->nrb; i++) { p->rb[i].vx *= 0.93; p->rb[i].vy *= 0.93; p->rb[i].w *= 0.90; }
    if (st.touching && speed < (p->limbs ? 40 : 22) && spin < 0.5) p->rest_t += FRAME_DT; else p->rest_t = 0;
    if (st.impact > 650 && p->pt > 0.15 && p->b_life <= 0 && rnd(0, 3) == 0) say(p, pick(CHARS[p->who].land), 50);
    if (p->dead) {                                       /* down: he stays down (a pool spreads under him) */
        if (p->rest_t > 0.45 && st.touching) {
            double mnx, mny, mxx, mxy; body_box(p, &mnx, &mny, &mxx, &mxy);
            p->dead_on = st.hit_ny < -0.5 ? hit_window(&st) : 0; p->plat_bot = hit_bot(&st);
            p->pool_x = p->rb[0].x; p->pool_y = mxy; p->dead_rest = 1;
        } else if (p->rest_t <= 0) p->dead_rest = 0;
        return;
    }
    if (p->rest_t > 0.45 || (g_gscale > 0 && p->pt > 14.0)) {
        /* lying still: get up on whatever he is lying on */
        Window sw = st.touching && st.hit_ny < -0.5 ? hit_window(&st) : 0;
        {   /* never teleport: stand up only on something he is really lying on */
            double mnx, mny, mxx, mxy; body_box(p, &mnx, &mny, &mxx, &mxy);
            if (sw) { int wl, wt, pwl, pwt; if (!live_get(sw, hit_bot(&st), &wl, &wt, &pwl, &pwt) || b->y > wt + 8 * p->s) sw = 0; }
            if (!sw && mxy < p->work_b - 40 * p->s && p->pt < 20.0) { p->rest_t = 0; return; }
        }
        if (sit_body(p) && !p->limbs) { rb_switch_frame(p, F_FALL0); b = &p->rb[0]; }
        p->rd_phi0 = b->phi; p->rd_ax = p->px;
        attach_plat(p, sw, hit_bot(&st));
        p->vx = p->vy = 0; p->rg_t = 0;
        set_state(p, ST_GETUP, 0);
        if (rnd(0, 1)) say(p, pick(CHARS[p->who].getup), 55);
    }
}

static void getup_frame(Pet *p)
{
    if (p->limbs) {
        /* the limbs gather back into the standing sprite's arrangement (torso stays put) before he rises */
        p->rg_t += FRAME_DT;
        double phi = p->rd_phi0, gy = ground_y(p);
        double Ax = p->rd_ax, Ay = gy - hull_bottom(p, p->lpose == 1 ? F_SIT : p->lpose == 2 ? F_STAND : F_FALL0, -phi);
        for (int i = 0; i < p->nrb; i++) {
            RBody *b = &p->rb[i];
            double rx, ry; rot2(phi, b->com_sx - as_x(p), b->com_sy - as_y(p), &rx, &ry);
            double dphi = wrap_pi(phi - b->phi);
            b->x += (Ax + rx - b->x) * 0.22; b->y += (Ay + ry - b->y) * 0.22; b->phi += dphi * 0.22;
            b->vx = b->vy = b->w = 0;
            rb_update_world(b);
        }
        p->px = Ax; p->py = Ay; p->angle = -phi;
        if (p->rg_t < 0.42) return;
        for (int i = 0; i < p->nrb; i++) {            /* snap the last sliver and hand over to the whole sprite */
            RBody *b = &p->rb[i]; double rx, ry; rot2(phi, b->com_sx - as_x(p), b->com_sy - as_y(p), &rx, &ry);
            b->x = Ax + rx; b->y = Ay + ry; b->phi = phi;
        }
        p->limbs = 0; p->angle = -phi; p->px = Ax; p->py = Ay; p->pt = 0; p->pv_valid = 0;
        return;
    }
    const double T = 0.75;
    double t = clampd(p->pt / T, 0, 1), ease = t * t * (3 - 2 * t);
    double th0 = -p->rd_phi0, tg = lround(th0 / (2 * M_PI)) * 2 * M_PI;
    p->angle = th0 + (tg - th0) * ease; p->angvel = 0;
    p->frame = ease < 0.7 ? F_FALL0 : (p->blink_t ? F_STAND_BLINK : F_STAND);
    double gy = ground_y(p);
    double hb = hull_bottom(p, F_FALL0, p->angle);
    p->px = p->rd_ax; p->hop = 0;
    p->py = gy - (hb * (1 - ease) + frame_low(p, F_STAND) * ease);
    if (p->plat) ride_platform(p);
    if (t >= 1) {
        p->angle = 0; p->angvel = 0; p->vx = p->vy = 0; p->rb_on = 0;
        set_state(p, ST_STAND, rnd(50, 110));
        if (p->b_life <= 0 && p->plat && rnd(0, 2) == 0) say(p, pick(CHARS[p->who].window), 60);
        if (p->was_thrown) {                         /* someone comes over to check on him */
            p->was_thrown = 0;
            int c[WHO_COUNT], n = 0;
            for (int i = 0; i < WHO_COUNT; i++)
                if (&g_pets[i] != p && idle_for_company(&g_pets[i]) && g_pets[i].plat == p->plat) c[n++] = i;
            if (n && rnd(0, 99) < 55) go_hang_out(&g_pets[c[rand() % n]], p->who, IT_COMFORT);
        }
    }
}

/* ------------------------------------------------------------------ drag / throw */
/* hold point: exactly where the user grabbed. Whole-body mode pins body 0 at that spot of the sprite;
   limb mode pins the grabbed part (head, torso, or the limb at the matching distance along it). */
static void drag_limbs_on(Pet *p);
static int limb_joint(int l)
{ return l == L_ARM_FAR ? LJ_SH_FAR : l == L_ARM_NEAR ? LJ_SH_NEAR : l == L_LEG_FAR ? LJ_HIP_FAR : LJ_HIP_NEAR; }
static void pin_setup(Pet *p)
{
    int fi = p->facing > 0, lf = p->limbs ? p->rb_fi : fi, hf = p->lpose == 1 ? F_SIT : p->lpose == 2 ? F_STAND : F_FALL0;
    p->pin.freq = 40; p->pin.zeta = 1.0; p->pin.max_f = 1e9;   /* very stiff; drag_frame then snaps the rest of the way */
    int bfr = p->rb_on ? p->rb_frame : F_DANGLE2;
    double hx = FS(p)->head[fi][bfr][0] * 0.1 * p->s, hy = FS(p)->head[fi][bfr][1] * 0.1 * p->s;
    if (p->limbs) {
        int l = (p->grab_kind == 2 || p->grab_kind == 3) ? p->grab_limb : p->grab_kind == 1 ? L_TORSO : L_HEAD;
        if (p->bidx[l] < 0) l = L_TORSO;
        RBody *b = &p->rb[p->bidx[l]];
        p->pin.body = p->bidx[l];
        if (p->grab_kind == 3) {                     /* grabbed a specific part of the sitting pose: that exact point of it */
            p->pin.lx = p->grab_sx - b->com_sx; p->pin.ly = p->grab_sy - b->com_sy;
        } else if (l == L_HEAD) {
            p->pin.lx = FS(p)->head[lf & 1][hf][0] * 0.1 * p->s + (p->grab_sx - p->grab_hx) - b->com_sx;
            p->pin.ly = FS(p)->head[lf & 1][hf][1] * 0.1 * p->s + (p->grab_sy - p->grab_hy) - b->com_sy;
        } else if (l == L_TORSO) {
            p->pin.lx = p->grab_sx - b->com_sx; p->pin.ly = p->grab_sy - b->com_sy;
        } else {                                     /* along the limb: joint -> tip, at the grabbed fraction */
            double jx = p->jnt[lf][limb_joint(l)][0] - b->com_sx, jy = p->jnt[lf][limb_joint(l)][1] - b->com_sy;
            double tx = jx, ty = jy, best = -1;
            for (int k = 0; k < b->n; k++) {
                double d = (b->lx[k] - jx) * (b->lx[k] - jx) + (b->ly[k] - jy) * (b->ly[k] - jy);
                if (d > best) { best = d; tx = b->lx[k]; ty = b->ly[k]; }
            }
            p->pin.lx = jx + p->grab_t * (tx - jx); p->pin.ly = jy + p->grab_t * (ty - jy);
        }
    } else {
        RBody *b = &p->rb[0];
        p->pin.body = 0;
        if (p->grab_kind == 0) { p->pin.lx = hx + (p->grab_sx - p->grab_hx) - b->com_sx; p->pin.ly = hy + (p->grab_sy - p->grab_hy) - b->com_sy; }
        else { p->pin.lx = p->grab_sx - b->com_sx; p->pin.ly = p->grab_sy - b->com_sy; }
    }
}

/* what did the press land on? (pose-independent proportions: head circle, legs low, arms out to the side) */
static void classify_grab(Pet *p, double wx, double wy)
{
    int fi = p->facing > 0;
    double dx = wx - p->px, dy = wy - (p->py + p->hop), c = cos(p->angle), sn = sin(p->angle);
    double sx = dx * c - dy * sn + as_x(p), sy = dx * sn + dy * c + as_y(p);
    double hx = FS(p)->head[fi][TBL(p->frame)][0] * 0.1 * p->s, hy = FS(p)->head[fi][TBL(p->frame)][1] * 0.1 * p->s;
    double hr = FS(p)->head_r10 * 0.1 * p->s * 1.15, span = as_y(p) - hy; if (span < 1) span = 1;
    double u = (sy - hy) / span, v = fabs(sx - hx) / span;
    p->grab_sx = sx; p->grab_sy = sy; p->grab_hx = hx; p->grab_hy = hy; p->grab_both = 0;
    int near_side = (sx - hx) * (fi ? 1 : -1) >= 0;
    if ((sx - hx) * (sx - hx) + (sy - hy) * (sy - hy) < hr * hr) { p->grab_kind = 0; return; }
    if (u > 0.60) { p->grab_kind = 2; p->grab_limb = near_side ? L_LEG_NEAR : L_LEG_FAR; p->grab_t = rb_clamp((u - 0.55) / 0.45, 0.25, 1.0); }
    else if (v > 0.14 && u > 0.12) { p->grab_kind = 2; p->grab_limb = near_side ? L_ARM_NEAR : L_ARM_FAR; p->grab_t = rb_clamp((u - 0.15) / 0.45, 0.25, 1.0); }
    else p->grab_kind = 1;
    if (p->grab_kind == 2 && !p->lay[fi][p->grab_limb]) p->grab_kind = 1;      /* this character has no such limb */
    if (p->grab_kind == 2 && (p->grab_limb == L_LEG_NEAR || p->grab_limb == L_LEG_FAR) && v < 0.07 &&
        p->lay[fi][L_LEG_NEAR] && p->lay[fi][L_LEG_FAR]) p->grab_both = 1;      /* right between the legs: holds both */
}

/* caught in mid-air: no pose change and no waiting -- he is held right where the cursor touched him,
   keeping the (limp or stiff) body he had and whatever motion he had */
static void catch_in_air(Pet *p)
{
    p->dragging = 1; p->popping = p->jumping = 0;
    int bi = 0, bk = 0; double best = 1e18;
    for (int i = 0; i < p->nrb; i++) {
        RBody *b = &p->rb[i];
        for (int k = 0; k < b->n; k++) {
            double d = (b->wx[k] - p->down_x) * (b->wx[k] - p->down_x) + (b->wy[k] - p->down_y) * (b->wy[k] - p->down_y);
            if (d < best) { best = d; bi = i; bk = k; }
        }
    }
    RBody *b = &p->rb[bi];
    double dx = p->down_x - b->x, dy = p->down_y - b->y, c = cos(b->phi), s = sin(b->phi);
    double lx = dx * c + dy * s, ly = -dx * s + dy * c;
    if (best > 36) { lx = b->lx[bk]; ly = b->ly[bk]; }                 /* off the body: nearest point on it */
    p->pin.body = bi; p->pin.lx = lx; p->pin.ly = ly;
    p->pin.freq = 40; p->pin.zeta = 1.0; p->pin.max_f = 1e9;
    p->weld_on = 0; p->grab_both = 0; p->calm_t = 0; p->hang_phase = 0;
    p->grab_kind = 1; p->grab_sx = lx + b->com_sx; p->grab_sy = ly + b->com_sy;
    p->grab_hx = FS(p)->head[p->facing > 0][p->rb_frame][0] * 0.1 * p->s; p->grab_hy = FS(p)->head[p->facing > 0][p->rb_frame][1] * 0.1 * p->s;
    if (p->limbs) { p->grab_kind = 2; for (int l = 0; l < L_COUNT; l++) if (p->bidx[l] == bi) p->grab_limb = l; }
    p->plat = 0; p->gvy = 0; p->hop = 0; p->flight = FLIGHT_ANY; p->tgt_kind = TGT_NONE; p->tgt_win = 0;
    int cx, cy; pointer_pos(&cx, &cy);
    p->pin.tx = cx; p->pin.ty = cy;
    set_state(p, ST_DRAG, 0);
    if (p->b_life <= 0 && rnd(0, 99) < 50) say(p, pick(CHARS[p->who].drag), 60);
}

static int stretch_hold(Pet *p);
static void begin_drag(Pet *p)
{
    if (stretch_hold(p)) return;
    evil_touch(p);
    if (p->rb_on && (p->st == ST_FALL || p->st == ST_RAGDOLL || p->st == ST_WHANG || p->st == ST_EDGE)) { catch_in_air(p); return; }
    p->dragging = 1;
    p->popping = p->jumping = 0;
    classify_grab(p, p->down_x, p->down_y);          /* before the pose changes */
    int sit_frame = p->st == ST_SIT ? p->frame : -1;  /* grabbed while sitting: keep that pose */
    if (sit_frame >= 0) p->grab_kind = 1;
    double sit_gx = p->grab_sx, sit_gy = p->grab_sy;
    double ax = p->px, ay = p->py + p->hop, vax = 0, vay = 0, th = p->angle, w = 0;
    if (p->rb_on) { rb_anchor(p, &ax, &ay, &vax, &vay); th = -p->rb[0].phi; w = p->rb[0].w; }
    p->hang_phase = 0;
    p->plat = 0; p->gvy = 0; p->hop = 0;
    p->flight = FLIGHT_ANY; p->tgt_kind = TGT_NONE; p->tgt_win = 0;
    int keep_stand = sit_frame < 0 && !p->rb_on && on_ground(p);          /* picked up off his feet: he keeps the standing pose */
    rb_begin_body(p, sit_frame >= 0 ? sit_frame : keep_stand ? F_STAND : F_DANGLE2, ax, ay, th, vax, vay, w);
    p->calm_t = 0;
    if (sit_frame >= 0) {
        /* he stays sitting, but limp: torso, head, arms and legs are separate bodies starting in the sitting
           arrangement; the grab is on whichever part is under the cursor (pixel-exact) */
        limbs_begin(p);
        if (p->limbs) {
            int fl = p->rb_fi, best = -1;
            for (int l = L_COUNT - 1; l >= 0; l--) {          /* front-most part first */
                if (!p->lay[fl][l]) continue;
                int ix = (int)floor(sit_gx), iy = (int)floor(sit_gy);
                if (ix < 0 || ix >= p->fw || iy < 0 || iy >= p->fh) continue;
                if ((p->lay[fl][l][(size_t)iy * p->fw + ix] >> 24) > 60) { best = l; break; }
            }
            if (best < 0) best = L_TORSO;                      /* between parts: the torso */
            p->grab_kind = 3; p->grab_limb = best; p->grab_sx = sit_gx; p->grab_sy = sit_gy;
        }
    }
    pin_setup(p);
    int cx, cy; pointer_pos(&cx, &cy);
    p->pin.tx = cx; p->pin.ty = cy;
    set_state(p, ST_DRAG, 0);
    p->frame = p->rb_frame;
    if (g_debug) fprintf(stderr, "grab kind=%d limb=%d both=%d t=%.2f at %d,%d\n", p->grab_kind, p->grab_limb, p->grab_both, p->grab_t, p->down_x, p->down_y);
    if (p->grab_kind == 2) drag_limbs_on(p);         /* grabbed by a limb: limp from the start */
    if (rnd(0, 99) < 40) say(p, pick(CHARS[p->who].drag), 60);
}

/* limp but hanging like he stood: arms and legs straight down from the torso (the limb art is the
   flailing pose, so each limb is rotated about its joint to point down; its spring rests there) */
static void limbs_hang_pose(Pet *p)
{
    int fi = p->rb_fi, ti = p->bidx[L_TORSO];
    if (ti < 0) return;
    RBody *T = &p->rb[ti];
    static const int ls[4] = { L_ARM_FAR, L_ARM_NEAR, L_LEG_FAR, L_LEG_NEAR };
    for (int q = 0; q < 4; q++) {
        int l = ls[q], bi = p->bidx[l]; if (bi < 0) continue;
        RBJoint *J = NULL; for (int k = 0; k < p->nrj; k++) if (p->rj[k].b == bi) J = &p->rj[k];
        if (!J) continue;
        RBody *B = &p->rb[bi];
        double jx = p->jnt[fi][limb_joint(l)][0], jy = p->jnt[fi][limb_joint(l)][1];
        double lx = jx - B->com_sx, ly = jy - B->com_sy, tx = lx, ty = ly, best = -1;
        for (int k = 0; k < B->n; k++) { double d = (B->lx[k] - lx) * (B->lx[k] - lx) + (B->ly[k] - ly) * (B->ly[k] - ly); if (d > best) { best = d; tx = B->lx[k]; ty = B->ly[k]; } }
        double a = M_PI / 2 - atan2(ty - ly, tx - lx);
        while (a > M_PI) a -= 2 * M_PI; while (a < -M_PI) a += 2 * M_PI;
        double lim = J->hi - 0.05; a = rb_clamp(a, -lim, lim);
        double rx, ry; rot2(T->phi, jx - T->com_sx, jy - T->com_sy, &rx, &ry);
        double Jx = T->x + rx, Jy = T->y + ry;
        B->phi = T->phi + a;
        double cx_, cy_; rot2(B->phi, B->com_sx - jx, B->com_sy - jy, &cx_, &cy_);
        B->x = Jx + cx_; B->y = Jy + cy_;
        B->vx = T->vx - T->w * ry; B->vy = T->vy + T->w * rx; B->w = T->w;
        rb_update_world(B); rb_sync_prev(B);
        J->ref = a;
    }
}
/* swung hard enough: he goes limp (torso/head/arms/legs separate), still held by the head */
static void drag_limbs_on(Pet *p)
{
    if (!RAGDOLL_LIMBS || p->limbs) return;
    p->hang_phase = 0;
    if (!stand_body(p) && !sit_body(p)) rb_switch_frame(p, F_FALL0);
    limbs_begin(p);
    if (!p->limbs) { pin_setup(p); return; }
    if (p->lpose == 0) limbs_hang_pose(p);          /* the standing / sitting layers already ARE the pose he was in */
    pin_setup(p);
    p->weld_on = 0;
    if (p->grab_kind == 2 && p->grab_both && p->nrj < RB_MAXJ) {       /* grabbed between the legs: both are held */
        int ia = p->pin.body, ib = p->bidx[p->grab_limb == L_LEG_NEAR ? L_LEG_FAR : L_LEG_NEAR];
        if (ib >= 0 && ia >= 0 && ia != ib) {
            RBody *A = &p->rb[ia], *B = &p->rb[ib];
            double wx, wy; rb_local_to_world(A, p->pin.lx, p->pin.ly, &wx, &wy);
            double dx = wx - B->x, dy = wy - B->y, c = cos(B->phi), s = sin(B->phi);
            RBJoint *j = &p->rj[p->nrj++]; memset(j, 0, sizeof *j);
            j->a = ia; j->b = ib; j->lax = p->pin.lx; j->lay = p->pin.ly;
            j->lbx = dx * c + dy * s; j->lby = -dx * s + dy * c;
            j->limit = 1; j->lo = -0.03; j->hi = 0.03; j->ref = B->phi - A->phi;
            p->weld_on = 1;
        }
    }
    p->calm_t = 0;
    if (p->b_life <= 0 && rnd(0, 1)) say(p, pick(CHARS[p->who].drag), 55);
}
/* the swinging died down: pull himself together and just dangle again */
static void drag_limbs_off(Pet *p)
{
    p->weld_on = 0;
    double ax, ay, vax, vay; rb_anchor(p, &ax, &ay, &vax, &vay);
    double th = -p->rb[0].phi, w = p->rb[0].w;
    rb_begin_body(p, p->lpose == 2 ? F_STAND : F_DANGLE2, ax, ay, th, vax, vay, w);
    pin_setup(p);
}

/* held limp for a while and nearly still: he gets his act together, swings up and grabs the cursor with
   his hands, then hangs from it by his arms (so a drop from there is a controlled one) */
static void hang_begin(Pet *p)
{
    int fi = p->rb_fi;
    int an = p->bidx[L_ARM_NEAR], af = p->bidx[L_ARM_FAR], ti = p->bidx[L_TORSO];
    if (an < 0 || ti < 0) { p->calm_t = -1e9; return; }           /* this character cannot hang by its arms */
    if (p->weld_on) { if (p->nrj > 0) p->nrj--; p->weld_on = 0; } /* let go of both legs */
    /* arms rest pointing up (spring) and the near hand is what the cursor holds */
    double ftx = 0, fty = 0;
    for (int q = 0; q < 2; q++) {
        int l = q ? L_ARM_FAR : L_ARM_NEAR, bi = q ? af : an; if (bi < 0) continue;
        RBJoint *J = NULL; for (int k = 0; k < p->nrj; k++) if (p->rj[k].b == bi && p->rj[k].a == ti) J = &p->rj[k];
        RBody *B = &p->rb[bi];
        double jx = p->jnt[fi][limb_joint(l)][0] - B->com_sx, jy = p->jnt[fi][limb_joint(l)][1] - B->com_sy, tx = jx, ty = jy, best = -1;
        for (int k = 0; k < B->n; k++) { double d = (B->lx[k] - jx) * (B->lx[k] - jx) + (B->ly[k] - jy) * (B->ly[k] - jy); if (d > best) { best = d; tx = B->lx[k]; ty = B->ly[k]; } }
        if (q == 0) { p->pin.body = bi; p->pin.lx = tx; p->pin.ly = ty; }          /* the hand tip */
        else { ftx = tx; fty = ty; }
        if (J) {
            double a = -M_PI / 2 - atan2(ty - jy, tx - jx);
            while (a > M_PI) a -= 2 * M_PI; while (a < -M_PI) a += 2 * M_PI;
            double Ia = 1.0 / p->rb[ti].inv_I, Ib = 1.0 / B->inv_I, Im = Ia < Ib ? Ia : Ib;
            J->ref = a; J->lo = -1.2; J->hi = 1.2; J->k = 14.0 * Im; J->damp = 3.0 * Im;
        }
    }
    p->hang_fx = ftx; p->hang_fy = fty;          /* far hand tip (body-local): welded to the near hand once the arms are up */
    /* legs hang neatly instead of flopping */
    for (int q = 0; q < 2; q++) {
        int bi = q ? p->bidx[L_LEG_NEAR] : p->bidx[L_LEG_FAR]; if (bi < 0) continue;
        for (int k = 0; k < p->nrj; k++) if (p->rj[k].b == bi && p->rj[k].a == ti) {
            double Ia = 1.0 / p->rb[ti].inv_I, Ib = 1.0 / p->rb[bi].inv_I, Im = Ia < Ib ? Ia : Ib;
            p->rj[k].k = 9.0 * Im; p->rj[k].damp = 4.0 * Im;
        }
    }
    p->hang_phase = 1; p->hang_t = 0;
    if (p->b_life <= 0) say(p, pick(CHARS[p->who].drag), 60);
}

/* his hands have reached the cursor: he stops being a rag. Both arms are locked up on the cursor, the legs hang
   straight and only sway a little, the neck is firm: he hangs as one steady figure, swinging gently like a
   pendulum and settling. Swing him hard and he goes limp again; let go and he drops in a controlled way. */
static void hang_settle(Pet *p)
{
    int ti = p->bidx[L_TORSO];
    p->hang_phase = 2;
    if (ti < 0) return;
    for (int k = 0; k < p->nrj; k++) {
        RBJoint *J = &p->rj[k]; if (J->a != ti) continue;
        int arm = (J->b == p->bidx[L_ARM_NEAR] || J->b == p->bidx[L_ARM_FAR]);
        int leg = (J->b == p->bidx[L_LEG_NEAR] || J->b == p->bidx[L_LEG_FAR]);
        double Ia = 1.0 / p->rb[ti].inv_I, Ib = 1.0 / p->rb[J->b].inv_I, Im = Ia < Ib ? Ia : Ib;
        if (arm) { J->lo = -0.06; J->hi = 0.06; J->k = 30.0 * Im; J->damp = 8.0 * Im; }
        else if (leg) { J->lo = -0.28; J->hi = 0.28; J->k = 12.0 * Im; J->damp = 5.0 * Im; }
        else { J->lo = -0.18; J->hi = 0.18; J->k = 12.0 * Im; J->damp = 5.0 * Im; }          /* neck */
    }
}

#ifdef CW_ROPE
#ifdef CW_ROPE_RASTER
/* paints one rope (n points, screen coordinates) into a premultiplied ARGB buffer whose top-left is screen (ox,oy) */
static void rope_over(uint32_t *px, int W, int H, int x, int y, double cov, int r, int g, int b)
{
    if (x < 0 || y < 0 || x >= W || y >= H || cov <= 0) return;
    if (cov > 1) cov = 1;
    uint32_t d = px[(size_t)y * W + x];
    double ia = 1.0 - cov;
    int da = (int)(d >> 24), dr = (int)((d >> 16) & 255), dg = (int)((d >> 8) & 255), db = (int)(d & 255);
    int na = (int)(cov * 255 + da * ia + 0.5), nr = (int)(r * cov + dr * ia + 0.5), ng = (int)(g * cov + dg * ia + 0.5), nb = (int)(b * cov + db * ia + 0.5);
    if (na > 255) na = 255;
    px[(size_t)y * W + x] = ((uint32_t)na << 24) | ((uint32_t)nr << 16) | ((uint32_t)ng << 8) | (uint32_t)nb;
}
static void rope_paint(uint32_t *px, int W, int H, int ox, int oy, const int *xy, int n, int id)
{
    if (id >= WHO_COUNT + FX_BEAMS) {                                    /* dust */
        for (int k = 0; k < n; k++) for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++)
            rope_over(px, W, H, xy[k * 2] - ox + x, xy[k * 2 + 1] - oy + y, 2.4 - sqrt((double)(x * x + y * y)), 150, 132, 112);
        return;
    }
    int beam = id >= WHO_COUNT;
    for (int pass = 0; pass < 2; pass++) {
        double rad = pass == 0 ? 3.2 : (beam ? 1.3 : 2.0); int cr = beam ? 255 : pass == 0 ? 59 : 199, cg = beam ? (pass ? 225 : 20) : pass == 0 ? 41 : 154, cb = beam ? (pass ? 215 : 20) : pass == 0 ? 20 : 82;
        for (int k = 0; k + 1 < n; k++) {
            double ax = xy[k * 2] - ox, ay = xy[k * 2 + 1] - oy, bx = xy[k * 2 + 2] - ox, by = xy[k * 2 + 3] - oy;
            int x0 = (int)floor(fmin(ax, bx) - rad - 1), x1 = (int)ceil(fmax(ax, bx) + rad + 1), y0 = (int)floor(fmin(ay, by) - rad - 1), y1 = (int)ceil(fmax(ay, by) + rad + 1);
            double dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy;
            for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
                double t = l2 > 0 ? ((x + 0.5 - ax) * dx + (y + 0.5 - ay) * dy) / l2 : 0; if (t < 0) t = 0; if (t > 1) t = 1;
                double ex = ax + dx * t - (x + 0.5), ey = ay + dy * t - (y + 0.5);
                rope_over(px, W, H, x, y, rad + 0.5 - sqrt(ex * ex + ey * ey), cr, cg, cb);
            }
        }
    }
    if (beam) return;
    double hx = xy[0] - ox, hy = xy[1] - oy;                              /* the hook on the cursor end */
    for (int y = (int)hy - 7; y <= (int)hy + 7; y++) for (int x = (int)hx - 7; x <= (int)hx + 7; x++) {
        double d = sqrt((x + 0.5 - hx) * (x + 0.5 - hx) + (y + 0.5 - hy) * (y + 0.5 - hy));
        rope_over(px, W, H, x, y, 5.5 - d, 59, 41, 20); rope_over(px, W, H, x, y, 4.2 - d, 199, 154, 82);
    }
}
typedef struct { int n; int xy[ROPE_N * 2]; } RopeDraw;
static RopeDraw g_rd[ROPE_IDS];
/* the bounding box of everything to draw (false: nothing) */
static int rope_bbox(int *bx0, int *by0, int *bx1, int *by1)
{
    int any = 0;
    for (int i = 0; i < ROPE_IDS; i++) for (int k = 0; k < g_rd[i].n; k++) {
        int x = g_rd[i].xy[k * 2], y = g_rd[i].xy[k * 2 + 1];
        if (!any) { *bx0 = *bx1 = x; *by0 = *by1 = y; any = 1; }
        if (x < *bx0) *bx0 = x; if (x > *bx1) *bx1 = x; if (y < *by0) *by0 = y; if (y > *by1) *by1 = y;
    }
    if (any) { *bx0 -= 12; *by0 -= 12; *bx1 += 12; *by1 += 12; }
    return any;
}
static void rope_store(int id, const int *xy, int n)
{
    if (id < 0 || id >= ROPE_IDS) return;
    g_rd[id].n = n > ROPE_N ? ROPE_N : n;
    if (n) memcpy(g_rd[id].xy, xy, (size_t)g_rd[id].n * 2 * sizeof(int));
}
#endif
static void rope_detach(Pet *p);
static void plat_rope(int id, const int *xy, int n);      /* front-end: draw / clear friend id's rope (id -1: batch done) */
static int g_rope_k = 2;                                   /* chosen rope length */
static const double ROPE_MULT[ROPE_LENS] = { 0.45, 0.7, 1.0, 1.6, 2.4 };
static const wchar_t *ROPE_LEN_NAME[ROPE_LENS] = { L"Tiny", L"Short", L"Medium", L"Long", L"Very long" };
static int g_rope_cx, g_rope_cy;        /* where the menu was opened (the rope hangs from there) */
static double stand_height(Pet *p);
static void end_drag(Pet *p);
/* ------------------------------------------------------------------ a rope from the cursor
   The pet is held by the ordinary drag pin, but the pin's target is only a point on the rope's reach: while the rope is
   slack he is free (he falls and swings), once it is taut the pin pulls him back onto a circle round the cursor, so
   moving the mouse swings him like a weight on a string. The rope itself is just a chain drawn between the two ends. */
static void rope_anchor(Pet *p, double *ax, double *ay)
{
    RBody *pb = &p->rb[p->pin.body];
    rb_local_to_world(pb, p->pin.lx, p->pin.ly, ax, ay);
}
static void rope_sim(Pet *p, double cx, double cy, double ax, double ay)
{
    int n = ROPE_N; double seg = p->rope_len / (n - 1), dt2 = FRAME_DT * FRAME_DT * 2600.0;
    if (!p->rope_init) {
        for (int i = 0; i < n; i++) { double t = i / (double)(n - 1); p->rope_x[i] = p->rope_ox[i] = cx + (ax - cx) * t; p->rope_y[i] = p->rope_oy[i] = cy + (ay - cy) * t; }
        p->rope_init = 1;
    }
    for (int i = 1; i < n - 1; i++) {
        double vx = (p->rope_x[i] - p->rope_ox[i]) * 0.985, vy = (p->rope_y[i] - p->rope_oy[i]) * 0.985;
        p->rope_ox[i] = p->rope_x[i]; p->rope_oy[i] = p->rope_y[i];
        p->rope_x[i] += vx; p->rope_y[i] += vy + dt2;
    }
    for (int it = 0; it < 12; it++) {
        p->rope_x[0] = cx; p->rope_y[0] = cy; p->rope_x[n - 1] = ax; p->rope_y[n - 1] = ay;
        for (int i = 0; i < n - 1; i++) {
            double dx = p->rope_x[i + 1] - p->rope_x[i], dy = p->rope_y[i + 1] - p->rope_y[i], d = hypot(dx, dy);
            if (d < 1e-6) continue;
            double k = (d - seg) / d * 0.5;
            if (i > 0) { p->rope_x[i] += dx * k; p->rope_y[i] += dy * k; }
            if (i + 1 < n - 1) { p->rope_x[i + 1] -= dx * k; p->rope_y[i + 1] -= dy * k; }
        }
    }
    p->rope_x[0] = cx; p->rope_y[0] = cy; p->rope_x[n - 1] = ax; p->rope_y[n - 1] = ay;
}
static void rope_attach(Pet *p, double len)
{
    if (!p->alive || p->dead || p->rope || p->st == ST_BYE || (p->rb_on && p->st == ST_WHANG)) return;
    if (p->dragging) return;
    end_inter(p);
    p->walk_follow = 0; p->walk_to = -1; p->pending = 0; p->climb_kind = 0;
    p->down_x = (int)lround(p->px); p->down_y = (int)lround(p->py - stand_height(p) * 0.5); p->pressed = 0;
    begin_drag(p);
    p->cg = 0; p->rope = 1; p->rope_base = len; p->rope_len = len * ROPE_MULT[g_rope_k]; p->rope_init = 0; p->rope_cx = g_rope_cx; p->rope_cy = g_rope_cy;
    if (!p->limbs) drag_limbs_on(p);
}
static void rope_note_click(void) { pointer_pos(&g_rope_cx, &g_rope_cy); }
/* the R key: tie the friend you are holding to a rope that hangs from the spot you hold him at (again: untie) */
static void rope_key(void)
{
    static unsigned last_f; if (g_frame - last_f < 20 && last_f) return; last_f = g_frame;      /* (two key detectors may both see one press) */
    for (int i = 0; i < WHO_COUNT; i++) {
        Pet *p = &g_pets[i];
        if (!p->alive || !p->pressed || !p->dragging || p->cg == 1) continue;
        if (p->rope) { rope_detach(p); return; }
        int cx, cy; pointer_pos(&cx, &cy);
        p->rope = 1; p->rope_base = 170 * p->s; p->rope_len = p->rope_base * ROPE_MULT[g_rope_k]; p->rope_init = 0; p->rope_cx = cx; p->rope_cy = cy; p->rope_slack = 1;
        if (!p->limbs) drag_limbs_on(p);
        say(p, L"Tied on!", 50);
        return;
    }
}
static void rope_detach(Pet *p) { if (p->alive && p->rope) { p->rope = 0; end_drag(p); } }
#endif

static void drag_frame(Pet *p)
{
    int cx, cy;
    if (p->st == ST_WHANG || p->st == ST_EDGE) { cx = (int)lround(p->tg_x); cy = (int)lround(p->tg_y); }     /* scripted: the "cursor" is the ledge */
    else pointer_pos(&cx, &cy);
#ifdef CW_ROPE
    if (p->rope && p->st == ST_DRAG) {
        double ax, ay, dx, dy, d, tx, ty;
        pointer_pos(&cx, &cy);
        if (p->rope_init) { double k = 1.0 / FRAME_DT; p->rope_vx = p->rope_vx * 0.5 + 0.5 * (cx - p->rope_cx) * k; p->rope_vy = p->rope_vy * 0.5 + 0.5 * (cy - p->rope_cy) * k; }
        else p->rope_vx = p->rope_vy = 0;
        p->rope_cx = cx; p->rope_cy = cy;                                   /* the rope is tied to the cursor and follows it */
        rope_anchor(p, &ax, &ay);
        dx = ax - cx; dy = ay - cy; d = hypot(dx, dy); tx = ax; ty = ay;
        p->rope_slack = d <= p->rope_len;
        if (d > p->rope_len) { tx = cx + dx * p->rope_len / d; ty = cy + dy * p->rope_len / d; }
        rope_sim(p, p->rope_cx, p->rope_cy, ax, ay);
        if (!p->pressed) { cx = (int)lround(tx); cy = (int)lround(ty); }   /* the pin only ever pulls him back onto the rope's reach (while you hold him he follows your hand) */
        else pointer_pos(&cx, &cy);
    }
#endif
    p->pin.tx = cx; p->pin.ty = cy;
    /* held: only the floor/dock, walls and ceiling are solid; window tops do NOT grab him
       while he is carried (he only lands on one after you let go) */
    if (p->hang_phase == 1) { p->pin.freq = 9; p->pin.zeta = 0.8; p->pin.max_f = 1e9; }      /* pulling himself up: a soft reach, not an instant snap */
    else if (p->hang_phase == 2 || p->hang_phase == 4) { p->pin.freq = 28; p->pin.zeta = 1.0; p->pin.max_f = 1e9; }
    else { p->pin.freq = 40; p->pin.zeta = 1.0; }
    if (p->rope) p->pin.max_f = !p->pressed ? 0 : 1e9;                   /* on a rope he is never pulled by a spring: the rope constraint below only stops him getting farther away */                 /* slack rope: no pull at all, the end is free; taut: it holds */
    RBSurf sf[8]; int ns = world_surfaces(p, sf);
    RBWorld w = g_world; w.air_ang = 0.9; w.air_lin = 0.4;
    /* while swung by hand the screen edges are slick and springy: a flailing arm or foot glances off the
       floor/wall instead of catching (friction would grab the limb and brake the whole swing) */
    w.mu = 0.04; w.e = 0.5; w.e_thresh = 80;
    if (p->limbs) { w.nsub = 6; w.iters = 16; w.air_ang = 0.2; w.air_lin = 0.1; }
    if (p->hang_phase == 2) { w.air_ang = 2.2; w.air_lin = 1.6; }                  /* hanging by his arms: hangs steadily instead of swinging forever */
    rb_step(p->rb, p->nrb, p->rj, p->limbs ? p->nrj : 0, sf, ns, &w, &p->pin, FRAME_DT, NULL);
    /* instant: the hold point sits exactly on the cursor (the body keeps its swing velocity),
       but never pushed through the floor/dock, walls or ceiling */
    if (p->hang_phase == 0 && !p->rope) {          /* (while he holds on by his hands the pin alone holds him: teleporting a swinging body pumps energy into it) */
        RBody *pb = &p->rb[p->pin.body];
        double wx, wy; rb_local_to_world(pb, p->pin.lx, p->pin.ly, &wx, &wy);
        double dx = cx - wx, dy = cy - wy;
        double mnx = 1e18, mxx = -1e18, mny = 1e18, mxy = -1e18;
        for (int i = 0; i < p->nrb; i++) {
            RBody *b = &p->rb[i];
            for (int k = 0; k < b->n; k++) {
                if (b->wx[k] < mnx) mnx = b->wx[k]; if (b->wx[k] > mxx) mxx = b->wx[k];
                if (b->wy[k] < mny) mny = b->wy[k]; if (b->wy[k] > mxy) mxy = b->wy[k];
            }
        }
        if (mxx + dx > p->work_r) dx = p->work_r - mxx;
        if (mnx + dx < p->work_l) dx = p->work_l - mnx;
        if (mxy + dy > p->work_b) dy = p->work_b - mxy;
        if (mny + dy < p->work_t) dy = p->work_t - mny;
        for (int i = 0; i < p->nrb; i++) { p->rb[i].x += dx; p->rb[i].y += dy; rb_update_world(&p->rb[i]); }
    }
#ifdef CW_ROPE
    if (p->rope && !p->pressed && p->st == ST_DRAG) {                  /* the rope: a distance limit from the cursor to his hold point */
        double ax, ay; rope_anchor(p, &ax, &ay);
        double dx = ax - p->rope_cx, dy = ay - p->rope_cy, d = hypot(dx, dy);
        if (d > p->rope_len && d > 1e-6) {
            double nx = dx / d, ny = dy / d, over = d - p->rope_len;
            for (int i = 0; i < p->nrb; i++) { p->rb[i].x -= nx * over; p->rb[i].y -= ny * over; rb_update_world(&p->rb[i]); }
            RBody *pb = &p->rb[p->pin.body];
            double rx = ax - nx * over - pb->x, ry = ay - ny * over - pb->y;
            double vax = pb->vx - pb->w * ry - p->rope_vx, vay = pb->vy + pb->w * rx - p->rope_vy, vn = vax * nx + vay * ny;     /* (relative to the moving cursor) */
            if (vn > 0) {                                                  /* an impulse at the rope's end only (so the rest of him still flails and spins) */
                double cr = rx * ny - ry * nx, kk = pb->inv_m + pb->inv_I * cr * cr;
                if (kk > 1e-12) { double j = -vn / kk; rb_apply(pb, nx * j, ny * j, rx, ry); }
            }
        }
    }
#endif
    rb_sync_pet(p);
    p->frame = p->limbs ? F_DANGLE2 : p->rb_frame;
    /* swing detection: whip him around fast enough and the limbs let go */
    RBody *b0 = &p->rb[0];
    double spd = hypot(b0->vx, b0->vy), spin = fabs(b0->w);
    if (g_debug && getenv("CLOCKWISE_DEBUG_STILL") && g_frame % 30 == 0) fprintf(stderr, "STILL f%u limbs=%d spd=%.0f spin=%.2f still=%.2f phase=%d\n", g_frame, p->limbs, spd, spin, p->still_t, p->hang_phase);
    if (!p->limbs && !(spin < 3.0 && spd < 400 && p->hang_phase == 0)) p->still_t = 0;
    if (p->rope && !p->limbs) drag_limbs_on(p);                         /* roped: always ragdoll */
    if (!p->limbs) {
        if (!sit_body(p) && (spin > 5.0 / g_sens || spd > 1400 / g_sens)) drag_limbs_on(p);
        else if (spin < 3.0 && spd < 400) {
            p->still_t += FRAME_DT;
            if (p->still_t > 2.2 && !sit_body(p)) { p->still_t = 0; drag_limbs_on(p); if (p->limbs) hang_begin(p); }    /* held still: he pulls himself up to the cursor */
        }
    } else if (p->hang_phase == 1) {
        p->hang_t += FRAME_DT;
        RBody *pb = &p->rb[p->pin.body]; double wx, wy; rb_local_to_world(pb, p->pin.lx, p->pin.ly, &wx, &wy);
        if (hypot(cx - wx, cy - wy) < 6 || p->hang_t > 1.8) hang_settle(p);       /* hands on the cursor: he hangs by both hands */
    } else if (p->hang_phase == 2 || p->hang_phase == 4) {
        /* hanging by the arms / sitting on a ledge: stays put until dropped */
    } else {
        if (p->rope) { p->calm_t = 0; p->still_t = 0; }                                  /* on a rope he stays limp: never pulls himself up or stands */
        else if (spin < 3.0 && spd < 400) { p->calm_t += FRAME_DT; p->still_t += FRAME_DT; } else { p->calm_t = 0; p->still_t = 0; }
        if (p->still_t > 2.2) { p->still_t = 0; hang_begin(p); }                                           /* limp and nearly still for a while: he swings up and grabs the cursor */
        else if (p->calm_t > 0.6 && p->grab_kind != 2 && p->grab_kind != 3) drag_limbs_off(p);
    }
    if (g_debug && p->limbs && getenv("CLOCKWISE_DEBUG_LIMB") && g_frame % 6 == 0) {
        double mj = 0;
        for (int j = 0; j < p->nrj; j++) {
            const RBJoint *J = &p->rj[j]; RBody *A = &p->rb[J->a], *B = &p->rb[J->b];
            double ax_, ay_, bx_, by_; rb_local_to_world(A, J->lax, J->lay, &ax_, &ay_); rb_local_to_world(B, J->lbx, J->lby, &bx_, &by_);
            double e = hypot(ax_ - bx_, ay_ - by_); if (e > mj) mj = e;
        }
        for (int j = 0; j < p->nrj; j++) { const RBJoint *J = &p->rj[j]; if (g_frame % 60 == 0) fprintf(stderr, "  joint %d: a=%d b=%d rel=%.2f ref=%.2f lim=[%.2f,%.2f] k=%.3g\n", j, J->a, J->b, p->rb[J->b].phi - p->rb[J->a].phi, J->ref, J->lo, J->hi, J->k); }
        RBody *tb = &p->rb[p->bidx[L_TORSO]];
        double ke = 0; for (int i = 0; i < p->nrb; i++) ke += 0.5 / p->rb[i].inv_m * (p->rb[i].vx * p->rb[i].vx + p->rb[i].vy * p->rb[i].vy) + 0.5 / p->rb[i].inv_I * p->rb[i].w * p->rb[i].w;
        { RBody *pb_ = &p->rb[p->pin.body]; double pwx, pwy; rb_local_to_world(pb_, p->pin.lx, p->pin.ly, &pwx, &pwy); fprintf(stderr, "  torso phi=%.2f com-pin=(%.0f,%.0f) pinbody=%d pin=(%.0f,%.0f)\n", tb->phi, tb->x - pwx, tb->y - pwy, p->pin.body, pwx, pwy); }
        fprintf(stderr, "LIMB f%u cur=%d,%d torsoCOM dist=%.0f w=%.1f joint_err=%.1f KE=%.3g hang=%d calm=%.1f\n", g_frame, cx, cy, hypot(tb->x - cx, tb->y - cy), tb->w, mj, ke, p->hang_phase, p->calm_t);
    }
    if (g_debug && (p->st_t % 5 == 0 || getenv("CLOCKWISE_DEBUG_EVERY")))
        fprintf(stderr, "[t%u] drag cur=%d,%d v=%.0f,%.0f phi=%.2f w=%.2f anchor=%.0f,%.0f limbs=%d\n", g_tick, cx, cy, p->vx, p->vy, p->rb[0].phi, p->rb[0].w, p->px, p->py, p->limbs);
}

static void end_drag(Pet *p)
{
#ifdef CW_ROPE
    if (p->rope) return;                                  /* letting go of a roped friend: he stays on the rope (untie = rope_detach) */
#endif
    p->dragging = 0; p->cg = 0;
    if (!p->rb_on) { set_state(p, ST_FALL, 0); return; }
    RBody *b = &p->rb[0];
    /* let go: the body simply keeps the momentum it has (hand velocity + swing) -- clamped to what a hand can do */
    double sp = hypot(b->vx, b->vy);
    if (sp > 3000) for (int i = 0; i < p->nrb; i++) { p->rb[i].vx *= 3000 / sp; p->rb[i].vy *= 3000 / sp; }
    if (sp > 3000) sp = 3000;
    if (g_throwp != 1.0 && sp > 150) {                           /* "throw power" setting */
        double k = g_throwp; if (sp * k > 3300) k = 3300 / sp;
        for (int i = 0; i < p->nrb; i++) { p->rb[i].vx *= k; p->rb[i].vy *= k; p->rb[i].w *= (k > 1 ? 1 + (k - 1) * 0.5 : k); }
        sp *= k;
    }
    memset(p->dec_st, 0, sizeof p->dec_st);
    if (p->weld_on) { if (p->nrj > 0) p->nrj--; p->weld_on = 0; }      /* let go of both legs */
    int was_limp = p->limbs;
    if (p->limbs && p->hang_phase == 2 && sp < 900) {          /* he was hanging by his arms: lets go and lands properly */
        double ax, ay, vax, vay; rb_anchor(p, &ax, &ay, &vax, &vay);
        rb_begin_body(p, F_FALL0, ax, ay, -p->rb[0].phi, vax, vay, 0);
        was_limp = 0;
    }
    p->hang_phase = 0;
    if (!p->limbs && !sit_body(p)) rb_switch_frame(p, F_FALL0);
    b = &p->rb[0];
    p->rest_t = 0;
    if (fabs(b->vx) > 60) p->facing = b->vx < 0 ? -1 : 1;
    /* a throw (or a fast swing) tumbles; a gentle drop just falls and lands on his feet */
    int hard = was_limp || sp > 380 / g_sens || fabs(b->w) > 2.5 / g_sens;
    if (hard) {
        choose_throw_target(p);                     /* a real throw: pick ONE landing platform now */
        for (int i = 0; i < g_nplats; i++) {        /* let go just above a window's bottom edge: stands there */
            Plat *q = &g_plats[i];
            if (!q->bot || p->px < q->x0 || p->px > q->x1 || q->y >= p->work_b - 30 * p->s) continue;
            if (p->py > q->y - 70 * p->s && p->py < q->y + 16 * p->s && fabs(p->vx) + fabs(p->vy) < 400) {
                p->flight = FLIGHT_TARGET; p->tgt_kind = TGT_PLAT; p->tgt_win = q->win; p->tgt_bot = 1; break; }
        }
        set_state(p, ST_RAGDOLL, 0);
        limbs_begin(p);
        if (sp > 700) {
            p->was_thrown = 1;
            if (rnd(0, 99) < 65) say(p, pick(CHARS[p->who].thrown), 50);
            for (int i = 0; i < WHO_COUNT; i++) {
                Pet *o = &g_pets[i];
                if (o == p || !o->alive || o->dead || o->rb_on || o->st == ST_BYE || o->b_life > 0) continue;
                if (rnd(0, 99) < 60) say(o, REACT[o->who][p->who], 60);
            }
        }
    } else {
        p->flight = FLIGHT_ANY; p->tgt_kind = TGT_NONE;
        set_state(p, ST_FALL, 0);                   /* gentle drop: straightens up and lands on the first thing below */
    }
    p->popping = p->jumping = 0;
}


/* ------------------------------------------------------------------ hanging from a window / sitting on its edge
   Both are the jointed ragdoll, held by a scripted "cursor": the ledge. */
static double stand_height(Pet *p)
{
    RBody *sh = &p->shp[p->facing > 0][F_STAND]; double mn = 1e18;
    for (int k = 0; k < sh->n; k++) { double sy = sh->ly[k] + sh->com_sy; if (sy < mn) mn = sy; }
    return as_y(p) - mn;
}
/* let go of a ledge: a controlled drop (he straightens up and lands on his feet) */
static void release_scripted(Pet *p, int ragdoll)
{
    double ax, ay, vax, vay; rb_anchor(p, &ax, &ay, &vax, &vay);
    rb_begin_body(p, F_FALL0, ax, ay, -p->rb[0].phi, vax, vay, 0);
    p->hang_phase = 0; p->weld_on = 0; p->wh_climb = 0; p->wh_down = 0; p->rest_t = 0; p->leave_win = 0;
    p->flight = FLIGHT_ANY; p->tgt_kind = TGT_NONE; p->tgt_win = 0; memset(p->dec_st, 0, sizeof p->dec_st);
    if (ragdoll) { set_state(p, ST_RAGDOLL, 0); limbs_begin(p); } else set_state(p, ST_FALL, 0);
}

#ifdef CW_CURSOR_GRAB
/* ------------------------------------------------------------------ grabbing the real mouse pointer
   Now and then (rarely) a pet crouches, leaps at the pointer and takes hold of it. Either he hangs from it by his
   arms and swings (the ordinary held-by-the-cursor ragdoll, so moving the mouse swings him), or he pulls it down
   and runs around with it. Shake the mouse hard (or click him) and he lets go. */
static void cg_hand(Pet *p, double *hx, double *hy)
{
    int xf = (p->frame >= F_COUNT ? p->frame : XF_LEAP) - F_COUNT, fi = p->facing > 0;
    need_frame(p, fi, F_COUNT + xf);
    sprite_to_world(p, p->xhand[fi][xf][0], p->xhand[fi][xf][1], hx, hy);
}
/* where the feet must be so that the raised hand is at (cx,cy) */
static void cg_feet_for(Pet *p, int cx, int cy, double *fx, double *fy)
{
    int fi = p->facing > 0;
    need_frame(p, fi, F_COUNT);
    *fx = cx - (p->xhand[fi][0][0] - as_x(p));
    *fy = cy - (p->xhand[fi][0][1] - as_y(p));
}
static const wchar_t *CG_GRAB[]  = { L"Got it!", L"Mine now!", L"Gotcha!", L"Hehe, caught it!" };
static const wchar_t *CG_LET[]   = { L"Okay, you can have it back.", L"Fine, take it.", L"That was fun!", L"Here you go." };
static const wchar_t *CG_LOST[]  = { L"Hey! Come back!", L"No! Give it back!", L"It got away!", L"Ack, it slipped!" };
#define CG_SAY(a) a[rand() % (int)(sizeof a / sizeof a[0])]

/* a shake is the pointer reversing hard over and over; (cx,cy) is where the pointer is now, cg_lx/cg_ly where it was
   left (after our own moves) */
static int cg_shake(Pet *p, int cx, int cy)
{
    int d[2] = { cx - p->cg_lx, cy - p->cg_ly };
    for (int k = 0; k < 2; k++) {
        if (abs(d[k]) < 7) continue;                                    /* ~400 px/s and more only */
        int sg = d[k] > 0 ? 1 : -1;
        if (p->cg_dir[k] && sg != p->cg_dir[k]) { p->cg_rev++; p->cg_rt = 0; }
        p->cg_dir[k] = sg;
    }
    p->cg_lx = cx; p->cg_ly = cy;
    p->cg_rt += FRAME_DT;
    if (p->cg_rt > 0.45) { p->cg_rt = 0; if (p->cg_rev > 0) p->cg_rev--; p->cg_dir[0] = p->cg_dir[1] = 0; }
    return p->cg_rev >= 5;
}

/* the pointer takes one at a time: is anybody already on it, or on the way? */
static int cursor_taken(void)
{
    for (int i = 0; i < WHO_COUNT; i++) { Pet *o = &g_pets[i]; if (o->alive && (o->cg || (o->st == ST_BRIDGE && o->pup == PUP_SWING))) return 1; }
    return 0;
}
static int try_cgrab(Pet *p)
{
    if (cursor_taken()) return 0;
    if (!g_cgrab || g_gun || g_tick < g_cg_next) return 0;
    if (!p->alive || p->dead || p->rb_on || !on_ground(p) || p->partner || (p->b_life > 0 && !g_cg_force)) return 0;
    if (mouse_buttons()) return 0;
    for (int i = 0; i < WHO_COUNT; i++) { Pet *o = &g_pets[i]; if (o->alive && (o->pressed || o->dragging || o->st == ST_CARRY)) return 0; }
    int cx, cy; pointer_pos(&cx, &cy);
    if (cx < p->mon_l + 40 || cx > p->mon_r - 40 || cy < p->work_t + 30 || cy > p->work_b) return 0;
    double s = p->s, H = stand_height(p), dx = cx - p->px;
    if (fabs(dx) > 1500 * s) return 0;
    p->facing = dx < 0 ? -1 : 1;
    double floor_py = p->work_b - frame_low(p, F_STAND), fx_, want; cg_feet_for(p, cx, cy, &fx_, &want);
    double tpy = want < floor_py ? want : floor_py;
    if (p->py - tpy > max_rise(p) * 1.15 || tpy - p->py > 900) return 0;           /* too high to reach / too far down */
#ifdef CW_NO_CARRY                                                      /* (a browser cannot move the real pointer: swing only) */
    int swing = want + H * 0.5 < floor_py;
    if (!swing) return 0;
#else
    int swing = want + H * 0.5 < floor_py && (g_cg_force ? g_cg_force == 1 : rnd(0, 99) < 55);           /* room to hang below the pointer */
#endif
    p->facing = dx < 0 ? -1 : 1;
    p->cg = 2; p->cg_mode = swing ? 1 : 2; p->cg_ph = 0; p->cg_t = 0; p->cg_rev = 0;
    p->cg_lx = cx; p->cg_ly = cy; p->cg_dir[0] = p->cg_dir[1] = 0; p->cg_rt = 0;
    p->cg_dur = 0.5 + fabs(dx) / 1800.0;                                /* flight time */
    g_cg_next = g_tick + (unsigned)(rnd(8, 22) * TPS);                /* the next one a little later */
    p->walk_follow = 0; p->walk_to = -1; p->pending = 0;
    set_state(p, ST_CARRY, 0);
    p->frame = F_LAND;
    return 1;
}

static void cg_done(Pet *p, int lost)
{
    p->cg = 0;
    g_cg_next = g_tick + (unsigned)(rnd(8, 22) * TPS);
    if (lost) {                                                         /* shaken off: he chases the pointer, annoyed */
        say(p, CG_SAY(CG_LOST), 90);
        p->walk_follow = 1; p->walk_to = -1; p->run_t = 70;
        set_state(p, ST_WALK, 120);
    } else {
        say(p, CG_SAY(CG_LET), 90);
        set_state(p, ST_STAND, rnd(50, 110));
    }
}

/* hanging from the pointer (the pet is the ordinary held ragdoll, ST_DRAG with cg == 1) */
static void cg_swing(Pet *p)
{
    p->cg_t += FRAME_DT;
    if (p->pressed) return;                                             /* the user has hold of him */
    int cx, cy; pointer_pos(&cx, &cy);
    int lost = cg_shake(p, cx, cy);
    RBody *sb = &p->rb[0]; double sspd = hypot(sb->vx, sb->vy);
    if (lost || (p->cg_t > p->cg_dur && (sspd > 380 || p->cg_t > p->cg_dur + 3.0))) {   /* shaken off (he is flung), or he lets go at the fast part of the swing: flies off */
        end_drag(p);
        g_cg_next = g_tick + (unsigned)(rnd(8, 22) * TPS);
        say(p, lost ? CG_SAY(CG_LOST) : CG_SAY(CG_LET), 90);
    }
}

static void cg_start_swing(Pet *p, int cx, int cy, double vx)
{
    p->down_x = cx; p->down_y = cy; p->pressed = 0;
    begin_drag(p);
    p->cg = 1;
    drag_limbs_on(p);
    if (p->limbs) hang_begin(p);
    for (int i = 0; i < p->nrb; i++) { p->rb[i].vx = vx * 0.8; p->rb[i].vy = 0; }      /* the leap carries on as a swing */
    p->cg_t = 0; p->cg_dur = rnd(5, 9); p->cg_rev = 0; p->cg_rt = 0; p->cg_lx = cx; p->cg_ly = cy; p->cg_dir[0] = p->cg_dir[1] = 0;
    if (p->b_life <= 0) say(p, CG_SAY(CG_GRAB), 70);
}

static void cg_frame(Pet *p)
{
    double dt = FRAME_DT, g = GRAV * TPS * TPS, s = p->s;
    int cx, cy; pointer_pos(&cx, &cy);
    p->cg_t += dt;
    double floor_py = p->work_b - frame_low(p, F_STAND);
    switch (p->cg_ph) {
    case 0:                                                             /* crouch */
        p->frame = F_LAND;
        if (p->cg_t >= 0.22) {
            p->cg_ph = 1; p->cg_t = 0; p->plat = 0; p->leave_win = 0; p->frame = XF_LEAP;
            if (p->b_life <= 0 && rnd(0, 1)) say(p, L"Wheee!", 40);
        }
        break;
    case 1: {                                                           /* flight, re-aimed at the pointer every frame */
        double tr = p->cg_dur - p->cg_t;
        double H = stand_height(p), tx, want; cg_feet_for(p, cx, cy, &tx, &want);
        double tpy = want < floor_py ? want : floor_py;
        p->frame = XF_LEAP;
        if (tr <= dt * 1.5) {                                           /* arrived */
            double lvx = p->vx;
            p->px = tx; p->py = tpy; p->vx = p->vy = 0;
            if (cx < p->mon_l + 20 || cx > p->mon_r - 20) { cg_done(p, 0); break; }
            if (p->cg_mode == 1 && want + H * 0.5 < floor_py) cg_start_swing(p, cx, cy, lvx);
            else {
                p->cg_ph = 2; p->cg_t = 0; p->vx = 0; p->vy = 0;
                if (p->b_life <= 0) say(p, CG_SAY(CG_GRAB), 70);
            }
            break;
        }
        double vx = (tx - p->px) / tr, vy = (tpy - p->py) / tr - 0.5 * g * tr;
        p->vx = vx; p->vy = vy;
        p->px += vx * dt; p->py += vy * dt;
        break;
    }
    case 2: {                                                           /* hauls the pointer down to the floor */
        p->frame = XF_LEAP;
        p->vy += g * dt; p->py += p->vy * dt;
        if (p->py >= floor_py) { p->py = floor_py; p->vy = 0; p->cg_ph = 3; p->cg_t = 0; p->cg_flip = 1.0 + rnd(0, 15) / 10.0;
                                 p->cg_dur = rnd(5, 9); p->facing = p->px < (p->work_l + p->work_r) / 2 ? 1 : -1; p->cg_rev = 0; p->cg_rt = 0; p->cg_dir[0] = p->cg_dir[1] = 0; }
        break;
    }
    case 3: {                                                           /* runs around with it */
        double left, right; int el, er; walk_bounds(p, &left, &right, &el, &er);
        p->frame = XF_RUN0 + ((int)(p->cg_t * TPS) / 2) % 6;
        p->px += p->facing * (32.0 / 24.0) * s * 2.3 * TPS * dt;
        p->cg_flip -= dt;
        if (p->px <= left || p->px >= right || p->cg_flip <= 0) {
            p->px = clampd(p->px, left, right);
            p->facing = p->px <= left + 4 ? 1 : p->px >= right - 4 ? -1 : -p->facing;
            p->cg_flip = 1.0 + rnd(0, 18) / 10.0;
        }
        p->py = floor_py + (frame_low(p, F_STAND) - frame_low(p, p->frame));
        if (p->cg_t >= p->cg_dur) { cg_done(p, 0); return; }
        break;
    }
    }
    if (p->st != ST_CARRY) return;
    if (p->cg_ph >= 2) {                                                /* the pointer is in his hand; the user can fight for it */
        if (p->cg_ph == 3 && cg_shake(p, cx, cy)) { cg_done(p, 1); return; }
        double hx, hy; cg_hand(p, &hx, &hy);
        if (p->cg_ph == 2) p->cg_lx = cx, p->cg_ly = cy;
        cursor_warp((int)lround(hx), (int)lround(hy));
        if (p->cg_ph == 3) { p->cg_lx = (int)lround(hx); p->cg_ly = (int)lround(hy); }
    } else if (p->cg_ph == 1) { p->cg_lx = cx; p->cg_ly = cy; }
    if (p->pressed && p->cg_ph >= 2) cg_done(p, 1);
}
#endif

/* stand back up on the window he is at (after climbing over its top or finishing a sit on the edge) */
static void stand_up_on(Pet *p, Window w, double x, double y)
{
    RBody *t = &p->rb[p->bidx[L_TORSO] >= 0 ? p->bidx[L_TORSO] : 0];
    p->rd_phi0 = t->phi; p->rd_ax = x; p->px = x; p->py = y;
    attach_plat(p, w, 0);
    if (!p->plat) { release_scripted(p, 0); return; }
    p->vx = p->vy = 0; p->rg_t = 0; p->hang_phase = 0; p->wh_climb = 0;
    set_state(p, ST_GETUP, 0);
}

/* take hold of a window with both hands (wall: 0 = underside, -1 = its left wall, +1 = its right wall) at (gx,gy) */
static int scripted_grab(Pet *p, Window w, int wall, double gx, double gy)
{
    int x0, yt, x1, yb;
    if (!hang_rect(w, &x0, &yt, &x1, &yb)) return 0;
    if (!p->limbs) { rb_switch_frame(p, F_FALL0); limbs_begin(p); }
    if (!p->limbs || p->bidx[L_ARM_NEAR] < 0) return 0;
    limbs_hang_pose(p);
    p->grab_kind = 2; p->grab_limb = L_ARM_NEAR; p->grab_t = 1;
    p->tg_x = gx; p->tg_y = gy;
    hang_begin(p);
    if (p->hang_phase != 1) return 0;
    p->wh_win = w; p->wh_wall = wall; p->wh_down = 0;
    p->wh_dx = clampd(gx - x0, 24 * p->s, (x1 - x0) - 24 * p->s);
    p->wh_dy = gy - yt;
    p->wh_t = 0; p->wh_dur = wall ? rnd(2, 4) : rnd(5, 11); p->wh_dir = rnd(0, 1) ? 1 : -1; p->wh_pause = 0; p->wh_climb = 0;
    p->flight = FLIGHT_ANY; p->tgt_kind = TGT_NONE; p->tgt_win = 0; p->plat = 0; p->popping = p->jumping = 0; p->dragging = 0;
    set_state(p, ST_WHANG, 0);
    if (getenv("CLOCKWISE_DEBUG_HANG")) fprintf(stderr, "[hang] GRABBED wall=%d at (%.0f,%.0f)\n", wall, gx, gy);
    if (p->b_life <= 0) say(p, pick(CHARS[p->who].hi), 60);
    return 1;
}
static int climb_room(Pet *p, int yt) { return yt - p->work_t > stand_height(p) * 0.95; }

/* at the foot of a wall (kind 1: he climbs it) or at the edge of the window he stands on (kind 2: he climbs down
   its wall and round the corner to hang from its underside) */
static void climb_arrive(Pet *p)
{
    int kind = p->climb_kind, wall = p->climb_wall; Window w = p->climb_win;
    p->climb_kind = 0;
    int x0, yt, x1, yb;
    if (!win_rect(w, &x0, &yt, &x1, &yb)) { set_state(p, ST_STAND, 40); return; }
    double wx = wall < 0 ? x0 : x1, gy = kind == 2 ? yt + 34 * p->s : (p->climb_gy > 0 ? p->climb_gy : p->py - stand_height(p) * 0.55);
    p->facing = wall < 0 ? 1 : -1;
    if (!scripted_grab(p, w, wall, wx, gy)) { set_state(p, ST_STAND, 40); return; }
    if (kind == 2) { p->wh_down = 1; p->wh_dur = 999; }
    else { p->wh_climb = 1; p->wh_dur = 0.4; }
}
static int g_cw_why, g_cw_cnt[8], g_cw_want; static double g_cw_gy;
static int try_climb_wall(Pet *p, int kind)
{
    if (!RAGDOLL_LIMBS || !on_ground(p) || p->st == ST_SIT || p->rb_on) { g_cw_why = 1 + (!on_ground(p)) * 10 + (p->st == ST_SIT) * 100 + (p->rb_on) * 1000; return 0; }
    double hs = stand_height(p), s = p->s;
    int pick_i = -1, nc = 0; double px_ = 0;
    int pw = p->work_r - p->work_l;
    if (kind == 1) {                                                    /* from the floor: any window wall that reaches down to his hands */
        double gy = p->py - hs * 0.55;
        for (int i = 0; i < g_nhseg; i++) {
            HSeg *h = &g_hseg[i];
            if (h->kind != 1 && h->kind != 2) continue; g_cw_cnt[0]++;
            int x0, yt, x1, yb;
            if (!win_rect(h->win, &x0, &yt, &x1, &yb)) continue;
            if (x1 - x0 >= pw - 40) continue;                           /* maximised */
            double wx = h->kind == 1 ? x0 : x1, sx = wx + (h->kind == 1 ? -26 : 26) * s;
            double gyy = gy; if (gyy > h->b - 14 * s) gyy = h->b - 14 * s;       /* the wall ends a little above his hands: reach up to its lowest part */
            if (gy - gyy > 70 * s) { g_cw_cnt[1]++; continue; }
            if (gyy < h->a + 10 * s) { g_cw_cnt[2]++; continue; }
            if (!climb_room(p, yt)) { g_cw_cnt[3]++; continue; }
            if (wx < p->work_l + 40 || wx > p->work_r - 40 || sx < p->work_l + 20 || sx > p->work_r - 20) { g_cw_cnt[4]++; continue; }
            if (fabs(sx - p->px) > 600 * s) { g_cw_cnt[5]++; continue; }
            if (p->plat && (sx < p->plat_x0 + 6 || sx > p->plat_x1 - 6 || h->win == p->plat)) { g_cw_cnt[6]++; continue; }      /* standing on something: the wall must be reachable along it */
            if (rnd(0, nc++) == 0) { pick_i = i; px_ = sx; g_cw_gy = gyy; }
        }
    } else {                                                            /* from the top of a window: down its wall, round to the underside */
        if (!p->plat || p->plat_bot) return 0;
        int x0, yt, x1, yb;
        if (!win_rect(p->plat, &x0, &yt, &x1, &yb)) return 0;
        if (x1 - x0 >= pw - 40 || yb - yt < 130 * s || yb + hs * 1.1 > p->work_b - 12) return 0;
        for (int side = 1; side <= 2; side++) {
            double wx = side == 1 ? x0 : x1, sx = wx + (side == 1 ? 18 : -18) * s;
            if (sx < p->plat_x0 + 4 || sx > p->plat_x1 - 4) continue;
            if (!hseg_at(p->plat, side, yt + 40 * s, 0) || !hseg_at(p->plat, 0, side == 1 ? x0 + 30 * s : x1 - 30 * s, 10)) continue;
            if (fabs(sx - p->px) > 420 * s) continue;
            for (int i = 0; i < g_nhseg; i++) if (g_hseg[i].win == p->plat && g_hseg[i].kind == side) { if (rnd(0, nc++) == 0) { pick_i = i; px_ = sx; } break; }
        }
    }
    if (pick_i < 0) { g_cw_why = 2; return 0; }
    HSeg *h = &g_hseg[pick_i];
    p->climb_kind = kind; p->climb_win = h->win; p->climb_wall = h->kind == 1 ? -1 : 1; p->climb_x = px_; p->climb_gy = g_cw_gy; g_cw_gy = 0;
    p->walk_follow = 0; p->walk_to = -1; p->pending = 0; p->run_t = 40;
    p->facing = px_ < p->px ? -1 : 1;
    set_state(p, ST_WALK, 500);
    p->climb_kind = kind;                                               /* (set_state clears it for other states) */
    return 1;
}

/* jump up and grab the underside of a window (monkey bars) */
static int try_hang(Pet *p)
{
    if (!RAGDOLL_LIMBS || !on_ground(p) || p->st == ST_SIT) return 0;
    double hs = stand_height(p), g = GRAV;
    int best = -1; double bx = 0, bn = 0;
    for (int i = 0; i < g_nhseg; i++) {
        HSeg *q = &g_hseg[i];
        if (q->kind != 0 || q->win == p->plat || (g_want_hang && q->win != g_want_hang)) continue;
        int x0, yt, x1, yb;
        if (!win_rect(q->win, &x0, &yt, &x1, &yb)) continue;
        if (x1 - x0 >= (p->work_r - p->work_l) - 40 && yb - yt >= (p->work_b - p->work_t) - 80) continue;   /* maximised */
        if (yb < p->work_t + 90 * p->s || yb > p->py - hs * 0.6) continue;
        double R = p->py - (yb + hs * 1.05);                          /* how far his feet must rise */
        if (R < 25 * p->s || R > 540 * p->s) continue;
        double lo = q->a + 28 * p->s, hi = q->b - 28 * p->s;
        if (lo < p->work_l + 20) lo = p->work_l + 20;
        if (hi > p->work_r - 20) hi = p->work_r - 20;
        if (hi - lo < 10) continue;
        double tx = clampd(p->px + rnd(-240, 240) * p->s, lo, hi);
        if (fabs(tx - p->px) > 380 * p->s) continue;
        bn++; if (rnd(0, (int)bn - 1) == 0) { best = i; bx = tx; }
    }
    if (best < 0) { if (getenv("CLOCKWISE_DEBUG_HANG")) fprintf(stderr, "[hang] no candidate px=%.0f py=%.0f hs=%.0f nhseg=%d\n", p->px, p->py, hs, g_nhseg); return 0; }
    HSeg *q = &g_hseg[best]; int x0, yt, x1, yb; win_rect(q->win, &x0, &yt, &x1, &yb);
    double R = p->py - (yb + hs * 1.05);
    double vy0 = -sqrt(2 * g * R), T = -vy0 / g;
    p->jvx = (bx - p->px) / T; p->jvy = vy0;
    if (fabs(p->jvx) > 30 * p->s) return 0;
    p->facing = bx < p->px ? -1 : 1;
    p->flight = FLIGHT_TARGET; p->tgt_kind = TGT_HANG; p->tgt_win = q->win;
    p->angvel = 0; p->angle = 0;
    set_state(p, ST_CROUCH, 7);
    return 1;
}
static void body_box(Pet *p, double *mnx, double *mny, double *mxx, double *mxy)
{
    *mnx = *mny = 1e18; *mxx = *mxy = -1e18;
    for (int i = 0; i < p->nrb; i++) for (int k = 0; k < p->rb[i].n; k++) {
        if (p->rb[i].wx[k] < *mnx) *mnx = p->rb[i].wx[k]; if (p->rb[i].wx[k] > *mxx) *mxx = p->rb[i].wx[k];
        if (p->rb[i].wy[k] < *mny) *mny = p->rb[i].wy[k]; if (p->rb[i].wy[k] > *mxy) *mxy = p->rb[i].wy[k];
    }
}
/* in the air towards a window's underside: at the top of the jump, grab it */
static int hang_win_try(Pet *p)
{
    int x0, yt, x1, yb;
    if (!hang_rect(p->tgt_win, &x0, &yt, &x1, &yb)) { p->tgt_kind = TGT_FLOOR; p->tgt_win = 0; return 0; }
    double mnx, mny, mxx, mxy; body_box(p, &mnx, &mny, &mxx, &mxy);
    if (mnx > mxx) return 0;
    double cx = (mnx + mxx) / 2;
    if (p->vy > 160 || mny > yb + 30 || mny < yb - 80 || cx < x0 + 6 || cx > x1 - 6) return 0;
    if (!(mny <= yb + 14 || p->vy > -60)) return 0;                      /* reaches up to it at the top of the jump */
    if (!hseg_at(p->tgt_win, 0, cx, 0)) { p->tgt_kind = TGT_FLOOR; p->tgt_win = 0; return 0; }     /* that edge is covered by another window */
    if (!scripted_grab(p, p->tgt_win, 0, cx, yb)) { p->tgt_kind = TGT_FLOOR; p->tgt_win = 0; return 0; }
    return 1;
}
/* a hop towards a window that runs into its SIDE: he grabs the wall (clearing the top lands him normally) */
static int wall_grab_try(Pet *p)
{
    int x0, yt, x1, yb;
    if (!RAGDOLL_LIMBS || !win_rect(p->tgt_win, &x0, &yt, &x1, &yb)) return 0;
    double mnx, mny, mxx, mxy; body_box(p, &mnx, &mny, &mxx, &mxy);
    if (mnx > mxx || p->vy < -900) return 0;
    double cx = (mnx + mxx) / 2, cy = (mny + mxy) / 2;
    int wall = 0; double wx = 0;
    if (p->vx > 40 && mxx >= x0 - 2 && cx < x0 + 14) { wall = -1; wx = x0; }
    else if (p->vx < -40 && mnx <= x1 + 2 && cx > x1 - 14) { wall = 1; wx = x1; }
    if (!wall) return 0;
    if (mxy < yt + 30 * p->s) return 0;                                   /* feet are still above the top: he just lands */
    if (cy > yb - 40 * p->s) return 0;
    if (wx < p->work_l + 50 * p->s || wx > p->work_r - 50 * p->s) return 0;
    double gy = clampd(mny + 30 * p->s, yt + 40 * p->s, yb - 60 * p->s);
    if (!hseg_at(p->tgt_win, wall < 0 ? 1 : 2, gy, 0)) return 0;          /* wall covered by another window */
    if (!climb_room(p, yt)) return 0;
    return scripted_grab(p, p->tgt_win, wall, wx, gy);
}
static void whang_frame(Pet *p)
{
    int x0, yt, x1, yb;
    if (!hang_rect(p->wh_win, &x0, &yt, &x1, &yb) || !p->limbs) { release_scripted(p, 1); return; }   /* the window is gone */
    double dt = FRAME_DT;
    if (p->hang_phase == 2) {
        p->wh_t += dt;
        if (getenv("CLOCKWISE_DEBUG_HANG") && (g_frame % 30) == 0) fprintf(stderr, "[hang] t=%.1f wall=%d climb=%d tg=(%.0f,%.0f) torso=(%.0f,%.0f)\n", p->wh_t, p->wh_wall, p->wh_climb, p->tg_x, p->tg_y, p->rb[p->bidx[L_TORSO]].x, p->rb[p->bidx[L_TORSO]].y);
        if (p->wh_wall) {                                            /* on a wall: climb to the top and over it */
            p->tg_x = p->wh_wall < 0 ? x0 : x1;
            if (p->wh_down) {                                        /* down the wall, then round the corner onto the underside */
                p->wh_dy += 85 * p->s * dt;
                if (p->wh_dy >= (yb - yt) - 14 * p->s) {
                    int wl = p->wh_wall;
                    p->wh_wall = 0; p->wh_down = 0; p->wh_t = 0; p->wh_dur = rnd(5, 11); p->wh_pause = 0.6;
                    p->wh_dx = wl < 0 ? 28 * p->s : (x1 - x0) - 28 * p->s; p->wh_dir = wl < 0 ? 1 : -1;
                    p->tg_x = x0 + p->wh_dx; p->tg_y = yb;
                    drag_frame(p); return;
                }
            } else if (p->wh_t > p->wh_dur) {
                if (p->job) { release_scripted(p, 0); return; }
                if (!p->wh_climb) { if (climb_room(p, yt) && rnd(0, 99) < 75) p->wh_climb = 1; else { release_scripted(p, 0); return; } }
                p->wh_dy -= 110 * p->s * dt;
            }
            p->tg_y = yt + p->wh_dy;
            if (!hseg_at(p->wh_win, p->wh_wall < 0 ? 1 : 2, p->tg_y, 8)) { release_scripted(p, 0); return; }     /* covered / out of sight: let go */
            if (p->wh_dy <= 8) { stand_up_on(p, p->wh_win, p->tg_x + (p->wh_wall < 0 ? 30 : -30) * p->s, yt); return; }
            drag_frame(p); return;
        }
        if (p->wh_climb) {                                           /* climbing up into the window, over its top edge */
            p->tg_y -= 120 * p->s * dt;
            if (covered_by_above(p->wh_win, p->tg_x, p->tg_y) || !find_seg(p->wh_win, p->tg_x, 0)) { release_scripted(p, 0); return; }
            if (p->tg_y <= yt + 6) { stand_up_on(p, p->wh_win, p->tg_x, yt); return; }
        } else {
            HSeg *hs = hseg_at(p->wh_win, 0, p->tg_x, 10);
            if (!hs) { release_scripted(p, 0); return; }              /* his handhold is covered (another window came to the front) */
            if (p->wh_pause > 0) p->wh_pause -= dt;
            else {
                if (!p->job) p->wh_dx += p->wh_dir * 80 * p->s * dt;              /* hand over hand along the bottom edge */
                double lo = hs->a - x0 + 24 * p->s, hi = hs->b - x0 - 24 * p->s;
                if (hi < lo) { release_scripted(p, 0); return; }
                if (p->wh_dx < lo) { p->wh_dx = lo; p->wh_dir = 1; p->wh_pause = 0.5 + 0.1 * rnd(0, 8); }
                if (p->wh_dx > hi) { p->wh_dx = hi; p->wh_dir = -1; p->wh_pause = 0.5 + 0.1 * rnd(0, 8); }
                if (rnd(0, 399) == 0) { p->wh_pause = 0.4 + 0.1 * rnd(0, 10); if (rnd(0, 1)) p->wh_dir = -p->wh_dir; }
            }
            p->tg_y = yb;
            if (p->wh_t > p->wh_dur) {
                if (rnd(0, 99) < 55 && yb - yt > 50 && climb_room(p, yt) && find_seg(p->wh_win, p->tg_x, 0)) { p->wh_climb = 1; if (p->b_life <= 0) say(p, pick(CHARS[p->who].wave), 60); }
                else { release_scripted(p, 0); return; }
            }
        }
    } else p->tg_y = p->wh_wall ? yt + p->wh_dy : yb;
    if (p->wh_wall) p->tg_x = p->wh_wall < 0 ? x0 : x1; else p->tg_x = x0 + p->wh_dx;
    drag_frame(p);
}

/* sit on the edge of the window he stands on, legs dangling over it */
static int try_edge(Pet *p)
{
    if (!RAGDOLL_LIMBS || !p->plat || !on_ground(p) || p->st == ST_SIT) return 0;
    Plat *q = find_seg(p->plat, p->px, 0);
    if (!q || p->plat_bot) return 0;
    int side = (q->x1 - p->px) < (p->px - q->x0) ? 1 : -1;
    if (rnd(0, 3) == 0) side = -side;
    p->edge_pending = side; p->facing = side; p->walk_follow = 0; p->walk_to = -1;
    set_state(p, ST_WALK, 330);
    return 1;
}
static void begin_edge_sit(Pet *p, int side)
{
    Window w = p->plat;
    int x0, yt, x1, yb;
    if (!w || !win_rect(w, &x0, &yt, &x1, &yb)) { set_state(p, ST_STAND, 40); return; }
    p->facing = side;
    rb_begin_body(p, F_SIT, p->px, p->py, 0, 0, 0, 0);               /* sitting pose, then limp */
    limbs_begin(p);
    int ti = p->bidx[L_TORSO];
    if (!p->limbs || ti < 0) { p->rb_on = 0; set_state(p, ST_STAND, 40); return; }
    RBody *T = &p->rb[ti];
    int fi = p->rb_fi;
    p->pin.body = ti;
    p->pin.lx = p->jnt[fi][LJ_HIP_NEAR][0] - T->com_sx; p->pin.ly = p->jnt[fi][LJ_HIP_NEAR][1] - T->com_sy;
    double hx, hy; rb_local_to_world(T, p->pin.lx, p->pin.ly, &hx, &hy);
    p->wh_win = w; p->wh_dx = hx - x0; p->wh_dy = hy - yt;
    p->tg_x = hx; p->tg_y = hy;
    p->hang_phase = 4; p->wh_t = 0; p->wh_dur = rnd(7, 15);
    p->plat = 0; p->gvy = 0; p->flight = FLIGHT_ANY; p->tgt_kind = TGT_NONE; p->popping = p->jumping = 0;
    set_state(p, ST_EDGE, 0);
    if (p->b_life <= 0 && rnd(0, 1)) say(p, pick(CHARS[p->who].idle), 80);
}
static void edge_frame(Pet *p)
{
    int x0, yt, x1, yb;
    if (!win_rect(p->wh_win, &x0, &yt, &x1, &yb) || !p->limbs || p->bidx[L_TORSO] < 0) { release_scripted(p, 1); return; }
    double dt = FRAME_DT;
    p->wh_t += dt;
    p->tg_x = x0 + p->wh_dx; p->tg_y = yt + p->wh_dy;
    if (covered_by_above(p->wh_win, p->tg_x, p->tg_y)) { release_scripted(p, 0); return; }      /* another window came on top of his ledge */
    int ti = p->bidx[L_TORSO];
    RBody *T = &p->rb[ti];
    if (getenv("CLOCKWISE_DEBUG_HANG") && (g_frame % 20) == 0) fprintf(stderr, "[edge] t=%.1f tg=(%.0f,%.0f) torso=(%.0f,%.0f) phi=%.2f\n", p->wh_t, p->tg_x, p->tg_y, T->x, T->y, T->phi);
    double ph = T->phi; while (ph > M_PI) ph -= 2 * M_PI; while (ph < -M_PI) ph += 2 * M_PI;
    T->w += (-1500.0 * ph - 45.0 * T->w) * dt;                          /* sits up straight */
    static const int legs[2] = { L_LEG_FAR, L_LEG_NEAR };
    for (int q = 0; q < 2; q++) {                                      /* legs swing idly */
        int bi = p->bidx[legs[q]]; if (bi < 0) continue;
        p->rb[bi].w += 9.0 * sin(2.3 * p->wh_t + (q ? M_PI : 0.0)) * dt;
    }
    if (p->wh_t > p->wh_dur) {
        double hx, hy; RBody *pb = &p->rb[p->pin.body]; rb_local_to_world(pb, p->pin.lx, p->pin.ly, &hx, &hy);
        p->lpose = 1;
        stand_up_on(p, p->wh_win, hx, yt);
        return;
    }
    drag_frame(p);
}

static void poke(Pet *p)
{
    if (p->st == ST_BYE) return;
    evil_touch(p);
    if (p->st == ST_BRIDGE) { say(p, L"not now!", 40); return; }
    if (p->st == ST_SIT && p->sit_sleep) { p->sit_sleep = 0; say(p, pick(CHARS[p->who].wake), 80); set_state(p, ST_STAND, 60); return; }
    if (p->st == ST_RAGDOLL || p->st == ST_GETUP || p->st == ST_WHANG || p->st == ST_EDGE || p->partner >= 0) { say(p, pick(CHARS[p->who].click), 50); return; }
    say(p, pick(CHARS[p->who].click), p->st == ST_FALL ? 50 : 60);
    if (p->st != ST_FALL) set_state(p, ST_SURPRISE, 20);
}

static void rub(Pet *p, int cx, int cy)
{
    if (p->pressed || p->dragging || p->st == ST_BYE || p->st == ST_FALL || p->st == ST_DRAG ||
        p->st == ST_RAGDOLL || p->st == ST_GETUP || p->st == ST_WHANG || p->st == ST_EDGE || p->st == ST_BRIDGE) return;
    double hx, hy; head_center(p, &hx, &hy);
    double r = FS(p)->head_r10 * 0.1 * p->s * 1.25 + 4;
    if ((cx - hx) * (cx - hx) + (cy - hy) * (cy - hy) > r * r) return;
    int dx = cx - p->rub_x, dy = cy - p->rub_y;
    if (p->rub_idle > 12) { p->rub_dir = 0; p->rub_rev = 0; p->rub_dist = 0; dx = dy = 0; }
    if (abs(dx) >= 2) { int d = dx > 0 ? 1 : -1; if (p->rub_dir && d != p->rub_dir) p->rub_rev++; p->rub_dir = d; }
    p->rub_dist += abs(dx) + abs(dy);
    p->rub_x = cx; p->rub_y = cy; p->rub_idle = 0;
    if (p->rub_rev >= 2 && p->rub_dist > 30 * p->s) {
        if (p->st != ST_PET) {
            if (p->st == ST_SIT && p->sit_sleep) p->sit_sleep = 0;
            evil_touch(p);
            set_state(p, ST_PET, 0); p->pet_say_t = 0;
            say(p, pick(CHARS[p->who].pet), 70);
        }
    }
}

/* ------------------------------------------------------------------ main step */
#include "events.h"
static void begin_bye(Pet *p)
{
    if (!p->alive || p->st == ST_BYE) return;
    p->pressed = p->dragging = 0;
    if (p->st == ST_DRAG) {} /* grab released by caller/event path */
    p->flight = FLIGHT_ANY; p->tgt_kind = TGT_NONE;
    set_state(p, ST_BYE, 0);
    say(p, pick(CHARS[p->who].bye), 40);
}

static void step(Pet *p)
{
    /* drag can also start from polled pointer position (in case motion
       events were not delivered to us, e.g. pointer over another client) */
    if (p->pressed && !p->dragging && p->st != ST_BYE) {
        int cx, cy; pointer_pos(&cx, &cy);
        if (g_debug && p->st_t % 30 == 0)
            fprintf(stderr, "[t%u] pressed poll ptr=%d,%d down=%d,%d\n", g_tick, cx, cy, p->down_x, p->down_y);
        if (abs(cx - p->down_x) + abs(cy - p->down_y) > 6) begin_drag(p);
    }
    double left, right;
    int edge_l, edge_r;
    walk_bounds(p, &left, &right, &edge_l, &edge_r);
    p->st_t++;
    p->rub_idle++;
    if (p->stare_cd > 0) p->stare_cd--;
    if (p->ride_cd > 0) p->ride_cd--;
    if (p->knock_cd > 0) p->knock_cd--;
    if (p->scared_cd > 0) p->scared_cd--;
    if (p->shot_cd > 0) p->shot_cd--;
    if (p->run_t > 0) p->run_t--;
    if (p->flash_t > 0) p->flash_t--;
    bleed_tick(p);

    if (--p->next_blink <= 0) { p->blink_t = 4; p->next_blink = rnd(70, 170); }
    if (p->blink_t > 0) p->blink_t--;
    if ((p->st == ST_STAND || p->st == ST_SIT || p->st == ST_WALK) && --p->chatter_t <= 0) {
        p->chatter_t = rnd(450, 1100);
        int dp = day_part();
        if (p->b_life <= 0 && any_dead() && !(p->st == ST_SIT && p->sit_sleep)) say(p, pick(CHARS[p->who].mourn), 85);
        else if (p->b_life <= 0) say(p, p->st == ST_SIT && p->sit_sleep ? pick(CHARS[p->who].zzz) :
                                   (dp && rnd(0, 5) == 0 ? pick(dp == 1 ? CHARS[p->who].morning : CHARS[p->who].night) : idle_line(p)), 85);
    }
    if (p->alpha < 255 && p->st != ST_BYE) { p->alpha += 30; if (p->alpha > 255) p->alpha = 255; }

    if (on_ground(p)) { p->py = ground_y(p) - frame_low(p, p->frame); p->px = clampd(p->px, left, right); p->angle = 0; }

    switch (p->st) {
    case ST_STAND: {
        p->frame = p->blink_t ? F_STAND_BLINK : ((p->st_t / 28) % 2 ? F_IDLE2 : F_STAND);
        int cx, cy; pointer_pos(&cx, &cy);                 /* notices the cursor hanging around */
        double hx, hy; head_center(p, &hx, &hy);
        if ((cx - hx) * (cx - hx) + (cy - hy) * (cy - hy) < (80 * p->s) * (80 * p->s)) p->hover_t++; else p->hover_t = 0;
        if (p->hover_t == 45 && p->stare_cd <= 0 && p->b_life <= 0 && !g_gun) {
            p->facing = cx < p->px ? -1 : 1;
            say(p, pick(CHARS[p->who].stare), 60);
            p->stare_cd = 700;
        }
        if (p->st_t >= p->st_dur) choose_next(p);
        break;
    }

    case ST_TALK: case ST_HUG: {
        Pet *o = partner_of(p);
        if (!o) { end_inter(p); break; }
        face(p, o);
        if (p->st == ST_HUG) p->frame = F_PET0 + (p->st_t / 9) % 2;
        else if (p->talk_anim > 0) { p->frame = F_WAVE0 + (p->talk_anim / 6) % 2; p->talk_anim--; }   /* gestures while talking */
        else p->frame = p->blink_t ? F_STAND_BLINK : F_STAND;
        if (!p->lead) break;
        if (--p->cv_wait <= 0) {
            if (p->cv_i < p->cv_n) {
                const wchar_t *t = p->cv_line[p->cv_i];
                Pet *sp = &g_pets[p->cv_who[p->cv_i]];
                int d = 48 + 2 * (int)wcslen(t);
                say(sp, t, d);
                if (sp->st == ST_TALK && rnd(0, 2) == 0) sp->talk_anim = 18;
                p->cv_wait = d + 6; p->cv_i++;
            } else if (p->st == ST_TALK || p->st_t >= p->st_dur) {
                end_inter(p);
            }
        }
        if (p->st == ST_HUG && p->st_t >= p->st_dur && p->cv_i >= p->cv_n) end_inter(p);
        break;
    }

    case ST_CHASE: case ST_FLEE: {
        Pet *o = partner_of(p);
        if (!o) { end_inter(p); break; }
        double spd = (32.0 / 24.0) * p->s * (p->st == ST_CHASE ? 2.5 : 2.1);
        if (p->st == ST_CHASE && p->st_t < p->st_dur) { face(p, o); p->frame = F_STAND; break; }   /* counting */
        if (p->st == ST_CHASE) face(p, o); else p->facing = o->px < p->px ? 1 : -1;
        double nx = p->px + p->facing * spd;
        if (nx < left || nx > right) {                     /* cornered: dodge back past them */
            if (p->st == ST_FLEE) { p->facing = -p->facing; nx = p->px + p->facing * spd; }
        }
        p->px = clampd(nx, left, right);
        p->frame = XF_SPRINT0 + (p->st_t / 2) % 8;
        if (p->st == ST_CHASE && fabs(o->px - p->px) < 24 * p->s) {
            say(p, pick(CHARS[p->who].catch_), 45);
            if (--p->tag_left <= 0) {
                say(o, pick(CHARS[o->who].tagend), 60);
                end_inter(p);
            } else {
                o->tag_left = p->tag_left;
                set_state(o, ST_CHASE, 26);
                set_state(p, ST_FLEE, 0);
            }
            break;
        }
        if (p->st_t > 420) { say(p, pick(CHARS[p->who].tagend), 60); end_inter(p); }
        break;
    }


    case ST_WALK: {
        double tx = 0; int target = 0;
        if (p->walk_follow) { int cx, cy; pointer_pos(&cx, &cy); tx = cx; target = 1; }
        else if (p->climb_kind) { tx = p->climb_x; target = 3; if (fabs(tx - p->px) < 8 * p->s) { climb_arrive(p); break; } }
        else if (p->walk_to >= 0) {
            Pet *o = &g_pets[p->walk_to];
            int body = o->alive && o->dead && o->rb_on;
            if (!o->alive || o->st == ST_BYE || (body ? (o->dead_rest && o->dead_on != p->plat) : (o->plat != p->plat || !on_ground(o)))) {
                p->walk_to = -1; p->pending = 0; set_state(p, ST_STAND, 40); break;
            }
            tx = o->px + (p->px < o->px ? -1 : 1) * (body ? 44 : 34) * p->s; target = 2;
        }
        if (target) {
            tx = clampd(tx, left, right);
            double dx = tx - p->px;
            if (target != 3 && fabs(dx) < (target == 1 ? 34 : 6) * p->s) {
                if (target == 2) {
                    Pet *o = &g_pets[p->walk_to];
                    int it = p->pending ? p->pending : IT_WAVE;
                    p->walk_to = -1; p->pending = 0;
                    face(p, o);
                    if (it == IT_MOURN) {
                        if (o->dead) { p->sit_sleep = 0; set_state(p, ST_SIT, rnd(260, 480)); say(p, pick(CHARS[p->who].mourn), 80); }
                        else set_state(p, ST_WAVE, 54);
                    } else start_interaction(p, o, it);
                    p->frame = F_STAND; break;
                } else {
                    p->walk_follow = 0;
                    if (rnd(0, 1)) set_state(p, ST_WAVE, 54); else set_state(p, ST_STAND, rnd(40, 100));
                }
                p->frame = F_STAND; break;
            }
            p->facing = dx < 0 ? -1 : 1;
        }
        if (p->run_t > 0) { p->frame = XF_SPRINT0 + (p->st_t / 2) % 8; }
        else p->frame = F_WALK0 + (p->st_t / 4) % 6;
        p->px += p->facing * (32.0 / 24.0) * p->s * (p->run_t > 0 ? 2.3 : 1.0);
        if (p->px <= left || p->px >= right) {
            int at_edge = (p->px <= left && edge_l) || (p->px >= right && edge_r);
            p->px = clampd(p->px, left, right);
            if (target) { p->walk_follow = 0; p->walk_to = -1; p->pending = 0; p->climb_kind = 0; set_state(p, ST_STAND, 50); p->frame = F_STAND; break; }
            if (at_edge) {
                int r = rnd(0, 99);
                if (p->edge_pending) { p->edge_pending = 0; begin_edge_sit(p, p->px <= left + 1 ? -1 : 1); break; }
                if (r < 45 && try_jump(p)) break;
                if (r < 70) {
                    p->leave_win = p->plat; p->leave_t = 0.5;
                    p->plat = 0; p->popping = p->jumping = 0; p->flight = FLIGHT_ANY; p->tgt_kind = TGT_NONE; p->rb_on = 0;
                    p->px += p->facing * 8 * p->s;
                    p->vx = p->facing * 1.6 * p->s * TPS; p->vy = 0;
                    set_state(p, ST_FALL, 0); break;
                }
            }
            p->facing = p->px <= (left + right) / 2 ? 1 : -1;
        }
        if (p->st_t >= p->st_dur) { p->walk_follow = 0; p->walk_to = -1; p->edge_pending = 0; p->climb_kind = 0; set_state(p, ST_STAND, rnd(30, 90)); }
        break;
    }

    case ST_SIT:
        if (!p->sit_sleep && p->st_t > 180 && rnd(0, 999) < 4) { p->sit_sleep = 1; say(p, pick(CHARS[p->who].zzz), 70); }
        p->frame = p->sit_sleep ? F_SLEEP : (p->blink_t ? F_SIT_BLINK : F_SIT);
        if (p->sit_sleep && p->st_t % 400 == 0 && p->b_life <= 0) say(p, pick(CHARS[p->who].zzz), 60);
        if (p->st_t >= p->st_dur && !p->sit_sleep) set_state(p, ST_STAND, rnd(40, 90));
        if (p->sit_sleep && p->st_t >= p->st_dur + 900) { p->sit_sleep = 0; set_state(p, ST_STAND, 60); }
        break;

    case ST_FALL:
    case ST_RAGDOLL:
    case ST_GETUP:
    case ST_WHANG:
    case ST_EDGE:
        break;                                   /* simulated every 60 Hz frame in phys_frame() */

    case ST_CROUCH:
        p->frame = F_LAND;
        if (p->st_t >= p->st_dur) {
            p->leave_win = p->self_hop ? 0 : p->plat; p->leave_t = 0.4; p->self_hop = 0;
            p->plat = 0; p->rb_on = 0;
            p->vx = p->jvx * TPS; p->vy = p->jvy * TPS;
            p->jumping = 1; p->popping = 0;
            set_state(p, ST_FALL, 0);
            p->frame = F_FALL0;
        }
        break;

    case ST_LAND:
        p->frame = F_LAND;
        if (p->st_t >= p->st_dur) {
            int more = p->chain;
            set_state(p, ST_STAND, rnd(30, 80));
            if (more > 1 && try_jump(p)) p->chain = more - 1;
        }
        break;

    case ST_EVENT:
        p->act_t += p->act != ACT_GROUP;
        if (p->act != ACT_GROUP && p->act != ACT_SCENE) solo_frame(p);   /* (group events and scenes have their own ticks) */
        if (p->st == ST_EVENT && p->st_t >= p->st_dur) act_end(p);
        break;

    case ST_DRAG: case ST_CARRY:
        break;                                   /* held / carrying: simulated in phys_frame() */

    case ST_WAVE:
        p->frame = F_WAVE0 + (p->st_t / 6) % 2;
        if (p->st_t == 2 && p->b_life <= 0) say(p, pick(CHARS[p->who].wave), 60);
        if (p->st_t >= p->st_dur) set_state(p, ST_STAND, rnd(40, 90));
        break;

    case ST_SURPRISE:
        p->frame = F_SURPRISED;
        p->hop = p->st_t < 12 ? -sin(3.14159 * p->st_t / 12.0) * 12 * p->s : 0;
        if (p->st_t >= p->st_dur) set_state(p, ST_STAND, rnd(40, 90));
        break;

    case ST_PET:
        p->frame = F_PET0 + (p->st_t / 9) % 2;
        if (++p->pet_say_t > 110 && p->b_life <= 0 && rnd(0, 30) == 0) { p->pet_say_t = 0; say(p, pick(CHARS[p->who].pet), 60); }
        if (p->rub_idle > 32) set_state(p, ST_STAND, rnd(50, 110));
        break;

    case ST_BYE:
        if (p->rb_on) p->frame = F_FALL0;            /* falling: simulated in phys_frame() */
        else p->frame = F_WAVE0 + (p->st_t / 6) % 2;
        if (p->st_t > 22) p->alpha -= 26;
        if (p->alpha < 0) p->alpha = 0;
        break;
    }
}

/* ------------------------------------------------------------------ 60 Hz physics frame */
static void phys_frame(Pet *p)
{
    p->pt += FRAME_DT;
    switch (p->st) {
#ifdef CW_CURSOR_GRAB
    case ST_CARRY: cg_frame(p); break;
    case ST_DRAG: if (p->cg == 1) cg_swing(p); if (p->st == ST_DRAG) drag_frame(p); break;
#else
    case ST_DRAG: drag_frame(p); break;
#endif
    case ST_FALL: fall_frame(p); break;
    case ST_RAGDOLL: ragdoll_frame(p); break;
    case ST_GETUP: getup_frame(p); break;
    case ST_WHANG: whang_frame(p); break;
    case ST_EDGE: edge_frame(p); break;
    case ST_BYE:
        if (p->rb_on) {
            if (p->rb_frame != F_FALL0) rb_switch_frame(p, F_FALL0);
            RBStats st; flight_physics(p, 1, &st);
            if (hit_is_floor_like(&st) && p->vy > -30) {
                attach_plat(p, hit_window(&st), hit_bot(&st));
                p->py = ground_y(p) - frame_low(p, F_STAND);
                p->vx = p->vy = 0; p->angle = 0; p->rb_on = 0; p->popping = p->jumping = 0;
            }
        } else if (p->plat) ride_platform(p);
        break;
    default:
        if (on_ground(p) && p->plat) ride_platform(p);
        break;
    }
}


/* ------------------------------------------------------------------ pet <-> pet collisions
   Every pet that is flying / ragdolled / held contributes its real rigid bodies; a pet standing or walking
   contributes its sprite silhouette as an immovable body. Overlaps are found pixel-accurately (outline points of
   one body tested against the other's opaque span tables) and resolved with impulses. A pet that is standing
   and gets hit hard enough is knocked into a ragdoll himself. */
#define PETHIT_V 430.0        /* closing speed (px/s) above which the pet that was hit is ragdolled */
typedef struct { Pet *p; RBody *b[RB_MAXB]; int n, mobile; RBody tmp; double cx, cy, r; } PetCol;
static int pc_inside(const RBody *B, double wx, double wy, double *depth, double *nx, double *ny)
{
    if (!B->cl) return 0;
    double dx = wx - B->x, dy = wy - B->y;
    double sx = dx * B->c + dy * B->s + B->com_sx, sy = -dx * B->s + dy * B->c + B->com_sy;
    int cx = (int)floor(sx), cy = (int)floor(sy);
    if (cx < 0 || cx >= B->sw || cy < 0 || cy >= B->sh) return 0;
    if (sy < B->cl[cx] || sy > B->ch[cx] || sx < B->rl[cy] || sx > B->rh[cy]) return 0;
    double best = sy - B->cl[cx], lnx = 0, lny = -1, d;
    if ((d = B->ch[cx] - sy) < best) { best = d; lnx = 0; lny = 1; }
    if ((d = sx - B->rl[cy]) < best) { best = d; lnx = -1; lny = 0; }
    if ((d = B->rh[cy] - sx) < best) { best = d; lnx = 1; lny = 0; }
    *nx = lnx * B->c - lny * B->s; *ny = lnx * B->s + lny * B->c; *depth = best;
    return 1;
}
/* deepest overlap of two bodies. n points from B towards A (the way A has to move to get out). */
static int pc_contact(const RBody *A, const RBody *B, double *px, double *py, double *nx, double *ny, double *depth)
{
    double ra = 0.5 * hypot(A->sw, A->sh) + 2, rb_ = 0.5 * hypot(B->sw, B->sh) + 2;
    if (hypot(A->x - B->x, A->y - B->y) > ra + rb_) return 0;
    double bd = 0; int found = 0;
    for (int i = 0; i < A->n; i++) {
        double wx = A->x + A->lx[i] * A->c - A->ly[i] * A->s, wy = A->y + A->lx[i] * A->s + A->ly[i] * A->c, d, ox, oy;
        if (pc_inside(B, wx, wy, &d, &ox, &oy) && d > bd) { bd = d; *px = wx; *py = wy; *nx = ox; *ny = oy; found = 1; }
    }
    for (int i = 0; i < B->n; i++) {
        double wx = B->x + B->lx[i] * B->c - B->ly[i] * B->s, wy = B->y + B->lx[i] * B->s + B->ly[i] * B->c, d, ox, oy;
        if (pc_inside(A, wx, wy, &d, &ox, &oy) && d > bd) { bd = d; *px = wx; *py = wy; *nx = -ox; *ny = -oy; found = 1; }
    }
    *depth = bd; return found;
}
/* impulse + separation for one contact; returns the closing speed before the impulse */
static double pc_solve(RBody *A, int am, RBody *B, int bm, double px, double py, double nx, double ny, double depth)
{
    double iA = am ? A->inv_m : 0, IA = am ? A->inv_I : 0, iB = bm ? B->inv_m : 0, IB = bm ? B->inv_I : 0;
    if (iA + iB <= 0) return 0;
    double rax = px - A->x, ray = py - A->y, rbx = px - B->x, rby = py - B->y;
    double vax = A->vx - A->w * ray, vay = A->vy + A->w * rax, vbx = B->vx - B->w * rby, vby = B->vy + B->w * rbx;
    double vn = (vax - vbx) * nx + (vay - vby) * ny, closing = -vn;
    if (vn < 0) {
        double cA = rax * ny - ray * nx, cB = rbx * ny - rby * nx;
        double kn = iA + iB + IA * cA * cA + IB * cB * cB;
        double e = closing > 150 ? 0.35 : 0.0, j = -(1 + e) * vn / kn;
        if (am) { A->vx += j * nx * A->inv_m; A->vy += j * ny * A->inv_m; A->w += A->inv_I * (rax * j * ny - ray * j * nx); }
        if (bm) { B->vx -= j * nx * B->inv_m; B->vy -= j * ny * B->inv_m; B->w -= B->inv_I * (rbx * j * ny - rby * j * nx); }
        double tx = -ny, ty = nx;
        vax = A->vx - A->w * ray; vay = A->vy + A->w * rax; vbx = B->vx - B->w * rby; vby = B->vy + B->w * rbx;
        double vt = (vax - vbx) * tx + (vay - vby) * ty;
        double tA = rax * ty - ray * tx, tB = rbx * ty - rby * tx, kt = iA + iB + IA * tA * tA + IB * tB * tB;
        double jt = -vt / kt, mx = 0.35 * j; if (jt > mx) jt = mx; if (jt < -mx) jt = -mx;
        if (am) { A->vx += jt * tx * A->inv_m; A->vy += jt * ty * A->inv_m; A->w += A->inv_I * (rax * jt * ty - ray * jt * tx); }
        if (bm) { B->vx -= jt * tx * B->inv_m; B->vy -= jt * ty * B->inv_m; B->w -= B->inv_I * (rbx * jt * ty - rby * jt * tx); }
    }
    double corr = depth - 0.5; if (corr > 6) corr = 6;
    if (corr > 0) {
        corr *= 0.7;
        if (am) { A->x += nx * corr * iA / (iA + iB); A->y += ny * corr * iA / (iA + iB); }
        if (bm) { B->x -= nx * corr * iB / (iA + iB); B->y -= ny * corr * iB / (iA + iB); }
    }
    return closing;
}
static void pet_knock(Pet *v, double vx, double vy, Window keep)
{
    if (v->st == ST_BYE || v->dragging) return;
    if (v->rb_on) {                                   /* already flying: just make sure he is limp */
        if (v->st == ST_FALL && !v->limbs) { set_state(v, ST_RAGDOLL, 0); limbs_begin(v); }
        return;
    }
    double w = (vx >= 0 ? 1 : -1) * (2.0 + fabs(vx) / 300.0);
    rb_begin_body(v, F_FALL0, v->px, v->py, 0, vx, vy, w);
    v->plat = 0; v->jumping = 0; v->popping = 0; v->flight = FLIGHT_ANY; v->tgt_kind = TGT_NONE;
    memset(v->dec_win, 0, sizeof v->dec_win); memset(v->dec_st, 0, sizeof v->dec_st);
    if (keep) { v->dec_win[0] = keep; v->dec_st[0] = 1; }          /* the window he was standing on always catches him again */
    end_inter(v);
    rb_sync_pet(v); choose_throw_target(v); set_state(v, ST_RAGDOLL, 0); limbs_begin(v);
    v->was_thrown = 1;
    say(v, pick(CHARS[v->who].knock), 55);
}
static void pets_collide(void)
{
    PetCol pc[WHO_COUNT]; int np = 0;
    for (int i = 0; i < WHO_COUNT; i++) {
        Pet *p = &g_pets[i];
        if (!p->alive || p->st == ST_BYE || p->st == ST_BRIDGE || p->alpha < 128 || p->popping || p->first_landing) continue;   /* a jumping pet is solid too */
        PetCol *c = &pc[np]; memset(c, 0, sizeof *c); c->p = p;
        if (p->rb_on && p->nrb > 0) {
            for (int k = 0; k < p->nrb; k++) { RBody *b = &p->rb[k]; b->c = cos(b->phi); b->s = sin(b->phi); c->b[c->n++] = b; }
            c->mobile = p->st != ST_WHANG && p->st != ST_EDGE;   /* a held pet is solid against standing pets (his pin pulls him back) */
        } else {
            int fr = p->frame; if (fr < 0 || fr >= NF) fr = F_STAND;
            need_frame(p, p->facing > 0, fr);
            RBody *sh = &p->shp[p->facing > 0][fr];
            if (!sh->n || !sh->cl) continue;
            c->tmp = *sh; c->tmp.phi = -p->angle; c->tmp.c = cos(c->tmp.phi); c->tmp.s = sin(c->tmp.phi);
            double rx, ry; rot2(c->tmp.phi, sh->com_sx - as_x(p), sh->com_sy - as_y(p), &rx, &ry);
            c->tmp.x = p->px + rx; c->tmp.y = p->py + ry; c->tmp.vx = c->tmp.vy = c->tmp.w = 0;
            c->b[0] = &c->tmp; c->n = 1; c->mobile = 0;
        }
        np++;
    }
    for (int a = 0; a < np; a++) for (int b = a + 1; b < np; b++) {
        PetCol *A = &pc[a], *B = &pc[b];
        if (A->p->popping || B->p->popping) continue;         /* just arriving */
        if (A->p->job || B->p->job) continue;                 /* off to hang somewhere: nobody gets in the way */
        if ((A->p->pounce > 1 && A->p->pounce_who == B->p->who) || (B->p->pounce > 1 && B->p->pounce_who == A->p->who)) continue;   /* leapfrog / hug: no collision */
        if (!A->p->rb_on && !B->p->rb_on) continue;           /* two pets on their feet walk through each other */
        double maxc = 0, kx = 0, ky = 0; int touched = 0;
        for (int it = 0; it < 3; it++)
            for (int i = 0; i < A->n; i++) for (int j = 0; j < B->n; j++) {
                double px, py, nx, ny, d;
                if (!pc_contact(A->b[i], B->b[j], &px, &py, &nx, &ny, &d)) continue;
                double cs = pc_solve(A->b[i], A->mobile, B->b[j], B->mobile, px, py, nx, ny, d);
                touched = 1;
                if (cs > maxc) { maxc = cs; kx = nx; ky = ny; }
            }
        if (!touched) continue;
        double hitv = PETHIT_V / g_sens;
#ifdef CW_ROPE
        if (A->p->rope || B->p->rope) hitv *= 0.6;               /* a pet swung on a rope hits harder than he looks */
#endif
        if (maxc > hitv) {                                /* a hard hit: whoever was not already flying is knocked down */
            double sp = 0.45 * maxc;
            if (!A->p->rb_on || A->p->st == ST_FALL) pet_knock(A->p, kx * sp, ky * sp - 170, 0);
            if (!B->p->rb_on || B->p->st == ST_FALL) pet_knock(B->p, -kx * sp, -ky * sp - 170, 0);
        }
    }
    for (int a = 0; a < np; a++) if (pc[a].p->rb_on && pc[a].mobile) {
        Pet *p = pc[a].p;
        for (int k = 0; k < p->nrb; k++) rb_update_world(&p->rb[k]);
        rb_sync_pet(p);
    }
}
/* ------------------------------------------------------------------ spawn/despawn */
static void spawn(int who, Pet *near_pet)
{
    Pet *p = &g_pets[who];
    if (p->alive) return;
    memset(p, 0, sizeof(*p));
    p->alive = 1; p->who = who; p->set = CHARS[who].set;
    p->facing = rnd(0, 1) ? -1 : 1;
    p->frame = F_POP; p->shown_frame = -1; p->walk_to = -1;
    p->next_blink = rnd(60, 140); p->chatter_t = rnd(500, 900);
    p->first_landing = 1; p->popping = 1; p->alpha = 0;
    p->work_l = work_l; p->work_t = work_t; p->work_r = work_r; p->work_b = work_b; p->dpi_k = 1;
    p->partner = -1; p->hp = HP_MAX;
    acc_load(p);
    if (who == WHO_CLOCKWISE && ini_get(L"Clockwise", L"teen_head", 0)) p->set = SET_TEEN;
    if (near_pet && near_pet->alive) { p->work_l = near_pet->work_l; p->work_t = near_pet->work_t; p->work_r = near_pet->work_r; p->work_b = near_pet->work_b; p->dpi_k = near_pet->dpi_k; }
    else plat_pet_monitor(p);
    rescale(p);
    double hw = half_w(p);
    p->py = p->work_b;
    p->plat = 0;
    if (near_pet && near_pet->alive) {
        double off = (rnd(0, 1) ? -1 : 1) * rnd(60, 110) * p->s;
        double lo = p->work_l + hw, hi = p->work_r - hw;
        if (near_pet->plat && on_ground(near_pet)) {
            if (near_pet->plat_x0 + 10 * p->s > lo) lo = near_pet->plat_x0 + 10 * p->s;
            if (near_pet->plat_x1 - 10 * p->s < hi) hi = near_pet->plat_x1 - 10 * p->s;
            if (lo > hi) lo = hi = near_pet->px;
            p->py = near_pet->plat_wt;
            p->plat = near_pet->plat; p->plat_bot = near_pet->plat_bot; p->plat_x0 = near_pet->plat_x0; p->plat_x1 = near_pet->plat_x1;
            p->plat_wl = near_pet->plat_wl; p->plat_wt = near_pet->plat_wt;
        }
        p->px = clampd(near_pet->px + off, lo, hi);
    } else {
        int span = (int)(p->work_r - p->work_l - 2 * hw - 40 * p->s);
        p->px = p->work_l + hw + 20 * p->s + (span > 0 ? rnd(0, span) : 0);
        p->py = p->work_b - 40 * p->s;
        int c[64], n = 0;                               /* ...or drops in on top of an app */
        for (int i = 0; i < g_nplats && n < 64; i++) {
            Plat *q = &g_plats[i];
            if (!q->bot && q->x1 - q->x0 > 2 * hw + 20 * p->s && q->y > p->work_t + 90 * p->s && q->y < p->work_b - 60 * p->s && q->x0 < p->work_r - hw && q->x1 > p->work_l + hw) c[n++] = i;
        }
        if (n && rnd(0, 99) < 45) {
            Plat *q = &g_plats[c[rand() % n]];
            p->px = clampd(q->x0 + hw + rnd(0, (int)(q->x1 - q->x0 - 2 * hw)), p->work_l + hw, p->work_r - hw);
            p->py = q->y - 30 * p->s;
        }
    }
    p->vx = 0; p->vy = near_pet && near_pet->alive ? -13 * sqrt(p->s) * TPS : -3 * sqrt(p->s) * TPS;
    p->flight = FLIGHT_ANY;
    set_state(p, ST_FALL, 0);

    plat_pet_create(p);
    present(p);
}

static int g_bring;                             /* "bring all friends": one every few ticks, so nothing stalls */
static void bring_tick(void)
{
    static int wait;
    if (!g_bring || ++wait < 4) return;
    wait = 0;
    for (int i = 0; i < WHO_COUNT; i++) if (!g_pets[i].alive) { spawn(i, NULL); return; }
    g_bring = 0;
}
static void despawn(Pet *p)
{
    if (!p->alive) return;
    p->alive = 0;
    for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive && g_pets[i].partner == p->who) { g_pets[i].partner = -1; if (on_ground(&g_pets[i])) set_state(&g_pets[i], ST_STAND, 40); }
    plat_blood_release(p);
    plat_pet_destroy(p);
    for (int k = 0; k < SLOT_COUNT; k++) { free(p->wear[k].px); p->wear[k].px = NULL; }
    free(p->cimg); p->cimg = NULL; free(p->dress); p->dress = NULL;
    for (int f = 0; f < 2; f++) for (int i = 0; i < NF; i++) { free(p->frm[f][i]); p->frm[f][i] = NULL; rb_free(&p->shp[f][i]); }
    for (int i = 0; i < RB_MAXB; i++) rb_free(&p->rb[i]);
    for (int f = 0; f < 6; f++) for (int l = 0; l < L_COUNT; l++) { free(p->lay[f][l]); p->lay[f][l] = NULL; free(p->lhalo[f][l]); p->lhalo[f][l] = NULL; rb_free(&p->part[f][l]); }
    p->rb_on = 0; p->limbs = 0;
    free(p->rot_buf); p->rot_buf = NULL; p->rot_cap = 0;
    p->wnd = p->bub = 0;
    if (alive_count() == 0) plat_quit();
}
static Pet *pet_by_win(Window w)
{
    for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive && (g_pets[i].wnd == w || g_pets[i].bub == w)) return &g_pets[i];
    return NULL;
}


/* ------------------------------------------------------------------ gun mode
   A shot makes him go limp right where he is (jointed ragdoll), kicks the part that was hit with a real impulse
   (so it spins), leaves a wound on that spot and sprays blood. Enough hits and he stays down until revived. */
static int any_dead(void)
{
    for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive && g_pets[i].dead) return 1;
    return 0;
}

static void scare_others(Pet *v)
{
    for (int i = 0; i < WHO_COUNT; i++) {
        Pet *o = &g_pets[i];
        if (o == v || !o->alive || o->dead || o->st == ST_BYE || o->rb_on || o->scared_cd > 0) continue;
        o->scared_cd = rnd(110, 220);
        if (rnd(0, 99) < 60) say(o, pick(CHARS[o->who].scared), 55);
        if (on_ground(o) && o->st != ST_CROUCH) {
            end_inter(o);
            o->walk_to = -1; o->walk_follow = 0; o->pending = 0; o->sit_sleep = 0; o->edge_pending = 0;
            if (rnd(0, 99) < 65) {                       /* run away from it */
                o->facing = v->px < o->px ? 1 : -1;
                set_state(o, ST_WALK, rnd(40, 75)); o->run_t = 75;
            } else set_state(o, ST_SURPRISE, 20);
        }
    }
}

static void go_down(Pet *p)
{
    p->dead = 1; p->dead_rest = 0; p->hp = 0;
    if (p->b_life > 0) p->b_life = 1;                    /* his speech bubble goes away */
    for (int i = 0; i < WHO_COUNT; i++) {
        Pet *o = &g_pets[i];
        if (o == p || !o->alive || o->dead || o->st == ST_BYE) continue;
        say(o, DOWN[o->who][p->who], 90);
        o->scared_cd = 160;
        if (!o->rb_on && on_ground(o) && rnd(0, 99) < 55) go_hang_out(o, p->who, IT_MOURN);
    }
}

/* go limp right where he is, whatever he was doing */
static void force_ragdoll(Pet *p)
{
    if (p->st == ST_WHANG || p->st == ST_EDGE) { release_scripted(p, 1); return; }
    end_inter(p);
    if (!p->rb_on || (p->st == ST_GETUP && !p->limbs)) {
        int fr = p->st == ST_SIT ? (p->sit_sleep ? F_SLEEP : F_SIT) : on_ground(p) ? F_STAND : F_FALL0;
        double vx = p->st == ST_FALL ? p->vx : 0, vy = p->st == ST_FALL ? p->vy : 0;
        rb_begin_body(p, fr, p->px, p->py + p->hop, p->angle, vx, vy, 0);
    } else if (!p->limbs && !stand_body(p) && !sit_body(p) && p->rb_frame != F_FALL0) rb_switch_frame(p, F_FALL0);
    p->plat = 0; p->leave_win = 0; p->popping = p->jumping = 0; p->hang_phase = 0; p->hop = 0;
    if (p->weld_on) { if (p->nrj > 0) p->nrj--; p->weld_on = 0; }
    p->flight = FLIGHT_ANY; p->tgt_kind = TGT_NONE; p->tgt_win = 0;
    memset(p->dec_st, 0, sizeof p->dec_st);
    p->walk_to = -1; p->walk_follow = 0; p->pending = 0; p->sit_sleep = 0; p->edge_pending = 0;
    if (p->st != ST_RAGDOLL) set_state(p, ST_RAGDOLL, 0);
    p->rest_t = 0;
    limbs_begin(p);
}

/* the front-most body part under a screen point (or the nearest one) */
static int body_at(Pet *p, double x, double y)
{
    if (p->limbs)
        for (int l = L_COUNT - 1; l >= 0; l--) {
            int bi = p->bidx[l]; double d, nx, ny;
            if (bi >= 0 && pc_inside(&p->rb[bi], x, y, &d, &nx, &ny)) return bi;
        }
    int best = 0; double bd = 1e18;
    for (int i = 0; i < p->nrb; i++) {
        RBody *b = &p->rb[i];
        for (int k = 0; k < b->n; k++) {
            double d = (b->wx[k] - x) * (b->wx[k] - x) + (b->wy[k] - y) * (b->wy[k] - y);
            if (d < bd) { bd = d; best = i; }
        }
    }
    return best;
}

static void shoot_pet(Pet *p, double x, double y)
{
    if (!p->alive || p->st == ST_BYE || p->dragging || p->st == ST_DRAG) return;
    force_ragdoll(p);
    if (!p->rb_on || p->nrb < 1) return;
    for (int i = 0; i < p->nrb; i++) rb_update_world(&p->rb[i]);
    const Weapon *wp = &WEAPONS[g_weapon];
    int bi = body_at(p, x, y);
    RBody *b = &p->rb[bi];
    int head;
    if (p->limbs) head = p->bidx[L_HEAD] == bi;
    else { double hx, hy, hr = FS(p)->head_r10 * 0.1 * p->s; head_center(p, &hx, &hy); head = (x - hx) * (x - hx) + (y - hy) * (y - hy) < hr * hr * 1.2; }
    double dir = x < b->x ? 1.0 : -1.0;                    /* knocked away from the side that was hit */
    if (fabs(x - b->x) < 1.5 * p->s) dir = rnd(0, 1) ? 1.0 : -1.0;
    double k = 0.85 + 0.3 * rand() / (double)RAND_MAX;
    rb_apply(b, dir * wp->imp * k, -wp->imp * 0.32, x - b->x, y - b->y);
    for (int i = 0; i < p->nrb; i++) { p->rb[i].vx += dir * wp->shove; p->rb[i].vy -= wp->shove * 0.45; }
    p->rest_t = 0; p->dead_rest = 0;
    /* wounds where the bullet(s) went in, blood out the other way */
    float pts[11][2], ox = 0, oy = 0, hr = FS(p)->head_r10 * 0.1f * (float)p->s;
    int rigid = world_pts(p, pts), fi = (p->limbs && p->rb_on) ? (p->rb_fi & 1) : p->facing > 0;
    Blood *bl = plat_blood(p, &ox, &oy);
    if (bl) { bl->s = (float)p->s; bl->g = 0.62f * (float)p->s; }
    for (int pel = 0; pel < wp->pellets; pel++) {
        float px_ = (float)x, py_ = (float)y;
        if (pel) { px_ += bl_frand(-9, 9) * (float)p->s; py_ += bl_frand(-9, 9) * (float)p->s; }
        Wound w; wound_make(&w, (const float(*)[2])pts, rigid, fi, (float)p->s, px_, py_, hr);
        if (pel == 0 && g_weapon == GUN_SHOTGUN) w.size *= 1.2f;
        wound_add(p->wounds, &p->nwounds, &w);
        if (bl) bl_spray(bl, px_ - ox, py_ - oy, (float)dir, -0.25f, wp->drops + (head ? 8 : 0), wp->power);
    }
    p->gen++;
    p->flash_t = 3; p->flash_x = x; p->flash_y = y;
    p->was_thrown = 0; p->bleed_t = rnd(8, 25); p->bleed_left = 1300;
    if (p->dead) return;
    p->hp -= wp->dmg * (head ? 2.0f : 1.0f);
    if (p->hp <= 0) { go_down(p); return; }
    if (g_weapon != GUN_MACHINE || p->shot_cd <= 0) { say(p, pick(CHARS[p->who].shot), 45); p->shot_cd = 30; }
    scare_others(p);
}

static void revive(Pet *p)
{
    if (!p->alive || !p->dead) return;
    p->dead = 0; p->dead_rest = 0; p->hp = HP_MAX; p->nwounds = 0; p->bleed_left = 0; p->gen++;
    plat_blood_release(p);
    p->was_thrown = 0;
    if (p->st == ST_RAGDOLL && p->rb_on && !p->dragging) {           /* gets up where he lies */
        if (sit_body(p) && !p->limbs) rb_switch_frame(p, F_FALL0);
        p->rd_phi0 = p->rb[0].phi; p->rd_ax = p->px;
        attach_plat(p, p->dead_on, p->plat_bot);
        p->vx = p->vy = 0; p->rg_t = 0;
        set_state(p, ST_GETUP, 0);
    }
    say(p, pick(CHARS[p->who].revive), 80);
    for (int i = 0; i < WHO_COUNT; i++) {
        Pet *o = &g_pets[i];
        if (o == p || !o->alive || o->dead || o->rb_on || o->st == ST_BYE) continue;
        if (o->st == ST_SIT && !o->sit_sleep) set_state(o, ST_STAND, rnd(20, 60));
        if (rnd(0, 99) < 60) say(o, pick(CHARS[o->who].comfort), 70);
    }
}

static void patch_up(Pet *p)
{
    if (!p->alive || p->dead) return;
    p->nwounds = 0; p->gen++; p->hp = HP_MAX; p->bleed_left = 0;
    say(p, pick(CHARS[p->who].patch), 60);
}

/* every 30 ms: trickles grow, drips fall off his wounds, a pool spreads under him while he is down */
static void bleed_tick(Pet *p)
{
    if (!p->nwounds || p->st == ST_BYE) return;
    if (wounds_tick(p->wounds, p->nwounds)) p->gen++;
    if (p->bleed_left > 0) p->bleed_left--;
    float ox = 0, oy = 0;
    if ((p->dead || p->bleed_left > 0) && --p->bleed_t <= 0) {
        p->bleed_t = p->dead ? rnd(6, 16) : rnd(30, 80);
        Blood *b = plat_blood(p, &ox, &oy);
        if (b) {
            float pts[11][2], x, y;
            int rigid = world_pts(p, pts), fi = (p->limbs && p->rb_on) ? (p->rb_fi & 1) : p->facing > 0;
            wound_xy(&p->wounds[rand() % p->nwounds], (const float(*)[2])pts, rigid, fi, (float)p->s, &x, &y);
            b->s = (float)p->s; b->g = 0.62f * (float)p->s;
            bl_drip(b, x - ox, y - oy);
        }
    }
    if (p->dead && p->dead_rest && (p->st_t & 3) == 0) {
        Blood *b = plat_blood(p, &ox, &oy);
        if (b) bl_pool(b, p, (float)(p->pool_x - ox), (float)(p->pool_y - oy), (void *)(uintptr_t)p->dead_on, 20 * (float)p->s);
    }
}

static void set_gun(int on)
{
    g_gun = on;
    if (!on) return;
    for (int i = 0; i < WHO_COUNT; i++) {
        Pet *o = &g_pets[i];
        if (!o->alive || o->dead || o->rb_on || o->st == ST_BYE) continue;
        say(o, pick(CHARS[o->who].scared), 60);
        o->scared_cd = 60;
        if (on_ground(o) && o->st != ST_CROUCH) { end_inter(o); set_state(o, ST_SURPRISE, 20); }
    }
}

/* double-click: a little hop on the spot */
static void pet_hop(Pet *p)
{
    if (!on_ground(p) || p->rb_on || p->st == ST_BYE || p->dead || p->st == ST_CROUCH) return;
    end_inter(p);
    p->flight = FLIGHT_ANY; p->tgt_kind = TGT_NONE; p->tgt_win = 0;
    p->jvx = 0; p->jvy = -16.0 * sqrt(p->s); p->self_hop = 1; p->hop_soft = 1;
    set_state(p, ST_CROUCH, 5);
    say(p, pick(CHARS[p->who].hop), 45);
}

/* a picture chosen with "Custom image..." */
static int custom_set(Pet *p, const wchar_t *path)
{
    int w, h;
    uint32_t *img = plat_load_image(path, &w, &h);
    if (!img) return 0;
    free(p->cimg); p->cimg = img; p->cimg_w = w; p->cimg_h = h;
    wcsncpy(p->cpath, path, 259); p->cpath[259] = 0;
    p->cworn = 1;
    acc_rebuild(p); acc_save(p);
    return 1;
}

static void plat_blood_clear(void);

/* ------------------------------------------------------------------ menu commands */
/* who turns up when the app starts: Clockwise, unless somebody else was made the default */
static int default_who(void) { int w = ini_get(L"General", L"default_pet", 0); return w >= 0 && w < WHO_COUNT ? w : 0; }
static void hang_with(Pet *p, int other);
static void hang_group(Pet *p, int count);
static void handle_cmd(Pet *p, int cmd)
{
    if (p && cmd >= IDM_WITH && cmd < IDM_WITH + WHO_COUNT) { evil_touch(p); hang_with(p, cmd - IDM_WITH); return; }
    if (p && cmd >= IDM_WITH_N && cmd < IDM_WITH_N + 5) { evil_touch(p); hang_group(p, cmd - IDM_WITH_N); return; }
    if (cmd == IDM_MAKE_DEFAULT) { if (p) { ini_put(L"General", L"default_pet", p->who); say(p, L"i'm first now", 45); } return; }
    if (cmd == IDM_WINMOVE) { g_winmove = !g_winmove; ini_put(L"General", L"move_windows", g_winmove); return; }
    if (cmd >= IDM_BRING && cmd < IDM_BRING + WHO_COUNT) { spawn(cmd - IDM_BRING, NULL); return; }
    if (cmd >= IDM_SET && cmd < IDM_SET + 50) {
        int g = (cmd - IDM_SET) / 10, o = (cmd - IDM_SET) % 10;
        if (g < 5 && o < 5 && SET_OPT[g][o]) { g_set_sel[g] = o; settings_apply(); settings_save(); }
        return;
    }
#ifdef CW_ROPE
    if (cmd >= IDM_ROPE && cmd < IDM_ROPE + WHO_COUNT) {
        Pet *q = &g_pets[cmd - IDM_ROPE];
        if (q->rope) rope_detach(q);
        else { int n = 0; for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive && g_pets[i].rope) n++; rope_attach(q, (150 + 38 * (n % 6)) * q->s); }
        return;
    }
    if (cmd >= IDM_ROPE_LEN && cmd < IDM_ROPE_LEN + ROPE_LENS) {
        g_rope_k = cmd - IDM_ROPE_LEN; ini_put(L"General", L"rope_len", g_rope_k);
        for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive && g_pets[i].rope) { g_pets[i].rope_len = g_pets[i].rope_base * ROPE_MULT[g_rope_k]; g_pets[i].rope_init = 0; }
        return;
    }
    if (cmd == IDM_ROPE_CLEAR) { for (int i = 0; i < WHO_COUNT; i++) rope_detach(&g_pets[i]); return; }
#endif
    if (cmd >= IDM_WEAPON && cmd < IDM_WEAPON + GUN_COUNT) {
        g_weapon = cmd - IDM_WEAPON; ini_put(L"Gun", L"weapon", g_weapon);
        if (!g_gun) set_gun(1);
        return;
    }
    switch (cmd) {
    case IDM_TINY: case IDM_MEDIUM: case IDM_BIG:
        g_size = cmd == IDM_TINY ? SIZE_TINY : cmd == IDM_MEDIUM ? SIZE_MEDIUM : SIZE_BIG;
        for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive) { rescale(&g_pets[i]); g_pets[i].b_life = 1; }
        ini_put(L"General", L"size", cmd == IDM_TINY ? 0 : cmd == IDM_MEDIUM ? 1 : 2);
        return;
    case IDM_BYE_ALL:
        for (int i = 0; i < WHO_COUNT; i++) begin_bye(&g_pets[i]);
        return;
    case IDM_GUN: set_gun(!g_gun); return;
    case IDM_GUNSND: g_gun_sound = !g_gun_sound; ini_put(L"Gun", L"sound", g_gun_sound); return;
#ifdef CW_CURSOR_GRAB
    case IDM_CGRAB: g_cgrab = !g_cgrab; ini_put(L"General", L"cursor_grab", g_cgrab); return;
#endif
    case IDM_CLEAN: plat_blood_clear(); return;
    case IDM_REVIVE_ALL:
        for (int i = 0; i < WHO_COUNT; i++) {
            if (!g_pets[i].alive) continue;
            if (g_pets[i].dead) revive(&g_pets[i]); else if (g_pets[i].nwounds) patch_up(&g_pets[i]);
        }
        return;
    }
    if (!p || !p->alive) return;
    if (cmd == IDM_GROUP) { if (!ev_start(p, 0)) say(p, L"need 3 of us together!", 70); return; }
    if (cmd == IDM_TRICK) { if (on_ground(p)) { end_inter(p); if (p->st == ST_SIT) set_state(p, ST_STAND, 40); try_act(p); } return; }
    if (cmd == IDM_BRIDGE) { if (!start_bridge()) say(p, L"need 3+ of us and two windows with a gap", 90); return; }
    if (cmd == IDM_SHAKE) { if (!start_shake(p)) say(p, L"put me on a window first", 70); return; }
    if (cmd == IDM_PULL) { if (!start_pull() && !start_hang_party()) say(p, L"need two of us at a window", 70); return; }
    if (cmd == IDM_STRETCH) { if (!start_stretch()) say(p, L"need two of us near a window", 70); return; }
    if (cmd >= IDM_GH && cmd <= IDM_GHNO) {
        if (!start_github(p, cmd == IDM_GH ? -1 : cmd == IDM_GHYES)) say(p, g_pets[WHO_TREY].alive ? L"trey has to be next to us" : L"...", 70);
        return;
    }
    if (cmd == IDM_BOOST) { if (!start_boost(p)) say(p, L"need two helpers next to me", 80); return; }
    if (cmd == IDM_CEIL) { if (on_ground(p)) { if (p->st == ST_SIT) set_state(p, ST_STAND, 40); if (!try_ceiling(p)) say(p, L"can't", 40); } return; }
    if (cmd == IDM_BOTTOM) { if (on_ground(p)) { end_inter(p); g_only_bot = 1; int ok = try_jump(p); g_only_bot = 0; if (!ok) say(p, L"can't reach one", 60); } return; }
    if (cmd == IDM_REVIVE) { revive(p); return; }
    if (cmd == IDM_PATCH) { patch_up(p); return; }
    int wardrobe = (cmd >= IDM_ACC && cmd < IDM_ACC + ACC_COUNT) || (cmd >= IDM_CSLOT && cmd < IDM_CSIZE + 3) ||
                   cmd == IDM_ACC_CLEAR || cmd == IDM_CUSTOM_DEL || cmd == IDM_EVIL;
    if (p->dead && cmd != IDM_BYE_ONE && !wardrobe) return;
    if (cmd == IDM_EVIL) {
        p->evil = !p->evil; acc_rebuild(p); acc_save(p);
        if (p->evil) { say(p, EVIL_LINES[p->who], 130); plat_evil_sound(0); }
        return;
    }
    if (!wardrobe && cmd != IDM_BYE_ONE) evil_touch(p);
    if (cmd >= IDM_ACT && cmd < IDM_ACT + WHO_COUNT * 4) {
        int other = (cmd - IDM_ACT) / 4, kind = (cmd - IDM_ACT) % 4;
        static const int its[4] = { IT_TALK, IT_HUG, IT_TAG, IT_WAVE };
        Pet *o = &g_pets[other];
        if (!o->alive || o->dead || o->rb_on || p->rb_on || !on_ground(p)) return;
        if (o->plat != p->plat) { say(p, pick(CHARS[p->who].stare), 50); return; }      /* can't reach them */
        go_hang_out(p, other, its[kind]);
        return;
    }
    if (cmd >= IDM_ACC && cmd < IDM_ACC + ACC_COUNT) {
        int i = cmd - IDM_ACC, sl = cw_acc[i].slot;
        if (p->cworn && p->cslot == sl) { p->cworn = 0; p->acc[sl] = i; }
        else p->acc[sl] = p->acc[sl] == i ? -1 : i;
        acc_rebuild(p); acc_save(p);
        return;
    }
    if (cmd >= IDM_CSLOT && cmd < IDM_CSLOT + SLOT_COUNT) {
        int sl = cmd - IDM_CSLOT;
        if (p->cworn && p->cslot == sl) p->cworn = 0; else { p->cslot = sl; p->cworn = 1; }
        acc_rebuild(p); acc_save(p);
        return;
    }
    if (cmd >= IDM_CSIZE && cmd < IDM_CSIZE + 3) {
        p->csize = cmd - IDM_CSIZE; p->cworn = 1;
        acc_rebuild(p); acc_save(p);
        return;
    }
    switch (cmd) {
    case IDM_ACC_CLEAR:
        for (int k = 0; k < SLOT_COUNT; k++) p->acc[k] = -1;
        p->cworn = 0; p->evil = 0;
        acc_rebuild(p); acc_save(p);
        break;
    case IDM_CUSTOM_DEL:
        free(p->cimg); p->cimg = NULL; p->cworn = 0; p->cpath[0] = 0;
        acc_rebuild(p); acc_save(p);
        break;
    case IDM_SAY: say(p, pick(CHARS[p->who].idle), 85); break;
    case IDM_WAVE: if (on_ground(p)) { end_inter(p); set_state(p, ST_WAVE, 60); } break;
    case IDM_SIT: if (on_ground(p)) { end_inter(p); p->sit_sleep = 0; set_state(p, ST_SIT, rnd(500, 900)); } break;
    case IDM_FOLLOW: if (on_ground(p)) { end_inter(p); p->walk_follow = 1; p->walk_to = -1; set_state(p, ST_WALK, 400); } break;
    case IDM_JUMP:
        if (on_ground(p)) {
            end_inter(p);
            if (!try_jump(p)) { p->flight = FLIGHT_TARGET; p->tgt_kind = TGT_FLOOR; p->jvx = 0; p->jvy = -19 * sqrt(p->s); set_state(p, ST_CROUCH, 6); }
        }
        break;
    case IDM_HANG:
        if (on_ground(p)) { end_inter(p); if (!try_hang(p)) say(p, pick(CHARS[p->who].stare), 60); }
        break;
    case IDM_EDGE:
        if (on_ground(p)) { end_inter(p); if (!(p->plat && try_edge(p))) say(p, pick(CHARS[p->who].stare), 60); }
        break;
    case IDM_CLIMB_UP: case IDM_CLIMB_DOWN:
        if (on_ground(p)) { end_inter(p); if (!try_climb_wall(p, cmd == IDM_CLIMB_UP ? 1 : 2)) say(p, pick(CHARS[p->who].stare), 60); }
        break;
    case IDM_HEAD:
        p->set = p->set == SET_CLOCK ? SET_TEEN : SET_CLOCK;
        rescale(p);
        ini_put(L"Clockwise", L"teen_head", p->set == SET_TEEN);
        say(p, p->set == SET_TEEN ? L"wh,at h,appened to m,y h,ead" : L"o,h th,ere it is", 60);
        break;
    case IDM_BYE_ONE: begin_bye(p); break;
    case IDM_BYE_OTHERS: g_bring = 0; for (int i = 0; i < WHO_COUNT; i++) if (&g_pets[i] != p) begin_bye(&g_pets[i]); break;
    }
}

/* ------------------------------------------------------------------ the driver */
static void core_init(void)
{
    world_init();
    int sz = ini_get(L"General", L"size", 0);
    g_size = sz == 1 ? SIZE_MEDIUM : sz == 2 ? SIZE_BIG : SIZE_TINY;
    g_weapon = ini_get(L"Gun", L"weapon", GUN_PISTOL);
    if (g_weapon < 0 || g_weapon >= GUN_COUNT) g_weapon = GUN_PISTOL;
    g_gun_sound = ini_get(L"Gun", L"sound", 1) != 0;
#ifdef CW_CURSOR_GRAB
    g_cgrab = ini_get(L"General", L"cursor_grab", 1) != 0;
#ifdef CW_ROPE
    g_rope_k = ini_get(L"General", L"rope_len", 2); if (g_rope_k < 0 || g_rope_k >= ROPE_LENS) g_rope_k = 2;
#endif
    g_cg_next = (unsigned)(12 * TPS);                                  /* not in the first few seconds */
#endif
}

/* ------------------------------------------------------------------ Evil Gotham: laser eyes, then dust on the wind */
#ifdef CW_ROPE
#define DUST_N ((FX_IDS - FX_BEAMS) * ROPE_N)
static struct { float x, y, vx, vy; int life; } g_dust[DUST_N];
static int g_beam_t, g_beam[2][4], g_fx_on;
static void laser_beams(Pet *w, Pet *v)
{
    double hx, hy, tx, ty; head_center(w, &hx, &hy); head_center(v, &tx, &ty);
    double k = FS(w)->acc_r10 * 0.1 * w->s * 2.6 / 350.0;           /* screen px per picture px */
    for (int e = 0; e < 2; e++) {
        g_beam[e][0] = (int)lround(hx + (e ? 68 : -70) * k); g_beam[e][1] = (int)lround(hy - 28 * k);
        g_beam[e][2] = (int)lround(tx + (e ? 3 : -3) * v->s); g_beam[e][3] = (int)lround(ty + 8 * v->s);
    }
    g_beam_t = 14;
    plat_evil_sound(1);
}
static void zap(Pet *w, Pet *v)
{
    laser_beams(w, v);
    double tx, ty; head_center(v, &tx, &ty);
    double hw = half_w(v), ht = stand_height(v);
    for (int i = 0; i < DUST_N; i++) {
        double x = v->px + rnd(-100, 100) * 0.01 * hw, y = v->py - rnd(0, 100) * 0.01 * ht;
        if (v->rb_on && v->nrb > 0) { RBody *b = &v->rb[i % v->nrb]; x = b->x + rnd(-50, 50) * 0.008 * b->sw; y = b->y + rnd(-50, 50) * 0.008 * b->sh; }
        g_dust[i].x = (float)x; g_dust[i].y = (float)y;
        g_dust[i].vx = (float)(rnd(20, 420) * v->s); g_dust[i].vy = (float)(rnd(-160, 60) * v->s);
        g_dust[i].life = rnd(25, 75);
    }
    despawn(v);
}
static void fx_frame(void)
{
    for (int i = 0; g_zapq && i < WHO_COUNT; i++) if (g_zapq & (1u << i)) {
        g_zapq &= ~(1u << i);
        Pet *w = evil_wearer();
        if (w && g_pets[i].alive && !g_pets[i].evil) zap(w, &g_pets[i]);
    }
    int any = g_beam_t > 0;
    if (g_beam_t > 0) g_beam_t--;
    for (int e = 0; e < FX_BEAMS; e++) if (any) plat_rope(WHO_COUNT + e, g_beam_t > 0 ? g_beam[e] : NULL, g_beam_t > 0 ? 2 : 0);
    int live = 0;
    for (int b = 0; b < FX_IDS - FX_BEAMS; b++) {
        int xy[ROPE_N * 2], n = 0;
        for (int k = 0; k < ROPE_N; k++) {
            int i = b * ROPE_N + k;
            if (g_dust[i].life <= 0) continue;
            g_dust[i].life--; g_dust[i].vx += 9.0f; g_dust[i].vy += (float)(rnd(-14, 16));
            g_dust[i].x += g_dust[i].vx * (float)FRAME_DT; g_dust[i].y += g_dust[i].vy * (float)FRAME_DT;
            xy[n * 2] = (int)lround(g_dust[i].x); xy[n * 2 + 1] = (int)lround(g_dust[i].y); n++; live = 1;
        }
        if (g_fx_on) plat_rope(WHO_COUNT + FX_BEAMS + b, n ? xy : NULL, n); else if (n) { plat_rope(WHO_COUNT + FX_BEAMS + b, xy, n); }
    }
    g_fx_on = live;
}
#else
static void laser_beams(Pet *w, Pet *v) { (void)w; (void)v; plat_evil_sound(1); }
#endif

/* one 60 Hz frame for everyone. legacy: a 30 ms behaviour tick is due too; refreshed: the window list is new */
static void core_frame(int legacy, int refreshed)
{
    g_frame++;
    for (int i = 0; i < WHO_COUNT; i++) {
        Pet *p = &g_pets[i];
        if (!p->alive) continue;
        if (legacy) { plat_pet_monitor(p); track_plat(p, refreshed); step(p); }
        if (!p->alive) continue;
        phys_frame(p);
        if (p->st == ST_BYE && p->alpha <= 0) { despawn(p); continue; }
    }
    if (legacy) { static int once; if (!once) { once = 1; g_winmove = ini_get(L"General", L"move_windows", 1); } bring_tick(); ev_tick(); wp_tick(); }
    pets_collide();
    for (int i = 0; i < WHO_COUNT; i++) {
        Pet *p = &g_pets[i];
        if (!p->alive) continue;
        present(p);
        if (legacy) bubble_tick(p);
    }
#ifdef CW_ROPE
    {   static char on[WHO_COUNT];
        for (int i = 0; i < WHO_COUNT; i++) {
            Pet *p = &g_pets[i];
            if (p->alive && ((p->rope && p->rope_init) || p->web)) {
                int xy[ROPE_N * 2];
                for (int k = 0; k < ROPE_N; k++) { xy[k * 2] = (int)lround(p->rope_x[k]); xy[k * 2 + 1] = (int)lround(p->rope_y[k]); }
                plat_rope(i, xy, ROPE_N); on[i] = 1;
            } else if (on[i]) { plat_rope(i, NULL, 0); on[i] = 0; }
        }
        fx_frame();
        plat_rope(-1, NULL, 0);                                           /* end of batch: redraw */
    }
#endif
}
