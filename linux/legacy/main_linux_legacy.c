/*
 * Clockwise & family desktop pets - Linux/X11 port of src/main.c
 * Same characters/behaviour as the Win32 original, plus:
 *  1. SWING & THROW: while dragged the pet is a pendulum hanging from the
 *     cursor; circling the mouse winds it up (even into full loops).
 *     Release velocity = cursor velocity + swing tangential velocity.
 *  2. RAGDOLL & GET-UP: hard throws/landings tumble (drawn rotated),
 *     bounce/slide, settle, then rotate back upright and wander off.
 *  3. ONE LANDING PLATFORM PER THROW: at release the flight is simulated,
 *     every window top the arc crosses (plus the floor) is listed, and ONE
 *     surface is picked by weighted random choice. Only that surface can
 *     catch the pet this flight - it flies over the others, so it won't
 *     stick to the topmost window. Window moves/closes => falls to floor.
 *     Planned hops pick their target the same way up front. Gentle drops
 *     keep original behaviour (land on first edge crossed).
 *  4. WALKING ON APPS: window-top platforms via X11/EWMH, as in original.
 * X11 only: on Wayland this runs via XWayland; native Wayland windows
 * expose no global geometry to X11 clients, so only X11/XWayland windows
 * are platforms (the floor always works). Right-click = menu (no tray).
 * Usage: ./Clockwise [tiny|medium|big]
 */
#define _POSIX_C_SOURCE 200809L
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>
#include <poll.h>
#include <errno.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/cursorfont.h>
#include <X11/extensions/shape.h>
#include <X11/extensions/Xrender.h>
#include <X11/Xft/Xft.h>
#include "frames.h"
#include "pixels.h"
#include "puff.h"
#include "icon_png.h"
#include "physics.h"
#include <sys/stat.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/types.h>

#define TICK_MS 30                 /* behaviour tick (walking, idling, timers) */
#define TPS     (1000.0 / TICK_MS) /* behaviour ticks per second */
static double g_dt = 1.0 / 60.0;     /* simulated seconds per frame (slow motion shrinks it) */
#define FRAME_DT g_dt              /* physics + drawing run at a fixed 60 Hz, independent of X events */
#define FRAME_REAL (1.0 / 60.0)    /* real seconds per frame */
#define SRC_W   (CW_GRID_W * CW_SS)
#define SRC_H   (CW_GRID_H * CW_SS)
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
       IDM_BYE_ONE, IDM_BYE_ALL, IDM_JUMP, IDM_HANG, IDM_EDGE, IDM_BRING = 200, IDM_SET = 300 };
enum { ST_STAND, ST_WALK, ST_SIT, ST_FALL, ST_LAND, ST_DRAG, ST_WAVE, ST_SURPRISE, ST_PET,
       ST_CROUCH, ST_BYE, ST_RAGDOLL, ST_GETUP, ST_WHANG, ST_EDGE };
enum { WHO_CLOCKWISE, WHO_CCW, WHO_MINA, WHO_YOTTSU, WHO_COUNT };
enum { FLIGHT_ANY, FLIGHT_TARGET };
enum { TGT_NONE, TGT_FLOOR, TGT_PLAT, TGT_HANG };

static const double SIZE_TINY = 0.72, SIZE_MEDIUM = 1.0, SIZE_BIG = 1.4;

/* ------------------------------------------------------------------ who says what */
typedef struct { const wchar_t *const *v; int n; } Lines;
#define LN(arr) { arr, (int)(sizeof(arr) / sizeof(arr[0])) }

/* Clockwise: commas in the middle of words */
static const wchar_t *CW_IDLE[] = { L"h,,i", L"t,engo s,ue\x00f1o,,", L"w,hy am i on y,our s,creen", L"i'm j,ust a c,lock ;-;",
    L"n,obody n,otices m,e huh", L"d,on't a,sk me wh,at t,ime it is", L"\x00bfq,u\x00e9 h,aces?", L"b,ored,,",
    L"m,y b,ack h,urts", L"...", L"h,,ello?? a,nyone??", L"i n,eed a n,ap" };
static const wchar_t *CW_CLICK[] = { L"h,ey!!", L"d,on't p,oke m,e", L"\x00bf\x00a1q,u\x00e9!?", L"ow,,", L"w,hat d,o y,ou w,ant ;-;", L"st,op it,,", L"wh,at" };
static const wchar_t *CW_DRAG[] = { L"p,ut m,e d,own", L"AAAA,,A", L"n,o n,o n,o", L"b,\x00e1j,ame!!", L"w,here are we g,oing" };
static const wchar_t *CW_LAND[] = { L"ow,,", L"r,ude,,", L"m,y h,ead,,", L"w,hy,," };
static const wchar_t *CW_WAKE[] = { L"\x00bfq,u\x00e9?! i w,as s,leeping", L"h,uh?? wh,o", L"f,ive m,ore m,inutes,," };
static const wchar_t *CW_PET[]  = { L"...th,anks", L"mm,,", L"o,kay th,at's n,ice", L"d,on't t,ell a,nyone", L"\x2665" };
static const wchar_t *CW_WAVE[] = { L"h,,i", L"h,,i h,i" };
static const wchar_t *CW_HI[]   = { L"ar,io" };
static const wchar_t *CW_BYE[]  = { L"ari,O" };
static const wchar_t *CW_ZZZ[]  = { L"z,,z,,Z" };

/* Counterclockwise: lowercase, bubbly, "yams" */
static const wchar_t *CC_IDLE[] = { L"heyyy", L"yams!!", L"where's my brother lol", L"im so bored", L"ooo shiny screen", L"hiii :D",
    L"yams yams yams", L"lets gooo", L"whatcha doin", L"this is so yams" };
static const wchar_t *CC_CLICK[] = { L"hey!!", L"lol what", L"boop", L"yams?", L"hehe stop" };
static const wchar_t *CC_DRAG[] = { L"wheee!!", L"put me down lol", L"WAIT WAIT", L"yams!!!" };
static const wchar_t *CC_LAND[] = { L"oof lol", L"im ok!!", L"again!!" };
static const wchar_t *CC_WAKE[] = { L"huh?? im up im up", L"five more mins" };
static const wchar_t *CC_PET[]  = { L"hehe \x2665", L"aww ty!!", L"yams \x2665", L"more pls" };
static const wchar_t *CC_WAVE[] = { L"hiii!!", L"heyyy" };
static const wchar_t *CC_HI[]   = { L"hiii!!" };
static const wchar_t *CC_BYE[]  = { L"byeee \x2665" };
static const wchar_t *CC_ZZZ[]  = { L"zzz" };

/* Mina: calm */
static const wchar_t *MI_IDLE[] = { L"...", L"hello.", L"it's quiet here.", L"have you eaten?", L"where did he wander off to...",
    L"take a break, okay?", L"hm." };
static const wchar_t *MI_CLICK[] = { L"yes?", L"hm?", L"please don't.", L"...what is it?" };
static const wchar_t *MI_DRAG[] = { L"put me down, please.", L"...really?", L"this is undignified." };
static const wchar_t *MI_LAND[] = { L"...ow.", L"careful." };
static const wchar_t *MI_WAKE[] = { L"...hm? i'm awake.", L"you woke me." };
static const wchar_t *MI_PET[]  = { L"...thank you.", L"\x2665", L"that's nice." };
static const wchar_t *MI_WAVE[] = { L"hello.", L"hi." };
static const wchar_t *MI_HI[]   = { L"hello." };
static const wchar_t *MI_BYE[]  = { L"goodbye." };
static const wchar_t *MI_ZZZ[]  = { L"..." };

/* Yottsu: a ball of sunshine */
static const wchar_t *YO_IDLE[] = { L"hi hi hi!!", L"what are we doing today??", L"this is fun!!", L"dad!! look!!", L"mom!!", L"hehe",
    L"i'm bored!! play with me", L"wanna see a trick?" };
static const wchar_t *YO_CLICK[] = { L"hehe that tickles", L"hey!!", L"boop!", L"again!!" };
static const wchar_t *YO_DRAG[] = { L"WHEEE", L"higher!!", L"we're flying!!" };
static const wchar_t *YO_LAND[] = { L"again!! again!!", L"ow hehe", L"i'm okay!!" };
static const wchar_t *YO_WAKE[] = { L"i'm up!! i'm up!!", L"huh? morning!!" };
static const wchar_t *YO_PET[]  = { L"hehe \x2665", L"more!!", L"\x2665\x2665\x2665" };
static const wchar_t *YO_WAVE[] = { L"hiii!!", L"hello hello!!" };
static const wchar_t *YO_HI[]   = { L"hiii!!" };
static const wchar_t *YO_BYE[]  = { L"bye bye!!" };
static const wchar_t *YO_ZZZ[]  = { L"zzz..." };

typedef struct {
    const wchar_t *name;
    int set;
    Lines idle, click, drag, land, wake, pet, wave, hi, bye, zzz;
} CharDef;

static const CharDef CHARS[WHO_COUNT] = {
    { L"Clockwise", SET_CLOCK, LN(CW_IDLE), LN(CW_CLICK), LN(CW_DRAG), LN(CW_LAND), LN(CW_WAKE), LN(CW_PET), LN(CW_WAVE), LN(CW_HI), LN(CW_BYE), LN(CW_ZZZ) },
    { L"Counterclockwise", SET_CCW, LN(CC_IDLE), LN(CC_CLICK), LN(CC_DRAG), LN(CC_LAND), LN(CC_WAKE), LN(CC_PET), LN(CC_WAVE), LN(CC_HI), LN(CC_BYE), LN(CC_ZZZ) },
    { L"Mina", SET_MINA, LN(MI_IDLE), LN(MI_CLICK), LN(MI_DRAG), LN(MI_LAND), LN(MI_WAKE), LN(MI_PET), LN(MI_WAVE), LN(MI_HI), LN(MI_BYE), LN(MI_ZZZ) },
    { L"Yottsu", SET_YOTTSU, LN(YO_IDLE), LN(YO_CLICK), LN(YO_DRAG), LN(YO_LAND), LN(YO_WAKE), LN(YO_PET), LN(YO_WAVE), LN(YO_HI), LN(YO_BYE), LN(YO_ZZZ) },
};

static int rnd(int a, int b) { return a + rand() % (b - a + 1); }
static const wchar_t *pick(Lines l) { return l.v[rand() % l.n]; }

/* ------------------------------------------------------------------ types */
typedef struct { Window win; int x0, x1, y, wl, wt; } Plat;
#define LIVE_N 12
static struct { Window w; unsigned frame; int ok, wl, wt, pwl, pwt; } g_live[LIVE_N];   /* per-frame live window geometry */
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
typedef struct Pet {
    int alive, who, set;
    Window wnd, bub;
    uint32_t *frm[2][F_COUNT]; int fw, fh;
    RBody shp[2][F_COUNT];                           /* whole-body collision shapes (outline points, COM, inertia) */
    double low[2][F_COUNT];                          /* lowest opaque edge of each frame, relative to the feet anchor */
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
    double gvy;                              /* vertical velocity of the surface he stands on (px/s) */
    double wt_hist[4], wl_hist[4]; int wt_n;  /* last window-top / left-edge positions (velocity from a short baseline) */
    int jumping; double jvx, jvy;
    int flight;                              /* FLIGHT_ANY / FLIGHT_TARGET */
    int tgt_kind; Window tgt_win;            /* chosen landing surface */
    /* rigid-body state (whole body or limbs) */
    uint32_t *lay[6][L_COUNT];                       /* ragdoll part sprites (falling pose, one layer each) */
    uint32_t *lhalo[6][L_COUNT];                     /* per-part halo (same light rim the whole sprite has) */
    RBody part[6][L_COUNT];                          /* part shapes with real masses */
    double jnt[6][J_COUNT][2];                       /* neck / shoulders / hips in sprite px */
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
    double rd_phi0, rd_ax;                   /* get-up start angle / anchor x */
    /* bubble */
    uint32_t *b_bits; int b_w, b_h, b_life, b_gen, b_pgen, b_px, b_py, b_pw, b_ph;
    /* present cache */
    int pv_x, pv_y, pv_w, pv_h, pv_valid;
} Pet;

static Display *dpy;
static Window root_win;
static int scr_w, scr_h, scr_depth;
static Visual *scr_visual;
static Colormap scr_cmap;
static int work_l, work_t, work_r, work_b;
static Atom a_workarea, a_client_stack, a_wm_name_net, a_net_type, a_type_desktop, a_type_dock, a_frame_extents;
static XftFont *g_font, *g_font_small;
static Cursor cur_hand, cur_sizeall;
static double g_size = SIZE_BIG;   /* big by default */
static int g_debug;
static Pet g_pets[WHO_COUNT];
static uint32_t *g_words[SET_COUNT];
static int g_quit;

static int alive_count(void) { int n = 0; for (int i = 0; i < WHO_COUNT; i++) n += g_pets[i].alive; return n; }
static const FrameSet *FS(Pet *p) { return &cw_sets[p->set]; }
static double wrap_pi(double a) { while (a > M_PI) a -= 2 * M_PI; while (a < -M_PI) a += 2 * M_PI; return a; }

/* ------------------------------------------------------------------ utf8 */
static int utf8_encode(wchar_t wc, char *out)
{
    unsigned long c = (unsigned long)wc;
    if (c < 0x80) { out[0] = (char)c; return 1; }
    if (c < 0x800) { out[0] = 0xC0 | (c >> 6); out[1] = 0x80 | (c & 63); return 2; }
    if (c < 0x10000) { out[0] = 0xE0 | (c >> 12); out[1] = 0x80 | ((c >> 6) & 63); out[2] = 0x80 | (c & 63); return 3; }
    out[0] = 0xF0 | (c >> 18); out[1] = 0x80 | ((c >> 12) & 63); out[2] = 0x80 | ((c >> 6) & 63); out[3] = 0x80 | (c & 63); return 4;   /* emoji */
}
static void wc_to_utf8(const wchar_t *ws, char *out, int cap)
{
    int n = 0;
    for (int i = 0; ws[i] && n < cap - 4; i++) n += utf8_encode(ws[i], out + n);
    out[n] = 0;
}

/* ------------------------------------------------------------------ frames */
static const uint32_t *set_words(int set)
{
    if (!g_words[set]) {
        const FrameSet *fs = &cw_sets[set];
        unsigned long dlen = (unsigned long)fs->words * 4, slen = fs->zlen;
        uint32_t *w = (uint32_t *)malloc(dlen);
        if (puff((unsigned char *)w, &dlen, cw_z + fs->zoff, &slen) != 0) { free(w); return NULL; }
        g_words[set] = w;
    }
    return g_words[set];
}

static void rescale(Pet *p)
{
    p->s = g_size;
    int fw = (int)lround(CW_GRID_W * p->s), fh = (int)lround(CW_GRID_H * p->s);
    if (fw < 8) fw = 8; if (fh < 8) fh = 8;
    const uint32_t *words = set_words(p->set);
    uint32_t *src = (uint32_t *)malloc((size_t)SRC_W * SRC_H * 4);
    Taps *tx = (Taps *)malloc(sizeof(Taps) * fw), *ty = (Taps *)malloc(sizeof(Taps) * fh);
    make_taps(SRC_W, fw, tx); make_taps(SRC_H, fh, ty);
    for (int f = 0; f < 2; f++)
        for (int i = 0; i < F_COUNT; i++) {
            free(p->frm[f][i]);
            if (words) {
                rle_decode(words + FS(p)->off[f][i], src, SRC_W * SRC_H);
                p->frm[f][i] = scale_img(src, SRC_W, SRC_H, fw, fh, tx, ty);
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
            p->low[f][i] = lowest - CW_GROUND_Y * p->s;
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
            make_taps(SRC_W, fw, tx2); make_taps(SRC_H, fh, ty2);
            rle_decode(words + FS(p)->loff[f][l], s2, SRC_W * SRC_H);
            p->lay[f][l] = scale_img(s2, SRC_W, SRC_H, fw, fh, tx2, ty2);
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
        for (int j = 0; j < J_COUNT; j++) { p->jnt[f][j][0] = FS(p)->joint[f][j][0] * 0.1 * p->s; p->jnt[f][j][1] = FS(p)->joint[f][j][1] * 0.1 * p->s; }
    }
    p->shown_frame = -1; p->pv_valid = 0;
}

/* ------------------------------------------------------------------ windows */
static Window make_top_window(int input_shape_events)
{
    XSetWindowAttributes at;
    at.override_redirect = True;
    at.background_pixel = 0;
    at.border_pixel = 0;
    at.colormap = scr_cmap;
    at.save_under = True;
    at.event_mask = ButtonPressMask | ButtonReleaseMask | PointerMotionMask |
                    ExposureMask | StructureNotifyMask | EnterWindowMask;
    (void)input_shape_events;
    return XCreateWindow(dpy, root_win, 0, 0, 10, 10, 0, scr_depth, InputOutput,
                         scr_visual, CWOverrideRedirect | CWBackPixel | CWBorderPixel |
                         CWColormap | CWSaveUnder | CWEventMask, &at);
}

#ifdef CLOCKWISE_TESTHOOK
static int g_fake_ptr, g_fake_x, g_fake_y;
#endif
static void pointer_pos(int *x, int *y)
{
#ifdef CLOCKWISE_TESTHOOK
    if (g_fake_ptr) { *x = g_fake_x; *y = g_fake_y; return; }
#endif
    Window r, c; int rx, ry, wx, wy; unsigned m;
    XQueryPointer(dpy, root_win, &r, &c, &rx, &ry, &wx, &wy, &m);
    *x = rx; *y = ry;
}

/* present an ARGB-ish buffer (A<<24|R<<16|G<<8|B, unpremultiplied) in a shaped window */
static int g_has_shape;
static int g_use_argb;   /* 32-bit ARGB windows: compositor handles alpha, NO shape updates (much cheaper under XWayland) */
typedef struct { Window w; int W, H; GC gc; unsigned char *data; size_t cap; unsigned char *mdata; size_t mcap; } PresCache;
static PresCache g_pcache[24];
static PresCache *pcache_get(Window w)
{
    for (int i = 0; i < 24; i++) if (g_pcache[i].w == w) return &g_pcache[i];
    for (int i = 0; i < 24; i++) if (!g_pcache[i].w) { memset(&g_pcache[i], 0, sizeof(PresCache)); g_pcache[i].w = w; return &g_pcache[i]; }
    return NULL;
}
static void pcache_forget(Window w)
{
    for (int i = 0; i < 24; i++) if (g_pcache[i].w == w) {
        free(g_pcache[i].data); free(g_pcache[i].mdata);
        if (g_pcache[i].gc) XFreeGC(dpy, g_pcache[i].gc);
        memset(&g_pcache[i], 0, sizeof(PresCache));
    }
}
static unsigned long rgb_pixel(unsigned r, unsigned g, unsigned b)
{
    /* standard TrueColor masks; fall back to shifts if unusual */
    unsigned long rm = scr_visual->red_mask, gm = scr_visual->green_mask, bm = scr_visual->blue_mask;
    if (!rm && !gm && !bm) return ((unsigned long)r << 16) | ((unsigned long)g << 8) | b;
    int rs = 0, gs = 0, bs = 0, rbits = 0, gbits = 0, bbits = 0;
    unsigned long t;
    for (t = rm; t && !(t & 1); t >>= 1) rs++;
    for (t = gm; t && !(t & 1); t >>= 1) gs++;
    for (t = bm; t && !(t & 1); t >>= 1) bs++;
    for (t = rm; t; t >>= 1) if (t & 1) rbits++;
    for (t = gm; t; t >>= 1) if (t & 1) gbits++;
    for (t = bm; t; t >>= 1) if (t & 1) bbits++;
    unsigned long maxr = rbits >= 31 ? 0xffffffffUL : ((1UL << rbits) - 1);
    unsigned long maxg = gbits >= 31 ? 0xffffffffUL : ((1UL << gbits) - 1);
    unsigned long maxb = bbits >= 31 ? 0xffffffffUL : ((1UL << bbits) - 1);
    return ((unsigned long)(r * maxr / 255) << rs) | ((unsigned long)(g * maxg / 255) << gs) | ((unsigned long)(b * maxb / 255) << bs);
}
static void present_buffer(Window w, const uint32_t *bits, int W, int H, int wx, int wy, int global_alpha)
{
    if (W <= 0 || H <= 0) return;
    PresCache *pc = pcache_get(w);
    if (!pc) return;
    size_t need = (size_t)W * H * 4;
    if (pc->cap < need) { free(pc->data); pc->data = (unsigned char *)malloc(need); pc->cap = need; }
    if (!pc->data) return;
    /* resize only when the size actually changed (XMoveResizeWindow is expensive under XWayland) */
    if (pc->W != W || pc->H != H) {
        XMoveResizeWindow(dpy, w, wx, wy, W, H);
        pc->W = W; pc->H = H;
    } else {
        XMoveWindow(dpy, w, wx, wy);
    }
    if (g_use_argb) {
        /* premultiplied ARGB32, standard masks (checked at startup) */
        XImage *img = XCreateImage(dpy, scr_visual, 32, ZPixmap, 0, (char *)pc->data, W, H, 32, 0);
        if (!img) return;
        uint32_t *rows = (uint32_t *)img->data;
        size_t stride = img->bytes_per_line / 4;
        /* source pixels are premultiplied (R,G,B <= A, as in the Win32 original) */
        if (global_alpha >= 255) {
            for (int y = 0; y < H; y++) {
                const uint32_t *src = bits + (size_t)y * W; uint32_t *row = rows + (size_t)y * stride;
                for (int x = 0; x < W; x++) {
                    uint32_t q = src[x];
                    row[x] = q ? q : 0;   /* A<<24|R<<16|G<<8|B premultiplied */
                }
            }
        } else {
            for (int y = 0; y < H; y++) {
                const uint32_t *src = bits + (size_t)y * W; uint32_t *row = rows + (size_t)y * stride;
                for (int x = 0; x < W; x++) {
                    uint32_t q = src[x]; unsigned ga = (unsigned)global_alpha;
                    unsigned a = ((q >> 24) & 255) * ga / 255;
                    if (!a) { row[x] = 0; continue; }
                    unsigned r = ((q >> 16) & 255) * ga / 255, g = ((q >> 8) & 255) * ga / 255, b = (q & 255) * ga / 255;
                    row[x] = (a << 24) | (r << 16) | (g << 8) | b;
                }
            }
        }
        (void)stride;
        if (!pc->gc) pc->gc = XCreateGC(dpy, w, 0, NULL);
        XPutImage(dpy, w, pc->gc, img, 0, 0, 0, 0, W, H);
        img->data = NULL; /* buffer owned by cache */
        XDestroyImage(img);
        XFlush(dpy);
        return;
    }
    /* shaped 24-bit fallback */
    XImage *img = XCreateImage(dpy, scr_visual, scr_depth, ZPixmap, 0, (char *)pc->data, W, H, 32, 0);
    if (!img) return;
    int fast = img->bits_per_pixel == 32 && scr_visual->red_mask == 0xff0000 &&
               scr_visual->green_mask == 0xff00 && scr_visual->blue_mask == 0xff;
    size_t stride32 = img->bytes_per_line / 4;
    for (int y = 0; y < H; y++) {
        const uint32_t *src = bits + (size_t)y * W;
        if (fast) {
            uint32_t *row = (uint32_t *)img->data + (size_t)y * stride32;
            for (int x = 0; x < W; x++) {
                uint32_t q = src[x];
                if (!((q >> 24) & 255) || !global_alpha) { row[x] = 0; continue; }
                row[x] = q & 0x00ffffffu;
            }
        } else {
            for (int x = 0; x < W; x++) {
                uint32_t q = src[x];
                unsigned r = (q >> 16) & 255, g = (q >> 8) & 255, b = q & 255;
                unsigned a = ((q >> 24) & 255) * (unsigned)global_alpha / 255;
                if (!a) { r = g = b = 0; }
                XPutPixel(img, x, y, rgb_pixel(r, g, b));
            }
        }
    }
    XPutImage(dpy, w, DefaultGC(dpy, DefaultScreen(dpy)), img, 0, 0, 0, 0, W, H);
    img->data = NULL; XDestroyImage(img);
    if (!g_has_shape) { XFlush(dpy); return; }
    size_t mneed = (size_t)((W + 31) / 32) * 4 * H;
    if (pc->mcap < mneed) { free(pc->mdata); pc->mdata = (unsigned char *)malloc(mneed); pc->mcap = mneed; }
    if (!pc->mdata) { XFlush(dpy); return; }
    memset(pc->mdata, 0, mneed);
    XImage *mimg = XCreateImage(dpy, scr_visual, 1, XYBitmap, 0, (char *)pc->mdata, W, H, 8, 0);
    if (!mimg) { XFlush(dpy); return; }
    if (mimg->bitmap_unit == 32 && mimg->bitmap_bit_order == LSBFirst) {
        size_t mstride = mimg->bytes_per_line / 4;
        for (int y = 0; y < H; y++) {
            const uint32_t *src = bits + (size_t)y * W;
            uint32_t *row = (uint32_t *)mimg->data + (size_t)y * mstride;
            for (int x = 0; x < W; x++) {
                unsigned a = ((src[x] >> 24) & 255) * (unsigned)global_alpha / 255;
                if (a > 60) row[x / 32] |= (1u << (x % 32));
            }
        }
    } else {
        for (int y = 0; y < H; y++) {
            const uint32_t *src = bits + (size_t)y * W;
            for (int x = 0; x < W; x++) {
                unsigned a = ((src[x] >> 24) & 255) * (unsigned)global_alpha / 255;
                if (a > 60) XPutPixel(mimg, x, y, 1);
            }
        }
    }
    Pixmap mask = XCreatePixmap(dpy, root_win, W, H, 1);
    GC mgc = XCreateGC(dpy, mask, 0, NULL);
    /* 1-bit XPutImage draws 1-bits in GC foreground and 0-bits in background;
       defaults (fg=black=0, bg=white=1) would INVERT the shape. Force fg=1/bg=0. */
    XSetForeground(dpy, mgc, 1);
    XSetBackground(dpy, mgc, 0);
    XPutImage(dpy, mask, mgc, mimg, 0, 0, 0, 0, W, H);
    XFreeGC(dpy, mgc);
    mimg->data = NULL; XDestroyImage(mimg);
    XShapeCombineMask(dpy, w, ShapeBounding, 0, 0, mask, ShapeSet);
    XShapeCombineMask(dpy, w, ShapeInput, 0, 0, mask, ShapeSet);
    XFreePixmap(dpy, mask);
    XFlush(dpy);
}

/* ------------------------------------------------------------------ geometry */
static void rot2(double phi, double x, double y, double *ox, double *oy);
static double half_w(Pet *p) { return FS(p)->half_w * p->s; }
static double ground_y(Pet *p) { return p->plat ? (double)p->plat_wt : (double)p->work_b; }
static double win_x(Pet *p) { return p->px - CW_GRID_W * 0.5 * p->s; }
static double win_y(Pet *p) { return p->py - CW_GROUND_Y * p->s + p->hop; }
static double as_x(Pet *p) { return p->fw * 0.5; }               /* feet anchor in sprite pixels */
static double as_y(Pet *p) { return CW_GROUND_Y * p->s; }
/* how far below the feet anchor this frame's lowest opaque pixel is (pixel-exact standing) */
static double frame_low(Pet *p, int frame) { return p->low[p->facing > 0][frame]; }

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
    sprite_to_world(p, FS(p)->head[fi][p->frame][0] * 0.1 * p->s, FS(p)->head[fi][p->frame][1] * 0.1 * p->s, hx, hy);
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
/* lowest point (sprite shape of `frame`) when drawn at angle theta about the feet anchor, relative to it */
static double hull_bottom(Pet *p, int frame, double theta)
{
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

/* ------------------------------------------------------------------ platforms */
static int win_title(Window w)
{
    /* _NET_WM_NAME is UTF8_STRING (any type accepted); fall back to the legacy WM_NAME */
    Atom actual; int fmt; unsigned long n, left; unsigned char *buf = NULL;
    if (XGetWindowProperty(dpy, w, a_wm_name_net, 0, 64, False, AnyPropertyType, &actual, &fmt, &n, &left, &buf) == Success && buf) {
        int r = n > 0 && buf[0] != 0; XFree(buf); if (r) return 1;
    }
    char *name = NULL;
    if (XFetchName(dpy, w, &name) && name) { int r = name[0] != 0; XFree(name); return r; }
    return 0;
}
static int win_is_desktop(Window w)
{
    Atom actual; int fmt; unsigned long n, left; Atom *props = NULL; int bad = 0;
    if (XGetWindowProperty(dpy, w, a_net_type, 0, 16, False, XA_ATOM, &actual, &fmt, &n, &left, (unsigned char **)&props) == Success && n) {
        for (unsigned long i = 0; i < n; i++) if (props[i] == a_type_desktop || props[i] == a_type_dock) bad = 1;
        XFree(props);
    }
    return bad;
}

static Atom a_gtk_extents, a_wm_state, a_state_hidden;
static unsigned g_frame;

static int prop_cards(Window w, Atom prop, unsigned long out[4])
{
    Atom act; int fmt; unsigned long nn, leftb; unsigned long *v = NULL;
    int ok = 0;
    if (XGetWindowProperty(dpy, w, prop, 0, 4, False, XA_CARDINAL, &act, &fmt, &nn, &leftb, (unsigned char **)&v) == Success && v && nn >= 4) {
        for (int i = 0; i < 4; i++) out[i] = v[i];
        ok = 1;
    }
    if (v) XFree(v);
    return ok;
}
/* ---- KWin window bridge (Plasma Wayland). Native Wayland windows are invisible to X11 clients, so a tiny KWin
   script reports the real window list over D-Bus (org.clockwise.Pets.Update). Each KWin window becomes a synthetic
   "Window" handle (KW_BASE + slot) that win_rect()/refresh_plats() understand. Payload (text):
     S <tab> virtual_w <tab> virtual_h
     A <tab> id_of_active_normal_window
     <id> <tab> x <tab> y <tab> w <tab> h          (one per window, bottom-to-top) */
#define KW_BASE 0x70000000UL
#define KW_SLOTS 256
static char g_kw_id[KW_SLOTS][72];
static int g_kw_x[KW_SLOTS], g_kw_y[KW_SLOTS], g_kw_w[KW_SLOTS], g_kw_h[KW_SLOTS], g_kw_ok[KW_SLOTS];
static int g_kw_ord[KW_SLOTS], g_kw_n;      /* slots, bottom-to-top */
static int g_kw_active;                      /* a KWin script is feeding us */
static double g_kw_sx = 1.0, g_kw_sy = 1.0;
static char g_kw_act[72];
static void kw_activation_changed(void);
static int kw_is_syn(Window w) { return w > KW_BASE && w <= KW_BASE + KW_SLOTS; }
static void kw_update(const char *txt)
{
    int ord[KW_SLOTS], n = 0; char act[72] = "";
    double vw = 0, vh = 0;
    char *copy = strdup(txt); if (!copy) return;
    for (char *ln = strtok(copy, "\n"); ln; ln = strtok(NULL, "\n")) {
        char *f[6]; int nf = 0; char *sv = ln;
        while (sv && nf < 6) { f[nf++] = sv; char *tb = strchr(sv, '\t'); if (tb) { *tb = 0; sv = tb + 1; } else sv = NULL; }
        if (nf >= 3 && f[0][0] == 'S' && !f[0][1]) { vw = atof(f[1]); vh = atof(f[2]); continue; }
        if (nf >= 2 && f[0][0] == 'A' && !f[0][1]) { snprintf(act, sizeof act, "%s", f[1]); continue; }
        if (nf < 5 || n >= KW_SLOTS) continue;
        int slot = -1;
        for (int i = 0; i < KW_SLOTS; i++) if (g_kw_id[i][0] && !strcmp(g_kw_id[i], f[0])) { slot = i; break; }
        if (slot < 0) for (int i = 0; i < KW_SLOTS; i++) if (!g_kw_id[i][0]) { slot = i; break; }
        if (slot < 0) continue;
        snprintf(g_kw_id[slot], sizeof g_kw_id[slot], "%s", f[0]);
        g_kw_x[slot] = atoi(f[1]); g_kw_y[slot] = atoi(f[2]); g_kw_w[slot] = atoi(f[3]); g_kw_h[slot] = atoi(f[4]);
        ord[n++] = slot;
    }
    free(copy);
    /* free the slots of windows that are gone */
    for (int i = 0; i < KW_SLOTS; i++) {
        int live = 0; for (int k = 0; k < n; k++) if (ord[k] == i) live = 1;
        g_kw_ok[i] = live; if (!live) g_kw_id[i][0] = 0;
    }
    memcpy(g_kw_ord, ord, sizeof(int) * n); g_kw_n = n;
    if (vw > 100 && vh > 100 && scr_w > 0 && scr_h > 0) {
        g_kw_sx = (double)scr_w / vw; g_kw_sy = (double)scr_h / vh;
        if (fabs(g_kw_sx - 1.0) < 0.01) g_kw_sx = 1.0;
        if (fabs(g_kw_sy - 1.0) < 0.01) g_kw_sy = 1.0;
    }
    if (strcmp(act, g_kw_act)) { snprintf(g_kw_act, sizeof g_kw_act, "%s", act); kw_activation_changed(); }
    if (!g_kw_active) { g_kw_active = 1; fprintf(stderr, "Clockwise: KWin window bridge connected (%d windows)\n", n); }
}
static int kw_rect(Window w, int *x0, int *yt, int *x1, int *yb)
{
    int s = (int)(w - KW_BASE - 1);
    if (s < 0 || s >= KW_SLOTS || !g_kw_ok[s]) return 0;
    *x0 = (int)lround(g_kw_x[s] * g_kw_sx); *yt = (int)lround(g_kw_y[s] * g_kw_sy);
    *x1 = (int)lround((g_kw_x[s] + g_kw_w[s]) * g_kw_sx); *yb = (int)lround((g_kw_y[s] + g_kw_h[s]) * g_kw_sy);
    return 1;
}
/* the VISIBLE rectangle of a client window (what the user sees as "the window"):
   - server-side decorations (KWin titlebar) live outside the X geometry: _NET_FRAME_EXTENTS grows it
   - GTK client-side-decorated windows include an invisible shadow margin: _GTK_FRAME_EXTENTS shrinks it */
static int win_rect(Window w, int *x0, int *yt, int *x1, int *yb)
{
    if (kw_is_syn(w)) return kw_rect(w, x0, yt, x1, yb);
    XWindowAttributes at;
    if (!XGetWindowAttributes(dpy, w, &at)) return 0;
    int wx, wy; Window child;
    if (!XTranslateCoordinates(dpy, w, root_win, 0, 0, &wx, &wy, &child)) return 0;
    *x0 = wx; *x1 = wx + at.width; *yt = wy; *yb = wy + at.height;
    unsigned long fe[4];
    if (prop_cards(w, a_gtk_extents, fe)) { *x0 += (int)fe[0]; *x1 -= (int)fe[1]; *yt += (int)fe[2]; *yb -= (int)fe[3]; }
    else if (prop_cards(w, a_frame_extents, fe)) { *x0 -= (int)fe[0]; *x1 += (int)fe[1]; *yt -= (int)fe[2]; *yb += (int)fe[3]; }
    return 1;
}
static int win_hidden(Window w)
{
    if (kw_is_syn(w)) return 0;
    Atom act; int fmt; unsigned long n, left; Atom *st = NULL; int hid = 0;
    if (XGetWindowProperty(dpy, w, a_wm_state, 0, 32, False, XA_ATOM, &act, &fmt, &n, &left, (unsigned char **)&st) == Success && st) {
        for (unsigned long i = 0; i < n; i++) if (st[i] == a_state_hidden) hid = 1;
        XFree(st);
    }
    return hid;
}

/* live geometry of one window, fetched at most once per frame; also last frame's, so the
   platform's velocity is known (a window being dragged or bounced carries/launches the pet) */
static int live_get(Window w, int *wl, int *wt, int *pwl, int *pwt)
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
        g_live[slot].ok = win_rect(w, &x0, &yt, &x1, &yb);
        if (g_live[slot].ok) { g_live[slot].wl = x0; g_live[slot].wt = yt; }
        g_live[slot].pwl = had ? ol : g_live[slot].wl; g_live[slot].pwt = had ? ot : g_live[slot].wt;
        g_live[slot].frame = g_frame;
    }
    if (!g_live[slot].ok) return 0;
    *wl = g_live[slot].wl; *wt = g_live[slot].wt; *pwl = g_live[slot].pwl; *pwt = g_live[slot].pwt;
    return 1;
}

static void refresh_plats(void)
{
    g_nplats = 0; g_nocc = 0; g_nhseg = 0; g_nwinfo = 0;
    Window *clients = NULL; unsigned long ncl = 0;
    Atom actual; int fmt; unsigned long left;
    Window *prop = NULL;
    if (g_kw_active) {
        clients = (Window *)malloc(sizeof(Window) * (g_kw_n ? g_kw_n : 1));
        for (int i = g_kw_n; i-- > 0;) clients[ncl++] = KW_BASE + 1 + (Window)g_kw_ord[i];     /* top-first */
    } else if (XGetWindowProperty(dpy, root_win, a_client_stack, 0, 1024, False, XA_WINDOW,
                           &actual, &fmt, &ncl, &left, (unsigned char **)&prop) == Success && ncl && prop) {
        /* _NET_CLIENT_LIST_STACKING is BOTTOM-to-TOP (EWMH); we walk top-first so each window
           only ever sees the windows above it as occluders */
        clients = (Window *)malloc(sizeof(Window) * ncl);
        for (unsigned long i = 0; i < ncl; i++) clients[i] = prop[ncl - 1 - i];
        XFree(prop);
    } else {
        if (prop) XFree(prop);
        /* fallback: QueryTree is bottom-to-top as well */
        Window r, par, *ch = NULL; unsigned nc = 0;
        ncl = 0;
        if (XQueryTree(dpy, root_win, &r, &par, &ch, &nc)) {
            clients = (Window *)malloc(sizeof(Window) * (nc ? nc : 1));
            for (unsigned i = nc; i-- > 0;) clients[ncl++] = ch[i];
            XFree(ch);
        }
    }
    if (!clients) return;
    for (unsigned long ci = 0; ci < ncl; ci++) {           /* top-first */
        Window w = clients[ci];
        XWindowAttributes at; int syn = kw_is_syn(w);
        if (!syn) {
            if (!XGetWindowAttributes(dpy, w, &at)) continue;
            if (at.map_state != IsViewable || at.override_redirect) continue;
            if (at.width < 40 || at.height < 30) continue;
            if (win_hidden(w)) continue;                    /* minimised */
        }
        int x0, yt, x1, yb;
        if (!win_rect(w, &x0, &yt, &x1, &yb)) continue;
        if (syn) { at.width = x1 - x0; at.height = yb - yt; if (at.width < 40 || at.height < 30) continue; }
        int is_plat = (syn || (!win_is_desktop(w) && win_title(w))) && at.width >= 120 && at.height >= 80 &&
                      x0 < work_r && x1 > work_l && yt < work_b && yb > work_t;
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
                    q->win = w; q->x0 = seg[k][0]; q->x1 = seg[k][1]; q->y = yt; q->wl = x0; q->wt = yt;
                }
        }
        if (g_nocc < MAX_OCC) { g_occ[g_nocc].x0 = x0; g_occ[g_nocc].y0 = yt; g_occ[g_nocc].x1 = x1; g_occ[g_nocc].y1 = yb; g_nocc++; }
    }
    free(clients);
    {   /* always tell the user (once per change) what he can stand on, so "he ignores my windows" can be diagnosed */
        static int last_cnt = -2; static unsigned long last_sig = 0;
        unsigned long sig = 0; int cnt = 0; Window seen[64]; int ns = 0;
        for (int i = 0; i < g_nplats; i++) { int dup = 0; for (int k = 0; k < ns; k++) if (seen[k] == g_plats[i].win) dup = 1; if (!dup && ns < 64) { seen[ns++] = g_plats[i].win; sig = sig * 131 + (unsigned long)g_plats[i].win; cnt++; } }
        if (cnt != last_cnt || sig != last_sig) {
            last_cnt = cnt; last_sig = sig;
            const char *sess = getenv("XDG_SESSION_TYPE"); const char *wl = getenv("WAYLAND_DISPLAY");
            fprintf(stderr, "Clockwise: %d window(s) to stand on (%s; session: %s%s)\n", cnt, g_kw_active ? "via KWin" : "X11", sess ? sess : "?", wl ? ", Wayland" : "");
            if (cnt == 0 && wl && !g_kw_active)
                fprintf(stderr, "Clockwise: note - on Wayland only X11/XWayland windows are visible to this program; native Wayland windows (e.g. Dolphin, Konsole, recent Firefox) cannot be stood on.\n");
        }
    }
    if (g_debug) {
        static int last_n = -1, last_h = 0; int h = 0;
        for (int i = 0; i < g_nplats; i++) h = h * 31 + g_plats[i].x0 + 7 * g_plats[i].x1 + 13 * g_plats[i].y;
        if (g_nplats != last_n || h != last_h) {
            fprintf(stderr, "[t%u] platforms=%d:", g_tick, g_nplats);
            for (int i = 0; i < g_nplats; i++) fprintf(stderr, " [win 0x%lx x%d..%d y%d]", (unsigned long)g_plats[i].win, g_plats[i].x0, g_plats[i].x1, g_plats[i].y);
            fprintf(stderr, "\n"); last_n = g_nplats; last_h = h;
        }
    }
}

/* the visible segment of window w nearest to x (segments are as of the last full refresh) */
static Plat *find_seg(Window w, double near_x)
{
    Plat *best = NULL; double bd = 1e18;
    for (int i = 0; i < g_nplats; i++) {
        if (g_plats[i].win != w) continue;
        double d = (near_x >= g_plats[i].x0 && near_x <= g_plats[i].x1) ? 0 : fabs(near_x - (g_plats[i].x0 + g_plats[i].x1) / 2.0);
        if (d < bd) { bd = d; best = &g_plats[i]; }
    }
    return best;
}

/* ------------------------------------------------------------------ physics world */
static RBWorld g_world;
static Window g_sfwin[MAX_PLATS + 8];      /* surface id -> window (0 = not a window) */
#define SF_MAX (MAX_PLATS + 8)

/* ---- fun physics settings (right-click menu -> saved in ~/.config/clockwise.conf) */
static const char *SET_NAME[5] = { "Gravity", "Bounciness", "Throw power", "Ragdoll sensitivity", "Time speed" };
static const char *SET_OPT[5][5] = {
    { "Normal", "Moon", "Heavy", "Zero-G (float)", 0 },
    { "Dead weight", "Low", "Normal", "Bouncy", "Super bouncy" },
    { "Gentle", "Normal", "Strong", "Cannon", 0 },
    { "Stiff", "Normal", "Floppy", "Very floppy", 0 },
    { "Normal", "Half speed", "Quarter speed", "Slow motion (0.1x)", 0 } };
static const double SET_VAL[5][5] = { { 1, 0.17, 2.2, 0, 0 }, { 0.15, 0.5, 1, 1.6, 2.4 }, { 0.5, 1, 1.7, 2.6, 0 },
                                      { 0.5, 1, 2, 4, 0 }, { 1, 0.5, 0.25, 0.1, 0 } };
static int g_set_sel[5] = { 0, 2, 1, 1, 0 };
static double g_gscale = 1, g_bounce = 1, g_throwp = 1, g_sens = 1, g_tscale = 1;
static void settings_path(char *out, size_t n)
{
    const char *x = getenv("XDG_CONFIG_HOME"), *h = getenv("HOME");
    if (x && *x) snprintf(out, n, "%s/clockwise.conf", x); else snprintf(out, n, "%s/.config/clockwise.conf", h ? h : ".");
}
static void settings_save(void)
{
    char path[600]; settings_path(path, sizeof path);
    FILE *f = fopen(path, "w"); if (!f) return;
    fprintf(f, "gravity=%d\nbounce=%d\nthrow=%d\nsens=%d\nspeed=%d\n", g_set_sel[0], g_set_sel[1], g_set_sel[2], g_set_sel[3], g_set_sel[4]);
    fclose(f);
}
static void settings_load(void)
{
    char path[600]; settings_path(path, sizeof path);
    FILE *f = fopen(path, "r"); if (!f) return;
    char ln[80]; static const char *k[5] = { "gravity", "bounce", "throw", "sens", "speed" };
    while (fgets(ln, sizeof ln, f)) for (int i = 0; i < 5; i++) {
        size_t l = strlen(k[i]);
        if (!strncmp(ln, k[i], l) && ln[l] == '=') { int v = atoi(ln + l + 1); if (v >= 0 && v < 5 && SET_OPT[i][v]) g_set_sel[i] = v; }
    }
    fclose(f);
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
    int near = fabs(p->py - q->y) < 700 && p->px > q->x0 - 220 && p->px < q->x1 + 220;
    if (q->win == p->plat || q->win == p->tgt_win || near) {
        int wl, wt, pwl, pwt;
        if (live_get(q->win, &wl, &wt, &pwl, &pwt)) {
            dx = wl - q->wl; dy = wt - q->wt;
            double ddx = wl - pwl, ddy = wt - pwt;
            pdy = dy - ddy; vsx = ddx / FRAME_DT; vsy = ddy / FRAME_DT;
        }
    }
    g_sfwin[id] = q->win;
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
        if (p->flight == FLIGHT_TARGET && q->win != p->tgt_win) continue;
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
            if (q->y < p->work_t + 40 * p->s || q->y >= p->work_b - 4) continue;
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
        if (r < weights[i]) { p->tgt_kind = TGT_PLAT; p->tgt_win = g_plats[cand[i]].win; return 1; }
        r -= weights[i];
    }
    return 0;
}

/* ------------------------------------------------------------------ bubbles */
static void bubble_present(Pet *p)
{
    if (!p->bub || p->b_life <= 0 || !p->b_bits) return;
    double hx, hy; head_center(p, &hx, &hy);
    hy -= FS(p)->head_top10 * 0.1 * p->s;
    int x = (int)lround(hx - p->b_w / 2.0), y = (int)lround(hy - p->b_h - 2 * p->s);
    if (x < p->work_l) x = p->work_l;
    if (x + p->b_w > p->work_r) x = p->work_r - p->b_w;
    if (y < p->work_t) y = p->work_t;
    if (p->b_pgen == p->b_gen && p->b_pw == p->b_w && p->b_ph == p->b_h && p->b_px == x && p->b_py == y) return;
    present_buffer(p->bub, p->b_bits, p->b_w, p->b_h, x, y, p->alpha);
    XMapWindow(dpy, p->bub);
    p->b_pgen = p->b_gen; p->b_pw = p->b_w; p->b_ph = p->b_h; p->b_px = x; p->b_py = y;
}


/* ---- text with per-character font fallback: a symbol the main font lacks (e.g. the heart, or any emoji)
   is drawn from whichever installed font has it, instead of the empty box ([]) */
static int utf8_next(const char *s, int len, int *i, unsigned *cp)
{
    unsigned char c = (unsigned char)s[*i]; int n = 1; unsigned v = c;
    if (c >= 0xF0) { n = 4; v = c & 7; } else if (c >= 0xE0) { n = 3; v = c & 15; } else if (c >= 0xC0) { n = 2; v = c & 31; }
    if (*i + n > len) { n = 1; v = c; }
    for (int k = 1; k < n; k++) v = (v << 6) | ((unsigned char)s[*i + k] & 63);
    *i += n; *cp = v; return n;
}
static struct { XftFont *base; unsigned cp; XftFont *f; } g_fbc[32]; static int g_fbn;
static XftFont *font_for(XftFont *base, unsigned cp)
{
    if (cp < 0x80 || XftCharExists(dpy, base, cp)) return base;
    for (int i = 0; i < g_fbn; i++) if (g_fbc[i].base == base && g_fbc[i].cp == cp) return g_fbc[i].f;
    XftFont *got = base;
    for (int pass = 0; pass < 2 && got == base; pass++) {          /* pass 0: plain fonts, pass 1: colour fonts (emoji) */
        FcPattern *pat = FcPatternCreate();
        FcCharSet *cs = FcCharSetCreate(); FcCharSetAddChar(cs, cp); FcPatternAddCharSet(pat, FC_CHARSET, cs); FcCharSetDestroy(cs);
        double px = 12; FcPatternGetDouble(base->pattern, FC_PIXEL_SIZE, 0, &px);
        FcPatternAddDouble(pat, FC_PIXEL_SIZE, px);
        if (pass == 0) FcPatternAddBool(pat, FC_COLOR, FcFalse);
        FcConfigSubstitute(NULL, pat, FcMatchPattern); XftDefaultSubstitute(dpy, DefaultScreen(dpy), pat);
        FcResult res; FcPattern *m = FcFontMatch(NULL, pat, &res);
        FcPatternDestroy(pat);
        if (m) { XftFont *f = XftFontOpenPattern(dpy, m); if (f && XftCharExists(dpy, f, cp)) got = f; else if (f) XftFontClose(dpy, f); else FcPatternDestroy(m); }
    }
    if (g_fbn < 32) { g_fbc[g_fbn].base = base; g_fbc[g_fbn].cp = cp; g_fbc[g_fbn].f = got; g_fbn++; }
    return got;
}
static void fb_forget(XftFont *base)           /* the base font is being closed: drop its fallbacks */
{
    int k = 0;
    for (int i = 0; i < g_fbn; i++) { if (g_fbc[i].base == base) { if (g_fbc[i].f != base) XftFontClose(dpy, g_fbc[i].f); } else g_fbc[k++] = g_fbc[i]; }
    g_fbn = k;
}
/* walk a UTF-8 string as runs of one font each; draw (draw != NULL) and/or measure */
static int text_run(XftDraw *draw, XftColor *col, XftFont *base, int x, int y, const char *s, int len)
{
    int i = 0, x0 = x;
    while (i < len) {
        int st = i; unsigned cp; utf8_next(s, len, &i, &cp);
        XftFont *f = font_for(base, cp);
        while (i < len) { int j = i; unsigned c2; utf8_next(s, len, &j, &c2); if (font_for(base, c2) != f) break; i = j; }
        XGlyphInfo e; XftTextExtentsUtf8(dpy, f, (const FcChar8 *)s + st, i - st, &e);
        if (draw) XftDrawStringUtf8(draw, col, f, x, y, (const FcChar8 *)s + st, i - st);
        x += e.xOff;
    }
    return x - x0;
}
static int text_w(XftFont *base, const char *s, int len) { return text_run(NULL, NULL, base, 0, 0, s, len); }
static void say(Pet *p, const wchar_t *text, int ticks)
{
    if (!p->bub) return;
    char utf8[512]; wc_to_utf8(text, utf8, sizeof(utf8));
    double k = (g_size > 0 ? p->s / g_size : 1.0);   /* dpi factor, as in the Win32 original */
    double fs = g_size < 0.9 ? 0.9 : (g_size > 1.2 ? 1.2 : g_size);
    /* size-scaled bubble font, cached (reopened only when the size bucket changes);
       13px * fs at k=1, exactly like the original */
    static XftFont *bubble_font = NULL; static int bubble_font_size = 0;
    int bsz = (int)lround(13 * fs * k * 0.75); if (bsz < 8) bsz = 8; if (bsz > 30) bsz = 30;
    if (!bubble_font || bubble_font_size != bsz) {
        if (bubble_font) { fb_forget(bubble_font); XftFontClose(dpy, bubble_font); }
        char fname[64]; snprintf(fname, sizeof(fname), "Sans:size=%d:weight=demibold", bsz);   /* Segoe UI Semibold in the original */
        bubble_font = XftFontOpenName(dpy, DefaultScreen(dpy), fname);
        if (!bubble_font) bubble_font = g_font_small;
        bubble_font_size = bsz;
    }
    XftFont *font = bubble_font;
    int font_h = font->ascent + font->descent; if (font_h < 9) font_h = 9;
    /* word-wrap to ~190px*k */
    int maxw = (int)(190 * k);
    int lines_w = 0, total_h = 0;
    char wrapped[1024]; wrapped[0] = 0;
    {
        char *dup = strdup(utf8);
        char *save = NULL, *tok = strtok_r(dup, " ", &save);
        char cur[256] = "";
        int have = 0;
        while (tok) {
            char trial[512]; snprintf(trial, sizeof(trial), "%s%s%s", cur, have ? " " : "", tok);   /* words keep their spaces */
            int ext_w = text_w(font, trial, strlen(trial));
            if (have && ext_w > maxw) {
                strncat(wrapped, cur, sizeof(wrapped) - strlen(wrapped) - 1); strncat(wrapped, "\n", sizeof(wrapped) - strlen(wrapped) - 1);
                int cw = text_w(font, cur, strlen(cur));
                if (cw > lines_w) lines_w = cw;
                snprintf(cur, sizeof(cur), "%s", tok);
            } else { snprintf(cur, sizeof(cur), "%s", trial); }
            have = 1; tok = strtok_r(NULL, " ", &save);
        }
        strncat(wrapped, cur, sizeof(wrapped) - strlen(wrapped) - 1);
        int w2 = text_w(font, cur, strlen(cur));
        if (w2 > lines_w) lines_w = w2;
        free(dup);
    }
    int nlines = 1; for (char *c = wrapped; *c; c++) if (*c == '\n') nlines++;
    total_h = nlines * (font_h + 1);
    int padx = (int)lround(10 * k), pady = (int)lround(5 * k), tail = (int)lround(9 * k), m = 2;
    int bw = lines_w + 2 * padx; if (bw < (int)(34 * k)) bw = (int)(34 * k);
    int bh = total_h + 2 * pady;
    int W = bw + 2 * m, H = bh + tail + 2 * m;
    free(p->b_bits);
    p->b_bits = (uint32_t *)malloc((size_t)W * H * 4);
    /* render text on a temp pixmap, copy back */
    Pixmap pm = XCreatePixmap(dpy, root_win, W, H, scr_depth);
    GC gc = XCreateGC(dpy, pm, 0, NULL);
    /* manual XftColor: set the pixel directly instead of allocating a colormap
       cell (our ARGB colormap is AllocNone; allocation fails silently and the
       text then draws with a garbage colour / not at all) */
    XftColor col; XRenderColor rc = { 0x2222, 0x1e1e, 0x2a2a, 0xffff };
    col.color = rc; col.pixel = rgb_pixel(0x22, 0x1e, 0x2a);
    XSetForeground(dpy, gc, rgb_pixel(255, 255, 255)); XFillRectangle(dpy, pm, gc, 0, 0, W, H);
    XftDraw *draw = XftDrawCreate(dpy, pm, scr_visual, scr_cmap);
    int ty = m + pady + font_h;
    char *line = wrapped;
    while (line && *line) {
        char *nl = strchr(line, '\n');
        int len = nl ? (int)(nl - line) : (int)strlen(line);
        int lw = text_w(font, line, len);
        int lx = m + padx + (bw - 2 * padx - lw) / 2;
        text_run(draw, &col, font, lx, ty, line, len);
        ty += font_h + 1;
        line = nl ? nl + 1 : NULL;
    }
    XftDrawDestroy(draw);
    XImage *xi = XGetImage(dpy, pm, 0, 0, W, H, AllPlanes, ZPixmap);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            unsigned long px = XGetPixel(xi, x, y);
            unsigned r = (px >> 16) & 255, g = (px >> 8) & 255, b = px & 255;
            /* visual may not be standard-ordered; mask-decode: */
            r = (unsigned)((px & scr_visual->red_mask) >> 16) & 255;
            g = (unsigned)((px & scr_visual->green_mask) >> 8) & 255;
            b = (unsigned)(px & scr_visual->blue_mask) & 255;
            if (!scr_visual->red_mask) { r = (px >> 16) & 255; g = (px >> 8) & 255; b = px & 255; }
            p->b_bits[(size_t)y * W + x] = 0xFF000000u | (r << 16) | (g << 8) | b;
        }
    XDestroyImage(xi);
    XFreePixmap(dpy, pm); XFreeGC(dpy, gc);
    if (g_debug) {
        int dark = 0, white = 0, zero = 0;
        for (int i = 0; i < W * H; i++) { uint32_t q = p->b_bits[i]; if ((q >> 16 & 255) < 100) dark++; else if ((q >> 24) == 255) white++; if (!q) zero++; }
        fprintf(stderr, "say: %dx%d bw=%d bh=%d font=%d dark=%d white=%d zero=%d text=%.40s\n", W, H, bw, bh, bsz, dark, white, zero, utf8);
    }
    bubble_shape(p->b_bits, W, H, m, bw, bh, k < 0.5 ? 0.5 : k);
    { int rd = 115 + 5 * (int)strlen(utf8);          /* 30 ms ticks: >= ~3.5 s + reading time */
      if (ticks < 1) ticks = 1; else if (ticks * 2 > rd) rd = ticks * 2;
      if (ticks > 1) ticks = rd; }
    p->b_w = W; p->b_h = H; p->b_life = ticks; p->b_gen++;
    bubble_present(p);
}
static void say_clear(Pet *p) { if (p->bub && p->b_life <= 0) XUnmapWindow(dpy, p->bub); }
static void bubble_tick(Pet *p) { if (p->b_life > 0 && --p->b_life == 0 && p->bub) XUnmapWindow(dpy, p->bub); }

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
        if (W <= scr_w) { if (p->rd_ox > scr_w - W) p->rd_ox = scr_w - W; if (p->rd_ox < 0) p->rd_ox = 0; }
        if (H <= scr_h) { if (p->rd_oy > scr_h - H) p->rd_oy = scr_h - H; if (p->rd_oy < 0) p->rd_oy = 0; }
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
    present_buffer(p->wnd, p->rot_buf, W, H, ox, oy, p->alpha);
    p->pv_valid = 0; p->pv_w = W; p->pv_h = H; p->pv_x = ox; p->pv_y = oy;
    bubble_present(p);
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
        piv_sx = p->fw * 0.5; piv_sy = CW_GROUND_Y * p->s;
        piv_wx = p->px; piv_wy = p->py;
    } else {
        piv_sx = p->fw * 0.5; piv_sy = CW_GROUND_Y * p->s;
        piv_wx = p->px; piv_wy = p->py + p->hop;
        if (!rotating) { piv_wx = win_x(p) + piv_sx; piv_wy = win_y(p) + piv_sy; }
    }
    const uint32_t *src = p->frm[fi][p->frame];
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
                       aq == p->shown_angle_q && p->alpha == p->shown_alpha && W == p->pv_w && H == p->pv_h;
    if (content_same) {
        /* pure move: cheap XMoveWindow only, no re-upload */
        if (wx != p->pv_x || wy != p->pv_y) { XMoveWindow(dpy, p->wnd, wx, wy); XFlush(dpy); }
        p->pv_x = wx; p->pv_y = wy;
        bubble_present(p);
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
    present_buffer(p->wnd, out, W, H, wx, wy, p->alpha);
    p->pv_valid = 1; p->pv_x = wx; p->pv_y = wy; p->pv_w = W; p->pv_h = H;
    p->shown_frame = p->frame; p->shown_face = fi; p->shown_angle_q = aq; p->shown_alpha = p->alpha;
    bubble_present(p);
}

/* ------------------------------------------------------------------ behaviour */
static const char *st_names[] = { "STAND", "WALK", "SIT", "FALL", "LAND", "DRAG", "WAVE", "SURPRISE", "PET", "CROUCH", "BYE", "RAGDOLL", "GETUP", "WHANG", "EDGE" };
static void set_state(Pet *p, int s, int dur)
{
    if (g_debug && p->st != s)
        fprintf(stderr, "[t%u] %s -> %s pos=%.0f,%.0f v=%.1f,%.1f ang=%.2f w=%.3f flight=%d tgt=%d plat=%lu\n",
                g_tick, CHARS[p->who].name ? st_names[p->st] : "?", st_names[s], p->px, p->py, p->vx, p->vy,
                p->angle, p->angvel, p->flight, p->tgt_kind, (unsigned long)p->plat);
    p->st = s; p->st_t = 0; p->st_dur = dur; p->hop = 0; p->pt = 0;
}
static int on_ground(Pet *p)
{
    return p->st == ST_STAND || p->st == ST_WALK || p->st == ST_SIT || p->st == ST_LAND || p->st == ST_WAVE ||
           p->st == ST_SURPRISE || p->st == ST_PET || p->st == ST_CROUCH;
}
static int pick_other(Pet *p)
{
    int c[WHO_COUNT], n = 0;
    for (int i = 0; i < WHO_COUNT; i++)
        if (g_pets[i].alive && &g_pets[i] != p && g_pets[i].st != ST_BYE && g_pets[i].st != ST_DRAG &&
            on_ground(&g_pets[i]) && g_pets[i].plat == p->plat) c[n++] = i;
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
static int hang_win_try(Pet *p);
static int wall_grab_try(Pet *p);
static void begin_edge_sit(Pet *p, int side);
/* planned hop: choose target plat (or floor) up front, fly only to it */
static int try_jump(Pet *p)
{
    static int cand[MAX_PLATS]; static double ctx_[MAX_PLATS];
    double g = GRAV;
    int n = 0;
    for (int i = 0; i < g_nplats; i++) {
        Plat *q = &g_plats[i];
        if (q->win == p->plat) continue;
        if (q->y < p->work_t + 70 * p->s || q->y > p->work_b - 30 * p->s) continue;
        double lo = q->x0 + 18 * p->s, hi = q->x1 - 18 * p->s;
        if (lo < p->work_l + half_w(p)) lo = p->work_l + half_w(p);
        if (hi > p->work_r - half_w(p)) hi = p->work_r - half_w(p);
        if (hi - lo < 10 * p->s) continue;
        double h = p->py - q->y;
        if (h > 560 * p->s || h < -900 * p->s) continue;                       /* up to ~560 px up, any drop down */
        double tx = clampd(p->px + rnd(-420, 420) * p->s, lo, hi);
        if (fabs(tx - p->px) > 760 * p->s) continue;
        cand[n] = i; ctx_[n] = tx; n++;
    }
    int total = n + (p->plat ? 1 : 0);
    if (!total) return 0;
    int k = rnd(0, total - 1);
    double tx, ty;
    p->flight = FLIGHT_TARGET; p->angvel = 0; p->angle = 0;
    if (k < n) {
        Plat *q = &g_plats[cand[k]];
        tx = ctx_[k]; ty = q->y;
        p->tgt_kind = TGT_PLAT; p->tgt_win = q->win;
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

static void choose_next(Pet *p)
{
    int r = rnd(0, 99);
    int other = pick_other(p);
    if (r < 24 && try_jump(p)) return;
    if (r < 31 && try_hang(p)) return;
    if (r < 38 && p->plat && try_edge(p)) return;
    if (other >= 0 && r < 26) { p->walk_follow = 0; p->walk_to = other; set_state(p, ST_WALK, 360); return; }
    if (r < 40)      { p->facing = rnd(0, 1) ? -1 : 1; p->walk_follow = 0; p->walk_to = -1; set_state(p, ST_WALK, rnd(60, 230)); }
    else if (r < 48) { p->walk_follow = 1; p->walk_to = -1; set_state(p, ST_WALK, rnd(90, 260)); }
    else if (r < 63) { p->sit_sleep = 0; set_state(p, ST_SIT, rnd(200, 560)); }
    else if (r < 70) { set_state(p, ST_WAVE, 54); }
    else if (r < 76) { say(p, pick(CHARS[p->who].idle), 85); set_state(p, ST_STAND, rnd(60, 120)); }
    else             { if (rnd(0, 2) == 0) p->facing = -p->facing; set_state(p, ST_STAND, rnd(40, 130)); }
}

static void land_soft(Pet *p, double impact)
{
    p->vx = p->vy = 0; p->angle = 0; p->angvel = 0; p->rb_on = 0;
    set_state(p, ST_LAND, impact > 870 ? 16 : 9);
    if (p->first_landing) { p->first_landing = 0; say(p, pick(CHARS[p->who].hi), 70); }
    else if (impact > 1070 && rnd(0, 1)) say(p, pick(CHARS[p->who].land), 60);
}

/* stand on window w (0 = the desktop floor): record its live geometry */
static void attach_plat(Pet *p, Window w)
{
    p->plat = 0; p->gvy = 0; p->wt_n = 0;
    if (!w) return;
    int wl, wt, pwl, pwt;
    Plat *q = find_seg(w, p->px);
    if (q && live_get(w, &wl, &wt, &pwl, &pwt)) {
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
    if (!live_get(p->plat, &wl, &wt, &pwl, &pwt)) { drop_off(p); return; }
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
    double free_y = p->gvy * FRAME_DT + g_world.g * FRAME_DT * FRAME_DT;      /* where gravity alone would take his feet */
    p->plat_x0 += (int)dx; p->plat_x1 += (int)dx; p->plat_wl = wl; p->plat_wt = wt;
    p->px += dx;
    if (free_y < dy2 - 1.5) {
        /* the surface fell away (or stopped while he was moving up): he keeps his own velocity */
        Window w = p->plat;
        p->plat = 0; p->rb_on = 0; p->leave_win = 0;
        p->vx = dx / FRAME_DT * 0.6; p->vy = p->gvy;
        p->flight = FLIGHT_TARGET; p->tgt_kind = TGT_PLAT; p->tgt_win = w;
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
    Plat *q = find_seg(p->plat, p->px);
    int wl, wt, pwl, pwt;
    /* he stands only on a part of the window that is actually visible:
       covered / minimised / closed top edge -> he falls */
    if (!q || !live_get(p->plat, &wl, &wt, &pwl, &pwt)) { if (p->st == ST_GETUP) { p->plat = 0; } else drop_off(p); return; }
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
            if (g_debug) fprintf(stderr, "dice: window %lx top=%.0f ahead=%d chance=%d%% -> %s\n", (unsigned long)win, top, m, pct, catches ? "LAND" : "pass");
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
        { L_TORSO, L_HEAD,     J_NECK,    -0.9, 0.9 },
        { L_TORSO, L_ARM_FAR,  J_SH_FAR,  -2.8, 2.8 },
        { L_TORSO, L_ARM_NEAR, J_SH_NEAR, -2.8, 2.8 },
        { L_TORSO, L_LEG_FAR,  J_HIP_FAR, -1.4, 1.4 },
        { L_TORSO, L_LEG_NEAR, J_HIP_NEAR,-1.4, 1.4 },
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
        if (pose == 1 && (defs[k].j == J_HIP_FAR || defs[k].j == J_HIP_NEAR)) {
            /* sitting: the two legs start stacked on top of each other. Let them settle slightly apart
               (a splayed, limp sit) and give them a little push in opposite directions */
            double sgn = (defs[k].j == J_HIP_FAR ? 1.0 : -1.0) * (p->facing > 0 ? -1.0 : 1.0);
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

static void fall_frame(Pet *p)
{
    RBStats st;
    flight_physics(p, 1, &st);
    p->frame = sit_body(p) ? p->rb_frame : F_FALL0;
    if (p->flight == FLIGHT_TARGET && p->tgt_kind == TGT_PLAT && p->tgt_win && p->rb_on && wall_grab_try(p)) return;     /* ran into the wall of his target window */
    if (p->tgt_kind == TGT_HANG && hang_win_try(p)) return;        /* jumped up to a window: grabs its bottom edge */
    if (p->tgt_kind == TGT_HANG && p->vy > 80) { p->tgt_kind = TGT_FLOOR; p->tgt_win = 0; }    /* missed it */
    if (fabs(p->vx) > 50 && fabs(p->angle) < 0.4) p->facing = p->vx < 0 ? -1 : 1;
    if (hit_is_floor_like(&st) && p->vy > -30) {
        double imp = st.impact;
        Window sw = hit_window(&st);
        attach_plat(p, sw);
        p->popping = p->jumping = 0;
        p->py = ground_y(p) - frame_low(p, F_LAND);
        double hardv = p->hop_soft ? 1800.0 : HARD_LANDING;       /* a hop he chose himself is landed on his feet from higher up */
        p->hop_soft = 0;
        if (imp > hardv || fabs(wrap_pi(p->angle)) > 0.45) {
            /* a hard landing: he crumples, topples and tumbles (real rigid-body bounce) */
            p->flight = FLIGHT_TARGET;
            if (sw) { p->tgt_kind = TGT_PLAT; p->tgt_win = sw; } else { p->tgt_kind = TGT_FLOOR; p->tgt_win = 0; }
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
    if (p->rest_t > 0.45 || (g_gscale > 0 && p->pt > 14.0)) {
        /* lying still: get up on whatever he is lying on */
        Window sw = st.touching && st.hit_ny < -0.5 ? hit_window(&st) : 0;
        if (sit_body(p) && !p->limbs) { rb_switch_frame(p, F_FALL0); b = &p->rb[0]; }
        p->rd_phi0 = b->phi; p->rd_ax = p->px;
        attach_plat(p, sw);
        p->vx = p->vy = 0; p->rg_t = 0;
        set_state(p, ST_GETUP, 0);
        if (rnd(0, 1)) say(p, pick(CHARS[p->who].land), 55);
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
    }
}

/* ------------------------------------------------------------------ drag / throw */
/* hold point: exactly where the user grabbed. Whole-body mode pins body 0 at that spot of the sprite;
   limb mode pins the grabbed part (head, torso, or the limb at the matching distance along it). */
static void drag_limbs_on(Pet *p);
static int limb_joint(int l)
{ return l == L_ARM_FAR ? J_SH_FAR : l == L_ARM_NEAR ? J_SH_NEAR : l == L_LEG_FAR ? J_HIP_FAR : J_HIP_NEAR; }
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
    double hx = FS(p)->head[fi][p->frame][0] * 0.1 * p->s, hy = FS(p)->head[fi][p->frame][1] * 0.1 * p->s;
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

static void begin_drag(Pet *p)
{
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

static void drag_frame(Pet *p)
{
    int cx, cy;
    if (p->st == ST_WHANG || p->st == ST_EDGE) { cx = (int)lround(p->tg_x); cy = (int)lround(p->tg_y); }     /* scripted: the "cursor" is the ledge */
    else pointer_pos(&cx, &cy);
    p->pin.tx = cx; p->pin.ty = cy;
    /* held: only the floor/dock, walls and ceiling are solid; window tops do NOT grab him
       while he is carried (he only lands on one after you let go) */
    if (p->hang_phase == 1) { p->pin.freq = 9; p->pin.zeta = 0.8; p->pin.max_f = 1e9; }      /* pulling himself up: a soft reach, not an instant snap */
    else if (p->hang_phase == 2 || p->hang_phase == 4) { p->pin.freq = 28; p->pin.zeta = 1.0; p->pin.max_f = 1e9; }
    else { p->pin.freq = 40; p->pin.zeta = 1.0; }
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
    if (p->hang_phase == 0) {          /* (while he holds on by his hands the pin alone holds him: teleporting a swinging body pumps energy into it) */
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
    rb_sync_pet(p);
    p->frame = p->limbs ? F_DANGLE2 : p->rb_frame;
    /* swing detection: whip him around fast enough and the limbs let go */
    RBody *b0 = &p->rb[0];
    double spd = hypot(b0->vx, b0->vy), spin = fabs(b0->w);
    if (g_debug && getenv("CLOCKWISE_DEBUG_STILL") && g_frame % 30 == 0) fprintf(stderr, "STILL f%u limbs=%d spd=%.0f spin=%.2f still=%.2f phase=%d\n", g_frame, p->limbs, spd, spin, p->still_t, p->hang_phase);
    if (!p->limbs && !(spin < 3.0 && spd < 400 && p->hang_phase == 0)) p->still_t = 0;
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
        if (spin < 3.0 && spd < 400) { p->calm_t += FRAME_DT; p->still_t += FRAME_DT; } else { p->calm_t = 0; p->still_t = 0; }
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
    p->dragging = 0;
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
        set_state(p, ST_RAGDOLL, 0);
        limbs_begin(p);
        if (sp > 800 && p->b_life <= 0 && rnd(0, 1)) say(p, pick(CHARS[p->who].drag), 55);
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
    p->hang_phase = 0; p->weld_on = 0; p->wh_climb = 0; p->rest_t = 0; p->leave_win = 0;
    p->flight = FLIGHT_ANY; p->tgt_kind = TGT_NONE; p->tgt_win = 0; memset(p->dec_st, 0, sizeof p->dec_st);
    if (ragdoll) { set_state(p, ST_RAGDOLL, 0); limbs_begin(p); } else set_state(p, ST_FALL, 0);
}
/* stand back up on the window he is at (after climbing over its top or finishing a sit on the edge) */
static void stand_up_on(Pet *p, Window w, double x, double y)
{
    RBody *t = &p->rb[p->bidx[L_TORSO] >= 0 ? p->bidx[L_TORSO] : 0];
    p->rd_phi0 = t->phi; p->rd_ax = x; p->px = x; p->py = y;
    attach_plat(p, w);
    if (!p->plat) { release_scripted(p, 0); return; }
    p->vx = p->vy = 0; p->rg_t = 0; p->hang_phase = 0; p->wh_climb = 0;
    set_state(p, ST_GETUP, 0);
}

/* take hold of a window with both hands (wall: 0 = underside, -1 = its left wall, +1 = its right wall) at (gx,gy) */
static int scripted_grab(Pet *p, Window w, int wall, double gx, double gy)
{
    int x0, yt, x1, yb;
    if (!win_rect(w, &x0, &yt, &x1, &yb)) return 0;
    if (!p->limbs) { rb_switch_frame(p, F_FALL0); limbs_begin(p); }
    if (!p->limbs || p->bidx[L_ARM_NEAR] < 0) return 0;
    limbs_hang_pose(p);
    p->grab_kind = 2; p->grab_limb = L_ARM_NEAR; p->grab_t = 1;
    p->tg_x = gx; p->tg_y = gy;
    hang_begin(p);
    if (p->hang_phase != 1) return 0;
    p->wh_win = w; p->wh_wall = wall;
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

/* jump up and grab the underside of a window (monkey bars) */
static int try_hang(Pet *p)
{
    if (!RAGDOLL_LIMBS || !on_ground(p) || p->st == ST_SIT) return 0;
    double hs = stand_height(p), g = GRAV;
    int best = -1; double bx = 0, bn = 0;
    for (int i = 0; i < g_nhseg; i++) {
        HSeg *q = &g_hseg[i];
        if (q->kind != 0 || q->win == p->plat) continue;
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
    if (!win_rect(p->tgt_win, &x0, &yt, &x1, &yb)) { p->tgt_kind = TGT_FLOOR; p->tgt_win = 0; return 0; }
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
    if (!win_rect(p->wh_win, &x0, &yt, &x1, &yb) || !p->limbs) { release_scripted(p, 1); return; }   /* the window is gone */
    double dt = FRAME_DT;
    if (p->hang_phase == 2) {
        p->wh_t += dt;
        if (getenv("CLOCKWISE_DEBUG_HANG") && (g_frame % 30) == 0) fprintf(stderr, "[hang] t=%.1f wall=%d climb=%d tg=(%.0f,%.0f) torso=(%.0f,%.0f)\n", p->wh_t, p->wh_wall, p->wh_climb, p->tg_x, p->tg_y, p->rb[p->bidx[L_TORSO]].x, p->rb[p->bidx[L_TORSO]].y);
        if (p->wh_wall) {                                            /* on a wall: climb to the top and over it */
            p->tg_x = p->wh_wall < 0 ? x0 : x1;
            if (p->wh_t > p->wh_dur) {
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
            if (covered_by_above(p->wh_win, p->tg_x, p->tg_y) || !find_seg(p->wh_win, p->tg_x)) { release_scripted(p, 0); return; }
            if (p->tg_y <= yt + 6) { stand_up_on(p, p->wh_win, p->tg_x, yt); return; }
        } else {
            HSeg *hs = hseg_at(p->wh_win, 0, p->tg_x, 10);
            if (!hs) { release_scripted(p, 0); return; }              /* his handhold is covered (another window came to the front) */
            if (p->wh_pause > 0) p->wh_pause -= dt;
            else {
                p->wh_dx += p->wh_dir * 80 * p->s * dt;              /* hand over hand along the bottom edge */
                double lo = hs->a - x0 + 24 * p->s, hi = hs->b - x0 - 24 * p->s;
                if (hi < lo) { release_scripted(p, 0); return; }
                if (p->wh_dx < lo) { p->wh_dx = lo; p->wh_dir = 1; p->wh_pause = 0.5 + 0.1 * rnd(0, 8); }
                if (p->wh_dx > hi) { p->wh_dx = hi; p->wh_dir = -1; p->wh_pause = 0.5 + 0.1 * rnd(0, 8); }
                if (rnd(0, 399) == 0) { p->wh_pause = 0.4 + 0.1 * rnd(0, 10); if (rnd(0, 1)) p->wh_dir = -p->wh_dir; }
            }
            p->tg_y = yb;
            if (p->wh_t > p->wh_dur) {
                if (rnd(0, 99) < 55 && yb - yt > 50 && climb_room(p, yt) && find_seg(p->wh_win, p->tg_x)) { p->wh_climb = 1; if (p->b_life <= 0) say(p, pick(CHARS[p->who].wave), 60); }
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
    Plat *q = find_seg(p->plat, p->px);
    if (!q) return 0;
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
    p->pin.lx = p->jnt[fi][J_HIP_NEAR][0] - T->com_sx; p->pin.ly = p->jnt[fi][J_HIP_NEAR][1] - T->com_sy;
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
    if (p->st == ST_SIT && p->sit_sleep) { p->sit_sleep = 0; say(p, pick(CHARS[p->who].wake), 80); set_state(p, ST_STAND, 60); return; }
    if (p->st == ST_RAGDOLL || p->st == ST_GETUP || p->st == ST_WHANG || p->st == ST_EDGE) { say(p, pick(CHARS[p->who].click), 50); return; }
    say(p, pick(CHARS[p->who].click), p->st == ST_FALL ? 50 : 60);
    if (p->st != ST_FALL) set_state(p, ST_SURPRISE, 20);
}

static void rub(Pet *p, int cx, int cy)
{
    if (p->pressed || p->dragging || p->st == ST_BYE || p->st == ST_FALL || p->st == ST_DRAG ||
        p->st == ST_RAGDOLL || p->st == ST_GETUP || p->st == ST_WHANG || p->st == ST_EDGE) return;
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
            set_state(p, ST_PET, 0); p->pet_say_t = 0;
            say(p, pick(CHARS[p->who].pet), 70);
        }
    }
}

/* ------------------------------------------------------------------ main step */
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

    if (--p->next_blink <= 0) { p->blink_t = 4; p->next_blink = rnd(70, 170); }
    if (p->blink_t > 0) p->blink_t--;
    if ((p->st == ST_STAND || p->st == ST_SIT || p->st == ST_WALK) && --p->chatter_t <= 0) {
        p->chatter_t = rnd(650, 1500);
        if (p->b_life <= 0) say(p, p->st == ST_SIT && p->sit_sleep ? pick(CHARS[p->who].zzz) : pick(CHARS[p->who].idle), 85);
    }
    if (p->alpha < 255 && p->st != ST_BYE) { p->alpha += 30; if (p->alpha > 255) p->alpha = 255; }

    if (on_ground(p)) { p->py = ground_y(p) - frame_low(p, p->frame); p->px = clampd(p->px, left, right); p->angle = 0; }

    switch (p->st) {
    case ST_STAND:
        p->frame = p->blink_t ? F_STAND_BLINK : ((p->st_t / 28) % 2 ? F_IDLE2 : F_STAND);
        if (p->st_t >= p->st_dur) choose_next(p);
        break;

    case ST_WALK: {
        double tx = 0; int target = 0;
        if (p->walk_follow) { int cx, cy; pointer_pos(&cx, &cy); tx = cx; target = 1; }
        else if (p->walk_to >= 0) {
            Pet *o = &g_pets[p->walk_to];
            if (!o->alive || o->st == ST_BYE || o->plat != p->plat || !on_ground(o)) { p->walk_to = -1; set_state(p, ST_STAND, 40); break; }
            tx = o->px + (p->px < o->px ? -1 : 1) * 34 * p->s; target = 2;
        }
        if (target) {
            tx = clampd(tx, left, right);
            double dx = tx - p->px;
            if (fabs(dx) < (target == 1 ? 34 : 6) * p->s) {
                if (target == 2) {
                    Pet *o = &g_pets[p->walk_to];
                    p->facing = o->px < p->px ? -1 : 1; p->walk_to = -1;
                    set_state(p, ST_WAVE, 54); say(p, pick(CHARS[p->who].wave), 60);
                } else {
                    p->walk_follow = 0;
                    if (rnd(0, 1)) set_state(p, ST_WAVE, 54); else set_state(p, ST_STAND, rnd(40, 100));
                }
                p->frame = F_STAND; break;
            }
            p->facing = dx < 0 ? -1 : 1;
        }
        p->frame = F_WALK0 + (p->st_t / 4) % 6;
        p->px += p->facing * (32.0 / 24.0) * p->s;
        if (p->px <= left || p->px >= right) {
            int at_edge = (p->px <= left && edge_l) || (p->px >= right && edge_r);
            p->px = clampd(p->px, left, right);
            if (target) { p->walk_follow = 0; p->walk_to = -1; set_state(p, ST_STAND, 50); p->frame = F_STAND; break; }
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
        if (p->st_t >= p->st_dur) { p->walk_follow = 0; p->walk_to = -1; p->edge_pending = 0; set_state(p, ST_STAND, rnd(30, 90)); }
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
            p->leave_win = p->plat; p->leave_t = 0.4;
            p->plat = 0; p->rb_on = 0;
            p->vx = p->jvx * TPS; p->vy = p->jvy * TPS;
            p->jumping = 1; p->popping = 0;
            set_state(p, ST_FALL, 0);
            p->frame = F_FALL0;
        }
        break;

    case ST_LAND:
        p->frame = F_LAND;
        if (p->st_t >= p->st_dur) set_state(p, ST_STAND, rnd(30, 80));
        break;

    case ST_DRAG:
        break;                                   /* held: simulated in phys_frame() */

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
    case ST_DRAG: drag_frame(p); break;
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
                attach_plat(p, hit_window(&st));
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
    rb_sync_pet(v); choose_throw_target(v); set_state(v, ST_RAGDOLL, 0); limbs_begin(v);
    if (v->b_life <= 0) say(v, pick(CHARS[v->who].land), 55);
}
static void pets_collide(void)
{
    PetCol pc[WHO_COUNT]; int np = 0;
    for (int i = 0; i < WHO_COUNT; i++) {
        Pet *p = &g_pets[i];
        if (!p->alive || p->st == ST_BYE || p->alpha < 128 || p->popping || p->jumping || p->first_landing) continue;
        PetCol *c = &pc[np]; memset(c, 0, sizeof *c); c->p = p;
        if (p->rb_on && p->nrb > 0) {
            for (int k = 0; k < p->nrb; k++) { RBody *b = &p->rb[k]; b->c = cos(b->phi); b->s = sin(b->phi); c->b[c->n++] = b; }
            c->mobile = p->st != ST_DRAG && p->st != ST_WHANG && p->st != ST_EDGE;
        } else {
            int fr = p->frame; if (fr < 0 || fr >= F_COUNT) fr = F_STAND;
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
        if (maxc > PETHIT_V / g_sens) {                                /* a hard hit: whoever was not already flying is knocked down */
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
    p->work_l = work_l; p->work_t = work_t; p->work_r = work_r; p->work_b = work_b;
    p->s = g_size;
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
            p->plat = near_pet->plat; p->plat_x0 = near_pet->plat_x0; p->plat_x1 = near_pet->plat_x1;
            p->plat_wl = near_pet->plat_wl; p->plat_wt = near_pet->plat_wt;
        }
        p->px = clampd(near_pet->px + off, lo, hi);
    } else {
        int span = (int)(p->work_r - p->work_l - 2 * hw - 40 * p->s);
        p->px = p->work_l + hw + 20 * p->s + (span > 0 ? rnd(0, span) : 0);
    }
    p->vx = 0; p->vy = -13 * sqrt(p->s) * TPS;
    p->flight = FLIGHT_ANY;
    set_state(p, ST_FALL, 0);

    p->wnd = make_top_window(1);
    p->bub = make_top_window(0);
    XDefineCursor(dpy, p->wnd, cur_hand);
    XMapWindow(dpy, p->wnd);
    XFlush(dpy);
    present(p);
}

static void despawn(Pet *p)
{
    if (!p->alive) return;
    p->alive = 0;
    if (p->bub) XDestroyWindow(dpy, p->bub);
    if (p->wnd) XDestroyWindow(dpy, p->wnd);
    for (int f = 0; f < 2; f++) for (int i = 0; i < F_COUNT; i++) { free(p->frm[f][i]); p->frm[f][i] = NULL; rb_free(&p->shp[f][i]); }
    for (int i = 0; i < RB_MAXB; i++) rb_free(&p->rb[i]);
    for (int f = 0; f < 6; f++) for (int l = 0; l < L_COUNT; l++) { free(p->lay[f][l]); p->lay[f][l] = NULL; free(p->lhalo[f][l]); p->lhalo[f][l] = NULL; rb_free(&p->part[f][l]); }
    p->rb_on = 0; p->limbs = 0;
    free(p->b_bits); p->b_bits = NULL;
    free(p->rot_buf); p->rot_buf = NULL; p->rot_cap = 0;
    pcache_forget(p->wnd); pcache_forget(p->bub);
    p->wnd = p->bub = 0;
    XFlush(dpy);
    if (alive_count() == 0) g_quit = 1;
}
static Pet *pet_by_win(Window w)
{
    for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive && (g_pets[i].wnd == w || g_pets[i].bub == w)) return &g_pets[i];
    return NULL;
}

/* ------------------------------------------------------------------ menu */
typedef struct { char label[64]; char sub[28]; int id; int checked, grey, sep; } MItem;
static MItem g_mitems[96]; static int g_nmi;
static Window g_menu_win;
static int g_menu_hi = -1;
static Pet *g_menu_pet;
static int g_menu_w, g_menu_h, g_menu_x, g_menu_y;

static void menu_close(void)
{
    if (g_menu_win) { pcache_forget(g_menu_win); XDestroyWindow(dpy, g_menu_win); g_menu_win = 0; }
    g_menu_pet = NULL; g_nmi = 0; g_menu_hi = -1;
    XUngrabPointer(dpy, CurrentTime); XFlush(dpy);
}
static void handle_cmd(Pet *p, int cmd);
static void menu_draw(void)
{
    int W = g_menu_w, H = g_menu_h;
    uint32_t *bits = (uint32_t *)calloc((size_t)W * H, 4);
    Pixmap pm = XCreatePixmap(dpy, root_win, W, H, scr_depth);
    GC gc = XCreateGC(dpy, pm, 0, NULL);
    XSetForeground(dpy, gc, rgb_pixel(0xf4, 0xf1, 0xea)); XFillRectangle(dpy, pm, gc, 0, 0, W, H);
    XSetForeground(dpy, gc, rgb_pixel(0x2a, 0x28, 0x38)); XDrawRectangle(dpy, pm, gc, 0, 0, W - 1, H - 1);
    XftDraw *draw = XftDrawCreate(dpy, pm, scr_visual, scr_cmap);
    XftColor dark, grey, white;
    XRenderColor rd = { 0x2222, 0x1e1e, 0x2a2a, 0xffff }, rg = { 0x9999, 0x9999, 0xa5a5, 0xffff }, rw = { 0xffff, 0xffff, 0xffff, 0xffff };
    dark.color = rd;  dark.pixel = rgb_pixel(0x22, 0x1e, 0x2a);
    grey.color = rg;  grey.pixel = rgb_pixel(0x99, 0x99, 0xa5);
    white.color = rw; white.pixel = rgb_pixel(0xff, 0xff, 0xff);
    int ih = 22;
    for (int i = 0; i < g_nmi; i++) {
        int y = i * ih;
        if (g_mitems[i].sep) { XSetForeground(dpy, gc, rgb_pixel(0xbd, 0xb8, 0xa8)); XDrawLine(dpy, pm, gc, 6, y + ih / 2, W - 6, y + ih / 2); continue; }
        if (i == g_menu_hi && !g_mitems[i].grey) { XSetForeground(dpy, gc, rgb_pixel(0x3a, 0x6f, 0xd8)); XFillRectangle(dpy, pm, gc, 1, y + 1, W - 2, ih - 2); }
        XftDrawStringUtf8(draw, (i == g_menu_hi && !g_mitems[i].grey) ? &white : (g_mitems[i].grey ? &grey : &dark),
                          g_font_small, 22, y + ih - 6, (const FcChar8 *)g_mitems[i].label, strlen(g_mitems[i].label));
        if (g_mitems[i].checked) {
            XftDrawStringUtf8(draw, (i == g_menu_hi && !g_mitems[i].grey) ? &white : &dark, g_font_small, 6, y + ih - 6, (const FcChar8 *)"\xe2\x9c\x93", 3);
        }
    }
    XftDrawDestroy(draw);
    XImage *xi = XGetImage(dpy, pm, 0, 0, W, H, AllPlanes, ZPixmap);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            unsigned long px = XGetPixel(xi, x, y);
            unsigned r = (unsigned)((px & scr_visual->red_mask) >> 16) & 255;
            unsigned g = (unsigned)((px & scr_visual->green_mask) >> 8) & 255;
            unsigned b = (unsigned)(px & scr_visual->blue_mask) & 255;
            if (!scr_visual->red_mask) { r = (px >> 16) & 255; g = (px >> 8) & 255; b = px & 255; }
            bits[(size_t)y * W + x] = 0xFF000000u | (r << 16) | (g << 8) | b;
        }
    XDestroyImage(xi); XFreePixmap(dpy, pm); XFreeGC(dpy, gc);
    present_buffer(g_menu_win, bits, W, H, g_menu_x, g_menu_y, 255);
    free(bits);
}
static void mi_add(const char *label, int id, int checked, int grey, int sep)
{
    MItem *m = &g_mitems[g_nmi++];
    snprintf(m->label, sizeof(m->label), "%s", label ? label : ""); m->sub[0] = 0;
    m->id = id; m->checked = checked; m->grey = grey; m->sep = sep;
}
static void mi_add_sub(const char *sub, const char *label, int id, int checked)
{
    mi_add(label, id, checked, 0, 0);
    snprintf(g_mitems[g_nmi - 1].sub, sizeof g_mitems[g_nmi - 1].sub, "%s", sub);
}
/* ---- native menu: the user's own desktop draws it (Qt helper `clockwise-menu6` / `clockwise-menu5`
   next to the executable). If neither helper starts, the built-in menu below is used. */
static long long now_ns(void);
static struct { int cancel; pid_t pid; int fd, cand; Pet *pet; int mx, my, len; char buf[64]; char payload[12288]; int plen; long long t0; } g_nm;
static int g_force_builtin;
static long long g_menu_open_ns;
static void show_menu(Pet *p, int mx, int my);
static int native_menu_spawn(void)
{
    static const char *names[2] = { "clockwise-menu6", "clockwise-menu5" };
    char self[512]; ssize_t n = readlink("/proc/self/exe", self, sizeof self - 1);
    if (n <= 0) return 0;
    self[n] = 0; char *sl = strrchr(self, '/'); if (!sl) return 0; *sl = 0;
    for (; g_nm.cand < 2; g_nm.cand++) {
        char path[640]; snprintf(path, sizeof path, "%s/%s", self, names[g_nm.cand]);
        if (access(path, X_OK) != 0) continue;
        int in[2], out[2];
        if (pipe(in) < 0) return 0;
        if (pipe(out) < 0) { close(in[0]); close(in[1]); return 0; }
        pid_t pid = fork();
        if (pid < 0) { close(in[0]); close(in[1]); close(out[0]); close(out[1]); return 0; }
        if (pid == 0) {
            dup2(in[0], 0); dup2(out[1], 1);
            close(in[0]); close(in[1]); close(out[0]); close(out[1]); close(ConnectionNumber(dpy));
            { const char *o = getenv("CLOCKWISE_ORIG_LD_LIBRARY_PATH"); if (o) { if (*o) setenv("LD_LIBRARY_PATH", o, 1); else unsetenv("LD_LIBRARY_PATH"); } }   /* AppImage: Qt must use the system libs, not ours */
            char xs[16], ys[16]; snprintf(xs, sizeof xs, "%d", g_nm.mx); snprintf(ys, sizeof ys, "%d", g_nm.my);
            execl(path, path, xs, ys, (char *)NULL);
            _exit(127);
        }
        close(in[0]); close(out[1]);
        signal(SIGPIPE, SIG_IGN);
        for (int off = 0; off < g_nm.plen; ) { ssize_t w = write(in[1], g_nm.payload + off, g_nm.plen - off); if (w <= 0) break; off += (int)w; }
        close(in[1]);
        fcntl(out[0], F_SETFL, fcntl(out[0], F_GETFL) | O_NONBLOCK);
        g_nm.pid = pid; g_nm.fd = out[0]; g_nm.len = 0; g_nm.buf[0] = 0; g_nm.t0 = now_ns();
        return 1;
    }
    return 0;
}
static int native_menu_open(Pet *p, int mx, int my)
{
    if (g_force_builtin) return 0;
    if (g_nm.pid) { kill(g_nm.pid, SIGTERM); waitpid(g_nm.pid, NULL, 0); close(g_nm.fd); g_nm.pid = 0; }
    g_nm.cancel = 0; g_menu_open_ns = now_ns(); g_nm.plen = 0; g_nm.cand = 0; g_nm.pet = p; g_nm.mx = mx; g_nm.my = my;
    char cursub[28] = "";
    for (int i = 0; i < g_nmi && g_nm.plen < (int)sizeof g_nm.payload - 160; i++) {
        MItem *m = &g_mitems[i];
        if (strcmp(cursub, m->sub)) {
            if (cursub[0]) g_nm.plen += snprintf(g_nm.payload + g_nm.plen, 16, "E\n");
            if (m->sub[0]) g_nm.plen += snprintf(g_nm.payload + g_nm.plen, 64, "M\t%s\n", m->sub);
            snprintf(cursub, sizeof cursub, "%s", m->sub);
        }
        if (m->sep) g_nm.plen += snprintf(g_nm.payload + g_nm.plen, 128, "S\n");
        else if (m->grey && m->id == 0) g_nm.plen += snprintf(g_nm.payload + g_nm.plen, 128, "T\t%s\n", m->label);
        else g_nm.plen += snprintf(g_nm.payload + g_nm.plen, 128, "I\t%d\t%s%s\t%s\n", m->id, m->checked ? "c" : "", m->grey ? "d" : "", m->label);
    }
    if (cursub[0]) g_nm.plen += snprintf(g_nm.payload + g_nm.plen, 16, "E\n");
    return native_menu_spawn();
}
static void native_menu_fail(const char *why)
{
    fprintf(stderr, "Clockwise: native menu helper unavailable (%s) - using the built-in menu\n", why);
    g_force_builtin = 1; show_menu(g_nm.pet, g_nm.mx, g_nm.my); g_force_builtin = 0;
}
static void kw_activation_changed(void)
{
    /* the user switched to another application: a right-click menu left open must go away */
    if (now_ns() - g_menu_open_ns < 600000000LL) return;
    if (g_nm.pid && strchr(g_nm.buf, 'R')) { g_nm.cancel = 1; kill(g_nm.pid, SIGTERM); }
    if (g_menu_win) menu_close();
}
static void native_menu_poll(void)
{
    if (!g_nm.pid) return;
    for (;;) {
        char tmp[32]; ssize_t n = read(g_nm.fd, tmp, sizeof tmp);
        if (n > 0) { for (ssize_t i = 0; i < n && g_nm.len < (int)sizeof g_nm.buf - 1; i++) g_nm.buf[g_nm.len++] = tmp[i]; g_nm.buf[g_nm.len] = 0; continue; }
        if (n < 0 && (errno == EAGAIN || errno == EINTR)) break;            /* still open */
        goto finished;                                                      /* EOF: helper finished */
    }
    /* still running: if it never reports that its menu is showing, give up on it */
    if (!strchr(g_nm.buf, 'R') && now_ns() - g_nm.t0 > 2000000000LL) {
        kill(g_nm.pid, SIGKILL); waitpid(g_nm.pid, NULL, 0); close(g_nm.fd); g_nm.pid = 0;
        native_menu_fail("no response");
    }
    return;
finished:;
    int st = 0; waitpid(g_nm.pid, &st, 0); close(g_nm.fd); g_nm.pid = 0;
    if (g_nm.cancel) { g_nm.cancel = 0; return; }                          /* closed because the user clicked elsewhere */
    int id = 0;                                                             /* last numeric line of the output */
    for (char *l = g_nm.buf; l && *l; ) { if (*l >= '0' && *l <= '9') id = atoi(l); char *nl = strchr(l, '\n'); l = nl ? nl + 1 : NULL; }
    int ok = WIFEXITED(st) && WEXITSTATUS(st) == 0;
    long long lived_ms = (now_ns() - g_nm.t0) / 1000000;
    if (id > 0) { handle_cmd(g_nm.pet, id); return; }
    if (WIFEXITED(st) && WEXITSTATUS(st) == 127) {                          /* helper could not start (that Qt version is missing) */
        g_nm.cand++;
        if (native_menu_spawn()) return;
        native_menu_fail("no Qt helper could start"); return;
    }
    if (!ok) { g_nm.cand++; if (native_menu_spawn()) return; native_menu_fail("helper crashed"); return; }
    if (lived_ms < 350 && !strchr(g_nm.buf, 'R')) { native_menu_fail("closed immediately"); return; }
    /* otherwise: the user dismissed it */
}
static void show_menu(Pet *p, int mx, int my)
{
    if (g_menu_win) menu_close();
    g_nmi = 0; g_menu_pet = p;
    if (p) {
        { char nm[48]; wc_to_utf8(CHARS[p->who].name, nm, sizeof(nm)); mi_add(nm, 0, 0, 1, 0); }
        mi_add("", 0, 0, 0, 1);
        mi_add("Say something", IDM_SAY, 0, 0, 0);
        mi_add("Wave", IDM_WAVE, 0, 0, 0);
        mi_add("Sit down", IDM_SIT, 0, 0, 0);
        mi_add("Follow my cursor", IDM_FOLLOW, 0, 0, 0);
        mi_add("Jump onto a window", IDM_JUMP, 0, 0, 0);
        mi_add("Hang from a window", IDM_HANG, 0, 0, 0);
        mi_add("Sit on a ledge", IDM_EDGE, 0, 0, 0);
        if (p->who == WHO_CLOCKWISE)
            mi_add(p->set == SET_CLOCK ? "Switch to teen head" : "Switch to clock head", IDM_HEAD, 0, 0, 0);
    }
    for (int i = 0; i < WHO_COUNT; i++) if (!g_pets[i].alive) {
        char b[64]; char nm[48]; wc_to_utf8(CHARS[i].name, nm, sizeof(nm));
        snprintf(b, sizeof(b), "Bring %s", nm); mi_add(b, IDM_BRING + i, 0, 0, 0);
    }
    if (g_nmi && !g_mitems[g_nmi-1].sep) mi_add("", 0, 0, 0, 1);
    for (int g = 0; g < 5; g++) {
        int cnt = 0; while (cnt < 5 && SET_OPT[g][cnt]) cnt++;
        if (g_force_builtin) {                         /* plain built-in menu: one item per setting, click to cycle */
            char lab[96]; snprintf(lab, sizeof lab, "%s: %s (click to change)", SET_NAME[g], SET_OPT[g][g_set_sel[g]]);
            mi_add(lab, IDM_SET + g * 10 + (g_set_sel[g] + 1) % cnt, 0, 0, 0);
        } else for (int o = 0; o < cnt; o++) mi_add_sub(SET_NAME[g], SET_OPT[g][o], IDM_SET + g * 10 + o, o == g_set_sel[g]);
    }
    if (g_nmi && !g_mitems[g_nmi-1].sep) mi_add("", 0, 0, 0, 1);
    mi_add("Tiny", IDM_TINY, g_size == SIZE_TINY, 0, 0);
    mi_add("Medium", IDM_MEDIUM, g_size == SIZE_MEDIUM, 0, 0);
    mi_add("Big", IDM_BIG, g_size == SIZE_BIG, 0, 0);
    if (p) { char b[80]; char nm[48]; wc_to_utf8(CHARS[p->who].name, nm, sizeof(nm)); snprintf(b, sizeof(b), "Bye %s", nm); mi_add(b, IDM_BYE_ONE, 0, 0, 0); }
    mi_add("Bye everyone (exit)", IDM_BYE_ALL, 0, 0, 0);
    if (native_menu_open(p, mx, my)) { g_nmi = 0; g_menu_pet = NULL; return; }
    int widest = 0;
    for (int i = 0; i < g_nmi; i++) {
        XGlyphInfo e; XftTextExtentsUtf8(dpy, g_font_small, (const FcChar8 *)g_mitems[i].label, strlen(g_mitems[i].label), &e);
        if ((int)e.width + 40 > widest) widest = e.width + 40;
    }
    g_menu_w = widest + 8; g_menu_h = g_nmi * 22;
    int x = mx, y = my;
    if (x + g_menu_w > work_r) x = work_r - g_menu_w;
    if (y + g_menu_h > work_b) y = work_b - g_menu_h;
    g_menu_x = x; g_menu_y = y;
    g_menu_win = make_top_window(0);
    XMapRaised(dpy, g_menu_win);
    XGrabPointer(dpy, g_menu_win, False, ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
                 GrabModeAsync, GrabModeAsync, None, None, CurrentTime);
    menu_draw();
    XFlush(dpy);
}
static void menu_click(int mx, int my)
{
    Pet *p = g_menu_pet;
    int idx = my / 22;
    /* coords are root coords; convert via stored pos: recompute from window attrs */
    XWindowAttributes at; int wx = 0, wy = 0;
    if (g_menu_win && XGetWindowAttributes(dpy, g_menu_win, &at)) { wx = at.x; wy = at.y; }
    idx = (my - wy) / 22;
    int id = 0, valid = idx >= 0 && idx < g_nmi && !g_mitems[idx].sep && !g_mitems[idx].grey;
    if (valid) id = g_mitems[idx].id;
    (void)mx;
    menu_close();
    if (id) handle_cmd(p, id);
}

/* ------------------------------------------------------------------ commands */
static void handle_cmd(Pet *p, int cmd)
{
    if (cmd >= IDM_BRING && cmd < IDM_BRING + WHO_COUNT) { spawn(cmd - IDM_BRING, p); return; }
    if (cmd >= IDM_SET && cmd < IDM_SET + 50) {
        int g = (cmd - IDM_SET) / 10, o = (cmd - IDM_SET) % 10;
        if (g < 5 && o < 5 && SET_OPT[g][o]) { g_set_sel[g] = o; settings_apply(); settings_save(); }
        return;
    }
    switch (cmd) {
    case IDM_TINY: case IDM_MEDIUM: case IDM_BIG:
        g_size = cmd == IDM_TINY ? SIZE_TINY : cmd == IDM_MEDIUM ? SIZE_MEDIUM : SIZE_BIG;
        for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive) { rescale(&g_pets[i]); g_pets[i].b_life = 1; }
        return;
    case IDM_BYE_ALL:
        for (int i = 0; i < WHO_COUNT; i++) begin_bye(&g_pets[i]);
        return;
    }
    if (!p || !p->alive) return;
    switch (cmd) {
    case IDM_SAY: say(p, pick(CHARS[p->who].idle), 85); break;
    case IDM_WAVE: if (on_ground(p)) set_state(p, ST_WAVE, 60); break;
    case IDM_SIT: if (on_ground(p)) { p->sit_sleep = 0; set_state(p, ST_SIT, rnd(500, 900)); } break;
    case IDM_FOLLOW: if (on_ground(p)) { p->walk_follow = 1; p->walk_to = -1; set_state(p, ST_WALK, 400); } break;
    case IDM_JUMP:
        if (on_ground(p) && !try_jump(p)) { p->flight = FLIGHT_TARGET; p->tgt_kind = TGT_FLOOR; p->jvx = 0; p->jvy = -19 * sqrt(p->s); set_state(p, ST_CROUCH, 6); }
        break;
    case IDM_HANG:
        if (on_ground(p) && !try_hang(p)) say(p, L"nothing to hang from", 60);
        break;
    case IDM_EDGE:
        if (on_ground(p) && !(p->plat && try_edge(p))) say(p, L"i need a window to sit on", 60);
        break;
    case IDM_HEAD:
        p->set = p->set == SET_CLOCK ? SET_TEEN : SET_CLOCK;
        rescale(p);
        say(p, p->set == SET_TEEN ? L"wh,at h,appened to m,y h,ead" : L"o,h th,ere it is", 60);
        break;
    case IDM_BYE_ONE: begin_bye(p); break;
    }
}

/* ------------------------------------------------------------------ tray (StatusNotifierItem) */
#ifdef HAVE_DBUS
#include <dbus/dbus.h>
static DBusConnection *sni_conn;
static char sni_name[80];
static int sni_registered, sni_tried;
static unsigned sni_next_try_tick;

static void mkdir_p(const char *path)
{
    char tmp[512]; snprintf(tmp, sizeof(tmp), "%s", path);
    for (char *p = tmp + 1; *p; p++) if (*p == '/') { *p = 0; mkdir(tmp, 0755); *p = '/'; }
    mkdir(tmp, 0755);
}
static void install_icon_file(void)
{
    const char *base = getenv("XDG_DATA_HOME");
    char dir[512], path[640];
    if (!base || !*base) { const char *h = getenv("HOME"); if (!h) return; snprintf(dir, sizeof(dir), "%s/.local/share", h); }
    else snprintf(dir, sizeof(dir), "%s", base);
    strncat(dir, "/icons/hicolor/48x48/apps", sizeof(dir) - strlen(dir) - 1);
    mkdir_p(dir);
    snprintf(path, sizeof(path), "%s/clockwise-pet.png", dir);
    FILE *f = fopen(path, "wb");
    if (f) { fwrite(clockwise_icon_png, 1, clockwise_icon_png_len, f); fclose(f); }
}
static void sni_variant_str(DBusMessageIter *it, const char *v)
{
    DBusMessageIter sub;
    dbus_message_iter_open_container(it, DBUS_TYPE_VARIANT, "s", &sub);
    dbus_message_iter_append_basic(&sub, DBUS_TYPE_STRING, &v);
    dbus_message_iter_close_container(it, &sub);
}
static void sni_variant_uint(DBusMessageIter *it, uint32_t v)
{
    DBusMessageIter sub;
    dbus_message_iter_open_container(it, DBUS_TYPE_VARIANT, "u", &sub);
    dbus_message_iter_append_basic(&sub, DBUS_TYPE_UINT32, &v);
    dbus_message_iter_close_container(it, &sub);
}
static void sni_variant_tooltip(DBusMessageIter *it)
{
    DBusMessageIter sub, st, arr;
    dbus_message_iter_open_container(it, DBUS_TYPE_VARIANT, "(sa(iiay)ss)", &sub);
    dbus_message_iter_open_container(&sub, DBUS_TYPE_STRUCT, NULL, &st);
    const char *icon = "clockwise-pet";
    dbus_message_iter_append_basic(&st, DBUS_TYPE_STRING, &icon);
    dbus_message_iter_open_container(&st, DBUS_TYPE_ARRAY, "(iiay)", &arr);
    dbus_message_iter_close_container(&st, &arr);
    const char *title = "Clockwise & family";
    const char *desc = "Desktop pets - left-click: wave, right-click: menu";
    dbus_message_iter_append_basic(&st, DBUS_TYPE_STRING, &title);
    dbus_message_iter_append_basic(&st, DBUS_TYPE_STRING, &desc);
    dbus_message_iter_close_container(&sub, &st);
    dbus_message_iter_close_container(it, &sub);
}
static int sni_append_prop(DBusMessageIter *it, const char *prop)
{
    if (!strcmp(prop, "Id")) { static char idb[64]; snprintf(idb, sizeof(idb), "clockwise-%ld", (long)getpid()); sni_variant_str(it, idb); }
    else if (!strcmp(prop, "Title")) sni_variant_str(it, "Clockwise & family");
    else if (!strcmp(prop, "Status")) sni_variant_str(it, "Active");
    else if (!strcmp(prop, "Category")) sni_variant_str(it, "ApplicationStatus");
    else if (!strcmp(prop, "IconName")) sni_variant_str(it, "clockwise-pet");
    else if (!strcmp(prop, "AttentionIconName")) sni_variant_str(it, "clockwise-pet");
    else if (!strcmp(prop, "ToolTip")) sni_variant_tooltip(it);
    else if (!strcmp(prop, "WindowId")) {
        uint32_t wid = 0;
        for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive && g_pets[i].wnd) { wid = (uint32_t)g_pets[i].wnd; break; }
        sni_variant_uint(it, wid);
    }
    else if (!strcmp(prop, "ItemIsMenu")) { DBusMessageIter sub; dbus_message_iter_open_container(it, DBUS_TYPE_VARIANT, "b", &sub); dbus_bool_t b = FALSE; dbus_message_iter_append_basic(&sub, DBUS_TYPE_BOOLEAN, &b); dbus_message_iter_close_container(it, &sub); }
    else if (!strcmp(prop, "IconPixmap") || !strcmp(prop, "AttentionIconPixmap")) { DBusMessageIter sub, arr; dbus_message_iter_open_container(it, DBUS_TYPE_VARIANT, "a(iiay)", &sub); dbus_message_iter_open_container(&sub, DBUS_TYPE_ARRAY, "(iiay)", &arr); dbus_message_iter_close_container(&sub, &arr); dbus_message_iter_close_container(it, &sub); }
    else if (!strcmp(prop, "Menu")) { const char *o = "/"; DBusMessageIter sub; dbus_message_iter_open_container(it, DBUS_TYPE_VARIANT, "o", &sub); dbus_message_iter_append_basic(&sub, DBUS_TYPE_OBJECT_PATH, &o); dbus_message_iter_close_container(it, &sub); }
    else return 0;
    return 1;
}
static void sni_activate(int x, int y)
{
    (void)x; (void)y;
    for (int i = 0; i < WHO_COUNT; i++)
        if (g_pets[i].alive && on_ground(&g_pets[i])) set_state(&g_pets[i], ST_WAVE, 54);
}
static void sni_context(int x, int y)
{
    int mx = x, my = y;
    if (!mx && !my) pointer_pos(&mx, &my);
    show_menu(NULL, mx, my);
}
static void sni_dispatch(DBusMessage *msg)
{
    const char *path = dbus_message_get_path(msg);
    const char *iface = dbus_message_get_interface(msg);
    const char *member = dbus_message_get_member(msg);
    if (!path || !member) return;
    if (!strcmp(path, "/Windows")) {
        if (!strcmp(member, "Update") && dbus_message_get_type(msg) == DBUS_MESSAGE_TYPE_METHOD_CALL) {
            const char *txt = NULL;
            if (dbus_message_get_args(msg, NULL, DBUS_TYPE_STRING, &txt, DBUS_TYPE_INVALID) && txt) kw_update(txt);
        }
        return;
    }
    if (strcmp(path, "/StatusNotifierItem")) return;
    int type = dbus_message_get_type(msg);
    /* method calls: Properties.Get/GetAll, and Activate/ContextMenu (some hosts call these) */
    if (type == DBUS_MESSAGE_TYPE_METHOD_CALL) {
        DBusMessageIter it;
        if (iface && !strcmp(iface, "org.freedesktop.DBus.Properties") && !strcmp(member, "Get")) {
            const char *piface = NULL, *prop = NULL;
            if (dbus_message_iter_init(msg, &it)) {
                if (dbus_message_iter_get_arg_type(&it) == DBUS_TYPE_STRING) { dbus_message_iter_get_basic(&it, &piface); dbus_message_iter_next(&it); }
                if (dbus_message_iter_get_arg_type(&it) == DBUS_TYPE_STRING) dbus_message_iter_get_basic(&it, &prop);
            }
            DBusMessage *rep = dbus_message_new_method_return(msg);
            if (rep && prop) {
                DBusMessageIter rit; dbus_message_iter_init_append(rep, &rit);
                sni_append_prop(&rit, prop);
                dbus_connection_send(sni_conn, rep, NULL); dbus_message_unref(rep);
                return;
            }
            if (rep) { dbus_connection_send(sni_conn, rep, NULL); dbus_message_unref(rep); }
            return;
        }
        if (iface && !strcmp(iface, "org.freedesktop.DBus.Properties") && !strcmp(member, "GetAll")) {
            DBusMessage *rep = dbus_message_new_method_return(msg);
            if (rep) {
                DBusMessageIter rit; dbus_message_iter_init_append(rep, &rit);
                DBusMessageIter arr;
                dbus_message_iter_open_container(&rit, DBUS_TYPE_ARRAY, "{sv}", &arr);
                static const char *props[] = { "Id", "Title", "Status", "Category", "IconName", "ToolTip", "WindowId", "ItemIsMenu" };
                for (size_t i = 0; i < sizeof(props) / sizeof(props[0]); i++) {
                    DBusMessageIter entry;
                    dbus_message_iter_open_container(&arr, DBUS_TYPE_DICT_ENTRY, NULL, &entry);
                    const char *pn = props[i];
                    dbus_message_iter_append_basic(&entry, DBUS_TYPE_STRING, &pn);
                    sni_append_prop(&entry, pn);
                    dbus_message_iter_close_container(&arr, &entry);
                }
                dbus_message_iter_close_container(&rit, &arr);
                dbus_connection_send(sni_conn, rep, NULL); dbus_message_unref(rep);
            }
            return;
        }
        if (iface && !strcmp(iface, "org.kde.StatusNotifierItem") &&
            (!strcmp(member, "Activate") || !strcmp(member, "ContextMenu") || !strcmp(member, "SecondaryActivate"))) {
            int x = 0, y = 0; DBusMessageIter ait;
            if (dbus_message_iter_init(msg, &ait) && dbus_message_iter_get_arg_type(&ait) == DBUS_TYPE_INT32) {
                dbus_message_iter_get_basic(&ait, &x);
                dbus_message_iter_next(&ait);
                if (dbus_message_iter_get_arg_type(&ait) == DBUS_TYPE_INT32) dbus_message_iter_get_basic(&ait, &y);
            }
            if (!strcmp(member, "ContextMenu")) sni_context(x, y); else sni_activate(x, y);
            DBusMessage *rep = dbus_message_new_method_return(msg);
            if (rep) { dbus_connection_send(sni_conn, rep, NULL); dbus_message_unref(rep); }
            return;
        }
        DBusMessage *rep = dbus_message_new_method_return(msg);
        if (rep) { dbus_connection_send(sni_conn, rep, NULL); dbus_message_unref(rep); }
        return;
    }
    /* signals with the same names (other hosts emit these on our behalf) */
    if (type == DBUS_MESSAGE_TYPE_SIGNAL && iface && !strcmp(iface, "org.kde.StatusNotifierItem")) {
        int x = 0, y = 0; DBusMessageIter ait;
        if (dbus_message_iter_init(msg, &ait) && dbus_message_iter_get_arg_type(&ait) == DBUS_TYPE_INT32) {
            dbus_message_iter_get_basic(&ait, &x);
            dbus_message_iter_next(&ait);
            if (dbus_message_iter_get_arg_type(&ait) == DBUS_TYPE_INT32) dbus_message_iter_get_basic(&ait, &y);
        }
        if (!strcmp(member, "ContextMenu")) sni_context(x, y);
        else if (!strcmp(member, "Activate") || !strcmp(member, "SecondaryActivate")) sni_activate(x, y);
    }
}
static void sni_try_register(void)
{
    if (!sni_conn || sni_registered) return;
    DBusMessage *m = dbus_message_new_method_call("org.kde.StatusNotifierWatcher", "/StatusNotifierWatcher",
                                                  "org.kde.StatusNotifierWatcher", "RegisterStatusNotifierItem");
    if (!m) return;
    DBusMessageIter it; dbus_message_iter_init_append(m, &it);
    const char *s = sni_name;
    dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &s);
    dbus_uint32_t serial = 0;
    if (dbus_connection_send(sni_conn, m, &serial)) sni_registered = 1;
    dbus_message_unref(m);
    sni_next_try_tick = g_tick + 300; /* retry ~10s until watcher appears */
}

static const char KW_JS[] =
"var SELF = %ld;\n"
"var seen = {};\n"
"var lastText = '';\n"
"function listAll() {\n"
"  try { if (workspace.windowList) return workspace.windowList(); } catch (e) {}\n"
"  try { if (workspace.clientList) return workspace.clientList(); } catch (e) {}\n"
"  return [];\n"
"}\n"
"function idOf(w) { try { if (w.internalId !== undefined) return String(w.internalId); } catch (e) {} try { return String(w.windowId); } catch (e) {} return ''; }\n"
"function onDesk(w) {\n"
"  try { if (w.onAllDesktops) return true; } catch (e) {}\n"
"  try { var d = w.desktops; if (d !== undefined && d !== null && d.length !== undefined) { if (d.length === 0) return true; for (var i = 0; i < d.length; i++) if (d[i] === workspace.currentDesktop) return true; return false; } } catch (e) {}\n"
"  try { if (w.desktop !== undefined) return w.desktop === -1 || w.desktop === workspace.currentDesktop; } catch (e) {}\n"
"  return true;\n"
"}\n"
"function good(w) {\n"
"  try { if (!w.normalWindow) return false; if (w.minimized) return false; if (w.pid === SELF) return false; if (w.hidden) return false; } catch (e) { return false; }\n"
"  return onDesk(w);\n"
"}\n"
"var lastActive = '';\n"
"function send() {\n"
"  var all = listAll(), ord = [];\n"
"  try { var so = workspace.stackingOrder; if (so && so.length) ord = so; } catch (e) {}\n"
"  if (!ord.length) ord = all;\n"
"  var vw = 0, vh = 0;\n"
"  try { var vs = workspace.virtualScreenSize; vw = vs.width; vh = vs.height; } catch (e) {}\n"
"  if (!vw) { try { vw = workspace.displayWidth; vh = workspace.displayHeight; } catch (e) {} }\n"
"  try { var aw = workspace.activeWindow || workspace.activeClient; if (aw && aw.normalWindow) lastActive = idOf(aw); } catch (e) {}\n"
"  var t = 'S\\t' + vw + '\\t' + vh + '\\nA\\t' + lastActive + '\\n';\n"
"  for (var i = 0; i < ord.length; i++) {\n"
"    var w = ord[i]; if (!good(w)) continue;\n"
"    var g = w.frameGeometry; if (!g) continue;\n"
"    t += idOf(w) + '\\t' + Math.round(g.x) + '\\t' + Math.round(g.y) + '\\t' + Math.round(g.width) + '\\t' + Math.round(g.height) + '\\n';\n"
"  }\n"
"  if (t === lastText) return; lastText = t;\n"
"  callDBus('org.clockwise.Pets', '/Windows', 'org.clockwise.Pets', 'Update', t);\n"
"}\n"
"function hook(w) {\n"
"  var id = idOf(w); if (seen[id]) return; seen[id] = true;\n"
"  var sigs = ['frameGeometryChanged', 'minimizedChanged', 'desktopsChanged', 'desktopChanged', 'windowShown', 'windowHidden'];\n"
"  for (var i = 0; i < sigs.length; i++) { try { if (w[sigs[i]]) w[sigs[i]].connect(send); } catch (e) {} }\n"
"}\n"
"function added(w) { hook(w); send(); }\n"
"function hookAll() { var all = listAll(); for (var i = 0; i < all.length; i++) hook(all[i]); }\n"
"var ws = ['windowAdded', 'clientAdded'];\n"
"for (var a = 0; a < ws.length; a++) { try { if (workspace[ws[a]]) workspace[ws[a]].connect(added); } catch (e) {} }\n"
"var wr = ['windowRemoved', 'clientRemoved', 'windowActivated', 'clientActivated', 'stackingOrderChanged', 'currentDesktopChanged', 'virtualScreenSizeChanged'];\n"
"for (var b = 0; b < wr.length; b++) { try { if (workspace[wr[b]]) workspace[wr[b]].connect(send); } catch (e) {} }\n"
"hookAll(); send();\n";

static int kw_script_path(char *path, size_t n)
{
    const char *rt = getenv("XDG_RUNTIME_DIR");
    snprintf(path, n, "%s/clockwise-kwin-%ld.js", (rt && *rt) ? rt : "/tmp", (long)getuid());
    FILE *f = fopen(path, "w"); if (!f) return 0;
    fprintf(f, KW_JS, (long)getpid());
    fclose(f); return 1;
}
static DBusMessage *kw_call(const char *path, const char *iface, const char *member, const char *sarg1, const char *sarg2)
{
    DBusMessage *m = dbus_message_new_method_call("org.kde.KWin", path, iface, member);
    if (!m) return NULL;
    if (sarg1) dbus_message_append_args(m, DBUS_TYPE_STRING, &sarg1, DBUS_TYPE_INVALID);
    if (sarg2) dbus_message_append_args(m, DBUS_TYPE_STRING, &sarg2, DBUS_TYPE_INVALID);
    DBusError e; dbus_error_init(&e);
    DBusMessage *r = dbus_connection_send_with_reply_and_block(sni_conn, m, 1500, &e);
    dbus_message_unref(m);
    if (dbus_error_is_set(&e)) dbus_error_free(&e);
    return r;
}
static void kw_unload(void) { if (sni_conn) { DBusMessage *r = kw_call("/Scripting", "org.kde.kwin.Scripting", "unloadScript", "clockwise-windows", NULL); if (r) dbus_message_unref(r); } }
static void kw_bridge_start(void)
{
    DBusError e; dbus_error_init(&e);
    int rc = dbus_bus_request_name(sni_conn, "org.clockwise.Pets", DBUS_NAME_FLAG_DO_NOT_QUEUE, &e);
    if (dbus_error_is_set(&e)) dbus_error_free(&e);
    if (rc != DBUS_REQUEST_NAME_REPLY_PRIMARY_OWNER) return;          /* another Clockwise already owns it */
    const char *env = getenv("CLOCKWISE_KWIN"), *dsk = getenv("XDG_CURRENT_DESKTOP");
    int want = getenv("WAYLAND_DISPLAY") && dsk && strstr(dsk, "KDE");
    if (env) want = atoi(env);
    if (!want) return;
    char path[512]; if (!kw_script_path(path, sizeof path)) return;
    kw_unload();
    DBusMessage *r = kw_call("/Scripting", "org.kde.kwin.Scripting", "loadScript", path, "clockwise-windows");
    int id = -1;
    if (r) { dbus_message_get_args(r, NULL, DBUS_TYPE_INT32, &id, DBUS_TYPE_INVALID); dbus_message_unref(r); }
    if (id < 0) { fprintf(stderr, "Clockwise: could not load the KWin window script (is this KDE Plasma?)\n"); return; }
    char op[64]; DBusMessage *rr = NULL;
    snprintf(op, sizeof op, "/Scripting/Script%d", id);
    rr = kw_call(op, "org.kde.kwin.Script", "run", NULL, NULL);
    if (!rr || dbus_message_get_type(rr) == DBUS_MESSAGE_TYPE_ERROR) {
        if (rr) dbus_message_unref(rr);
        snprintf(op, sizeof op, "/%d", id);
        rr = kw_call(op, "org.kde.kwin.Script", "run", NULL, NULL);
    }
    if (!rr || dbus_message_get_type(rr) == DBUS_MESSAGE_TYPE_ERROR) {
        if (rr) dbus_message_unref(rr);
        rr = kw_call("/Scripting", "org.kde.kwin.Scripting", "start", NULL, NULL);
    }
    if (rr) dbus_message_unref(rr);
    unlink(path);
}
static void sni_init(void)
{
    DBusError err; dbus_error_init(&err);
    sni_conn = dbus_bus_get(DBUS_BUS_SESSION, &err);
    if (!sni_conn) { dbus_error_free(&err); return; }
    kw_bridge_start();
    snprintf(sni_name, sizeof(sni_name), "org.kde.StatusNotifierItem-%ld-1", (long)getpid());
    int rc = dbus_bus_request_name(sni_conn, sni_name, DBUS_NAME_FLAG_DO_NOT_QUEUE, &err);
    if (rc != DBUS_REQUEST_NAME_REPLY_PRIMARY_OWNER) { if (dbus_error_is_set(&err)) dbus_error_free(&err); return; }
    install_icon_file();
    sni_tried = 1;
    dbus_connection_set_exit_on_disconnect(sni_conn, FALSE);
    sni_try_register();
}
static void sni_poll(void)
{
    if (!sni_conn) return;
    if (!sni_registered && g_tick >= sni_next_try_tick) sni_try_register();
    dbus_connection_read_write(sni_conn, 0);
    DBusMessage *m;
    while ((m = dbus_connection_pop_message(sni_conn))) { sni_dispatch(m); dbus_message_unref(m); }
}
#else
static void sni_init(void) {}
static void sni_poll(void) {}
static void kw_unload(void) {}
#endif

/* ------------------------------------------------------------------ events */
static void handle_event(XEvent *ev)
{
    if (g_menu_win && ev->xany.window == g_menu_win) {
        if (ev->type == MotionNotify) {
            XWindowAttributes at; int wy = 0;
            if (XGetWindowAttributes(dpy, g_menu_win, &at)) wy = at.y;
            int idx = (ev->xmotion.y_root - wy) / 22;
            int nhi = (idx >= 0 && idx < g_nmi && !g_mitems[idx].sep && !g_mitems[idx].grey) ? idx : -1;
            if (nhi != g_menu_hi) { g_menu_hi = nhi; menu_draw(); }
        } else if (ev->type == ButtonPress) {
            if (ev->xbutton.button == 1) menu_click(ev->xbutton.x_root, ev->xbutton.y_root);
            else menu_close();
        }
        return;
    }
    Pet *p = pet_by_win(ev->xany.window);
    if (g_debug && (ev->type == ButtonPress || ev->type == ButtonRelease))
        fprintf(stderr, "[t%u] evt type=%d btn=%d win=0x%lx pet=%p root=%d,%d\n", g_tick, ev->type,
                ev->type == ButtonPress ? ev->xbutton.button : ev->xbutton.button,
                (unsigned long)ev->xany.window, (void *)p,
                ev->type == ButtonPress ? ev->xbutton.x_root : ev->xbutton.x_root,
                ev->type == ButtonPress ? ev->xbutton.y_root : ev->xbutton.y_root);
    if (!p) return;
    switch (ev->type) {
    case Expose:
        p->pv_valid = 0; present(p);
        break;
    case ButtonPress:
        if (ev->xbutton.button == 3) { if (p->st != ST_BYE) show_menu(p, ev->xbutton.x_root, ev->xbutton.y_root); break; }
        if (ev->xbutton.button != 1 || p->st == ST_BYE) break;
        p->pressed = 1;
        p->down_x = ev->xbutton.x_root; p->down_y = ev->xbutton.y_root;
        XGrabPointer(dpy, p->wnd, False, ButtonMotionMask | ButtonReleaseMask, GrabModeAsync, GrabModeAsync, None, cur_hand, CurrentTime);
        if (p->rb_on && (p->st == ST_FALL || p->st == ST_RAGDOLL || p->st == ST_WHANG || p->st == ST_EDGE)) {     /* catching him in the air: grab on press, no 6px wait */
            begin_drag(p);
            XDefineCursor(dpy, p->wnd, cur_sizeall);
        }
        break;
    case MotionNotify:
        if (p->pressed && !p->dragging) {
            if (abs(ev->xmotion.x_root - p->down_x) + abs(ev->xmotion.y_root - p->down_y) > 6) {
                begin_drag(p);
                XDefineCursor(dpy, p->wnd, cur_sizeall);
            }
        } else if (!p->pressed) rub(p, ev->xmotion.x_root, ev->xmotion.y_root);
        break;
    case ButtonRelease:
        if (ev->xbutton.button != 1) break;
        if (p->dragging) end_drag(p);
        else if (p->pressed) poke(p);
        p->pressed = 0;
        XUngrabPointer(dpy, CurrentTime);
        XDefineCursor(dpy, p->wnd, cur_hand);
        break;
    }
}

static long long now_ns(void)
{
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000000000LL + ts.tv_nsec;
}
#ifdef CLOCKWISE_TESTHOOK
/* scripted swing-throw for automated tests (test builds only): at frame 90 grab the first pet by the
   head, swing the fake cursor in a circle, release at CLOCKWISE_TEST_THROW_TICK (default frame 200) */
static void test_hook(void)
{
    const char *drop = getenv("CLOCKWISE_TEST_DROP");
    if (drop && g_frame == 60 && g_pets[0].alive) {            /* teleport above a window and let him fall */
        int dx = 0, dy = 0; sscanf(drop, "%d,%d", &dx, &dy);
        Pet *q = &g_pets[0]; q->px = dx; q->py = dy; q->plat = 0; q->rb_on = 0; q->vx = q->vy = 0;
        q->flight = FLIGHT_ANY; q->tgt_kind = TGT_NONE; set_state(q, ST_FALL, 0);
    }
    if (getenv("CLOCKWISE_TEST_SIT") && g_frame == 70 && g_pets[0].alive) { g_pets[0].sit_sleep = 0; set_state(&g_pets[0], ST_SIT, 400); }
    if (getenv("CLOCKWISE_TEST_SAY") && g_frame == 80 && g_pets[0].alive) say(&g_pets[0], L"hehe \x2665 \x1F600 \x00bf\x00e9 \x2605", 400);
    if (getenv("CLOCKWISE_TEST_MENU") && g_frame == 80 && g_pets[0].alive) show_menu(&g_pets[0], 500, 300);
    if (getenv("CLOCKWISE_TEST_CATCH") && g_frame == 100 && g_pets[0].alive) {
        Pet *q = &g_pets[0]; RBody *tb = &q->rb[0];
        g_fake_x = (int)tb->x + 5; g_fake_y = (int)tb->y; g_fake_ptr = 1;
        q->pressed = 1; q->down_x = g_fake_x; q->down_y = g_fake_y;
        fprintf(stderr, "CATCH press at f100 st=%d limbs=%d\n", q->st, q->limbs);
        if (q->rb_on && (q->st == ST_FALL || q->st == ST_RAGDOLL)) begin_drag(q);
        fprintf(stderr, "CATCH after press st=%d dragging=%d pinbody=%d\n", q->st, q->dragging, q->pin.body);
    }
    if (getenv("CLOCKWISE_TEST_RAG") && g_frame == (getenv("CLOCKWISE_TEST_RAG_FRAME") ? atol(getenv("CLOCKWISE_TEST_RAG_FRAME")) : 70) && g_pets[0].alive) {      /* thrown (ragdoll) from above a window */
        int dx = 0, dy = 0; sscanf(getenv("CLOCKWISE_TEST_RAG"), "%d,%d", &dx, &dy);
        Pet *q = &g_pets[0]; q->plat = 0; q->vx = 0; q->vy = 0;
        double rvx = 150, rvy = -300, rw = 3.0; if (getenv("CLOCKWISE_TEST_RAGV")) sscanf(getenv("CLOCKWISE_TEST_RAGV"), "%lf,%lf,%lf", &rvx, &rvy, &rw);
        rb_begin_body(q, F_FALL0, dx, dy, 0, rvx, rvy, rw);
        q->flight = FLIGHT_ANY; q->tgt_kind = TGT_NONE; rb_sync_pet(q);
        choose_throw_target(q); set_state(q, ST_RAGDOLL, 0); limbs_begin(q);
    }
    if (getenv("CLOCKWISE_TEST_ONWIN") && g_frame == (unsigned)atoi(getenv("CLOCKWISE_TEST_ONWIN")) && g_nplats > 0 && g_pets[0].alive) {   /* stand on the first window */
        Pet *q = &g_pets[0]; Plat *pl = &g_plats[0];
        q->px = (pl->x0 + pl->x1) / 2.0; q->py = pl->y; q->vx = q->vy = 0; q->rb_on = 0; q->nrb = 0;
        attach_plat(q, pl->win); set_state(q, ST_STAND, 400);
    }
    if (getenv("CLOCKWISE_TEST_JUMP") && g_pets[0].alive && g_frame >= (unsigned)atoi(getenv("CLOCKWISE_TEST_JUMP")) && g_frame % 150 == 0 && on_ground(&g_pets[0])) fprintf(stderr, "[test] try_jump -> %d\n", try_jump(&g_pets[0]));
    if (getenv("CLOCKWISE_TEST_HANG") && g_frame == (unsigned)atoi(getenv("CLOCKWISE_TEST_HANG")) && g_pets[0].alive) fprintf(stderr, "[test] try_hang -> %d\n", try_hang(&g_pets[0]));
    if (getenv("CLOCKWISE_TEST_EDGE") && g_frame == (unsigned)atoi(getenv("CLOCKWISE_TEST_EDGE")) && g_pets[0].alive) fprintf(stderr, "[test] try_edge -> %d\n", try_edge(&g_pets[0]));
    if (getenv("CLOCKWISE_TEST_HIT")) {                    /* a second pet; later pet 0 is flung at it */
        int hf = atoi(getenv("CLOCKWISE_TEST_HIT"));
        if (g_frame == 20) spawn(WHO_CCW, &g_pets[0]);
        if (g_frame == 110 && g_pets[1].alive) { g_pets[0].px = 700; g_pets[1].px = 1000; g_pets[0].walk_to = g_pets[1].walk_to = -1; }
        if (g_frame == hf && g_pets[0].alive && g_pets[1].alive) {
            Pet *q = &g_pets[0]; double dir = g_pets[1].px > q->px ? 1 : -1;
            q->plat = 0; rb_begin_body(q, F_FALL0, q->px, q->py - 60, 0, dir * 1300, -120, 3.0);
            q->flight = FLIGHT_ANY; q->tgt_kind = TGT_NONE; rb_sync_pet(q);
            choose_throw_target(q); set_state(q, ST_RAGDOLL, 0); limbs_begin(q);
        }
        if (g_frame > hf && g_frame % 6 == 0 && g_debug) fprintf(stderr, "HIT f%u pet1 st=%d rb_on=%d x=%.0f  pet0 st=%d x=%.0f\n", g_frame, g_pets[1].st, g_pets[1].rb_on, g_pets[1].px, g_pets[0].st, g_pets[0].px);
    }
    if (!getenv("CLOCKWISE_TEST_THROW")) return;
    static long throw_at = -1; static double cx0, cy0;
    if (throw_at < 0) { const char *e = getenv("CLOCKWISE_TEST_THROW_TICK"); throw_at = e ? atol(e) : 200; }
    Pet *tp = &g_pets[0];
    if (!tp->alive) return;
    if (g_frame == 90) {
        double hx, hy; head_center(tp, &hx, &hy); cx0 = hx; cy0 = hy;
        { const char *go = getenv("CLOCKWISE_TEST_GRABOFF"); int gx = 0, gy = 0; if (go) sscanf(go, "%d,%d", &gx, &gy); hx += gx; hy += gy; cx0 = hx; cy0 = hy; }
        g_fake_x = (int)hx; g_fake_y = (int)hy; g_fake_ptr = 1;
        tp->pressed = 1; tp->down_x = g_fake_x; tp->down_y = g_fake_y;
        begin_drag(tp);
    } else if (tp->dragging && g_frame > 95 && (long)g_frame < throw_at) {
        if (getenv("CLOCKWISE_TEST_HOLD")) {                   /* hold still, with a 1px hand tremor */
            double lift = (g_frame - 95) * 6.0; if (lift > 400) lift = 400;
            int tr = getenv("CLOCKWISE_TEST_STILL") ? 0 : 1;
            g_fake_x = (int)cx0 + tr * ((int)((g_frame * 7) % 4) / 2 - 1); g_fake_y = (int)(cy0 - lift) + tr * ((int)((g_frame * 5) % 4) / 2 - 1);
            return;
        }
        if (getenv("CLOCKWISE_TEST_WALL")) {                   /* flick straight at the nearer wall */
            double dir = cx0 > scr_w / 2 ? -1 : 1;
            g_fake_x = (int)(cx0 + dir * 30.0 * (g_frame - 95)); g_fake_y = (int)(cy0 - 9.0 * (g_frame - 95));
            return;
        }
        if (getenv("CLOCKWISE_TEST_PULL")) {                    /* drag him backwards along the ground by what he's held by */
            double k = (g_frame - 100) * 5.0; if (k < 0) k = 0; if (k > 260) k = 260;
            g_fake_x = (int)(cx0 - tp->facing * k); g_fake_y = (int)cy0;
            if (g_debug && g_frame % 8 == 0 && tp->limbs) {
                RBody *tb = &tp->rb[tp->bidx[L_TORSO]];
                fprintf(stderr, "PULL f%u facing=%d cursor=%d torso_dx_fwd=%.0f torso_dy=%.0f phi=%.2f\n", g_frame, tp->facing, g_fake_x, (tb->x - g_fake_x) * tp->facing, tb->y - g_fake_y, tb->phi);
            }
            return;
        }
        if (getenv("CLOCKWISE_TEST_CENTER")) {                  /* carry him to mid-screen, then circle there */
            double mx = 960, my = 500; sscanf(getenv("CLOCKWISE_TEST_CENTER"), "%lf,%lf", &mx, &my);
            double k = (g_frame - 95) / 50.0; if (k > 1) k = 1;
            double bx = cx0 + (mx - cx0) * k, by = cy0 + (my - cy0) * k;
            if (g_frame < 145) { g_fake_x = (int)bx; g_fake_y = (int)by; return; }
            double rate = getenv("CLOCKWISE_TEST_RATE") ? atof(getenv("CLOCKWISE_TEST_RATE")) : 0.075;
            double a2 = (g_frame - 145) * rate;
            g_fake_x = (int)(mx + 150 * cos(a2)); g_fake_y = (int)(my + 150 * sin(a2)); return;
        }
        double a = (g_frame - 95) * (getenv("CLOCKWISE_TEST_RATE") ? atof(getenv("CLOCKWISE_TEST_RATE")) : 0.075), R = 150;
        g_fake_x = (int)(cx0 + R * cos(a)); g_fake_y = (int)(cy0 + R * sin(a));
    } else if (tp->dragging && (long)g_frame >= throw_at) { end_drag(tp); tp->pressed = 0; }
}
#endif

/* ------------------------------------------------------------------ main */
static int x_error_handler(Display *disp, XErrorEvent *ev)
{
    (void)disp;
    if (g_debug)
        fprintf(stderr, "X error ignored: request=%d error=%d resource=0x%lx\n",
                ev->request_code, ev->error_code, (unsigned long)ev->resourceid);
    return 0;   /* e.g. BadWindow when another app closes a window mid-scan */
}
static void get_workarea(void)
{
    work_l = 0; work_t = 0; work_r = scr_w; work_b = scr_h;
    Atom actual; int fmt; unsigned long n, left; unsigned long *v = NULL;
    if (XGetWindowProperty(dpy, root_win, a_workarea, 0, 4, False, XA_CARDINAL, &actual, &fmt, &n, &left, (unsigned char **)&v) == Success && n >= 4 && v) {
        if ((int)v[2] > 10 && (int)v[3] > 10) { work_l = v[0]; work_t = v[1]; work_r = v[0] + v[2]; work_b = v[1] + v[3]; }
        XFree(v);
    }
}

int main(int argc, char **argv)
{
    g_debug = getenv("CLOCKWISE_DEBUG") != NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "tiny")) g_size = SIZE_TINY;
        else if (!strcmp(argv[i], "medium")) g_size = SIZE_MEDIUM;
        else if (!strcmp(argv[i], "big")) g_size = SIZE_BIG;
        else if (!strncmp(argv[i], "--scale=", 8)) { double v = atof(argv[i] + 8); if (v > 0.2 && v < 4) g_size = v; }
        else if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) {
            printf("usage: %s [tiny|medium|big] [--scale=F]\n", argv[0]); return 0;
        }
    }
    dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr, "Clockwise: cannot open DISPLAY (DISPLAY is unset? this is an X11 app; under Wayland it needs XWayland)\n"); return 1; }
    XSetErrorHandler(x_error_handler);
    { int e1, e2; g_has_shape = XShapeQueryExtension(dpy, &e1, &e2); }
    int scr = DefaultScreen(dpy);
    root_win = RootWindow(dpy, scr);
    scr_w = DisplayWidth(dpy, scr); scr_h = DisplayHeight(dpy, scr);
    scr_depth = DefaultDepth(dpy, scr);
    scr_visual = DefaultVisual(dpy, scr);
    scr_cmap = DefaultColormap(dpy, scr);
    /* Prefer a 32-bit ARGB visual: alpha handled by the compositor, so we
       never recompute an X shape mask (very expensive under XWayland). */
    {
        XVisualInfo templ; templ.screen = scr; templ.depth = 32; templ.class = TrueColor;
        int nvi = 0;
        XVisualInfo *vil = XGetVisualInfo(dpy, VisualScreenMask | VisualDepthMask | VisualClassMask, &templ, &nvi);
        if (vil) {
            for (int i = 0; i < nvi && !g_use_argb; i++) {
                if (vil[i].red_mask != 0xff0000 || vil[i].green_mask != 0xff00 || vil[i].blue_mask != 0xff) continue;
                XRenderPictFormat *pf = XRenderFindVisualFormat(dpy, vil[i].visual);
                if (pf && pf->type == PictTypeDirect && pf->depth == 32 && pf->direct.alphaMask) {
                    scr_visual = vil[i].visual; scr_depth = 32;
                    scr_cmap = XCreateColormap(dpy, root_win, scr_visual, AllocNone);
                    g_use_argb = 1;
                    if (g_debug) fprintf(stderr, "ARGB32 visual in use (no shape masks)\n");
                }
            }
            XFree(vil);
        }
    }
    if (!g_use_argb && scr_depth != 24) {
        /* fall back to a 24-bit visual if the default isn't one */
        XVisualInfo vi; vi.screen = scr; vi.depth = 24; vi.class = TrueColor;
        int nv = 0; XVisualInfo *list = XGetVisualInfo(dpy, VisualScreenMask | VisualDepthMask | VisualClassMask, &vi, &nv);
        if (list && nv) { scr_depth = 24; scr_visual = list[0].visual; scr_cmap = XCreateColormap(dpy, root_win, scr_visual, AllocNone); }
        if (list) XFree(list);
    }
    a_workarea = XInternAtom(dpy, "_NET_WORKAREA", False);
    a_client_stack = XInternAtom(dpy, "_NET_CLIENT_LIST_STACKING", False);
    a_wm_name_net = XInternAtom(dpy, "_NET_WM_NAME", False);
    a_net_type = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE", False);
    a_type_desktop = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_DESKTOP", False);
    a_type_dock = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_DOCK", False);
    a_frame_extents = XInternAtom(dpy, "_NET_FRAME_EXTENTS", False);
    a_gtk_extents = XInternAtom(dpy, "_GTK_FRAME_EXTENTS", False);
    a_wm_state = XInternAtom(dpy, "_NET_WM_STATE", False);
    a_state_hidden = XInternAtom(dpy, "_NET_WM_STATE_HIDDEN", False);
    g_font = XftFontOpenName(dpy, scr, "Sans:size=11");
    g_font_small = XftFontOpenName(dpy, scr, "Sans:size=10");
    if (!g_font_small) g_font_small = XftFontOpen(dpy, scr, "-*-fixed-*-r-*-12-*-*-*-*-*-*-*");
    if (!g_font_small) g_font_small = g_font;
    if (!g_font_small) { fprintf(stderr, "Clockwise: no usable font (install a Sans font / fontconfig)\n"); return 1; }
    if (!g_font) g_font = g_font_small;
    cur_hand = XCreateFontCursor(dpy, XC_hand2);
    cur_sizeall = XCreateFontCursor(dpy, XC_fleur);
    get_workarea();

    srand((unsigned)(time(NULL) ^ getpid()));

    refresh_plats();
    spawn(WHO_CLOCKWISE, NULL);
    sni_init();   /* tray icon (StatusNotifierItem); silently absent without a session bus/watcher */

    world_init();
    int xfd = XConnectionNumber(dpy);
    /* Fixed timestep. The simulation advances by exactly 1/60 s per frame no matter how many X events
       (mouse motion, hovering ...) arrive: events never speed anything up. Behaviour logic (walking,
       idling, timers) still ticks every 30 ms as in the original. */
    const long long FRAME_NS = (long long)(FRAME_REAL * 1e9);
    long long next_frame = now_ns();
    double acc_tick = 0;
    while (!g_quit) {
        long long now = now_ns();
        long long wait = next_frame - now;
        int ms = wait > 0 ? (int)((wait + 999999) / 1000000) : 0;
        struct pollfd pfd = { xfd, POLLIN, 0 };
        poll(&pfd, 1, ms);
        while (XPending(dpy)) { XEvent ev; XNextEvent(dpy, &ev); handle_event(&ev); }
        sni_poll();
        native_menu_poll();
        now = now_ns();
        int guard = 0;
        while (now >= next_frame && guard++ < 4) {
            next_frame += FRAME_NS;
            g_frame++;
            acc_tick += FRAME_DT * 1000.0;
            int legacy = 0;
            if (acc_tick >= TICK_MS) { acc_tick -= TICK_MS; legacy = 1; }
#ifdef CLOCKWISE_TESTHOOK
            test_hook();
#endif
            int refreshed = 0;
            if (legacy) { refreshed = (++g_tick % 2) == 0; if (refreshed) { refresh_plats(); get_workarea(); } }
            for (int i = 0; i < WHO_COUNT; i++) {
                Pet *p = &g_pets[i];
                if (!p->alive) continue;
                p->work_l = work_l; p->work_t = work_t; p->work_r = work_r; p->work_b = work_b;
                if (legacy) { track_plat(p, refreshed); step(p); }
                phys_frame(p);
                if (p->st == ST_BYE && p->alpha <= 0) { despawn(p); continue; }
            }
            pets_collide();
            for (int i = 0; i < WHO_COUNT; i++) {
                Pet *p = &g_pets[i];
                if (!p->alive) continue;
                present(p);
                if (legacy) bubble_tick(p);
            }
            XFlush(dpy);
        }
        if (now >= next_frame) next_frame = now + FRAME_NS;     /* fell behind (suspend, heavy load): skip, don't spiral */
    }
    for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive) despawn(&g_pets[i]);
    if (g_menu_win) XDestroyWindow(dpy, g_menu_win);
    kw_unload();
    XCloseDisplay(dpy);
    return 0;
}
