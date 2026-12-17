/*
 * physics.h -- small 2D rigid-body engine for the desktop pets (no X11 here,
 * so it can be unit-tested headless: see tests/physics_test.c).
 *
 *  - Rigid bodies with mass/inertia computed from the sprite's opaque pixels
 *  - Pixel-accurate collision: every body carries the outline points of its
 *    silhouette; those points are tested against planes (floor, window tops,
 *    screen walls) -- so he lands on the shoe/head/arm pixel that really touches
 *  - Sequential-impulse solver: restitution, Coulomb friction, revolute joints
 *    with angle limits (limbs), and a soft "mouse joint" for being held
 *  - Fixed substeps, SI-ish units: pixels and seconds
 *
 * Conventions: y points DOWN. phi is the body angle, positive = clockwise on
 * screen. World point of a body-local point q (relative to the centre of mass):
 *      x + qx*cos(phi) - qy*sin(phi),  y + qx*sin(phi) + qy*cos(phi)
 * Angular velocity w = dphi/dt. Velocity of a point at world offset r from the
 * COM is v + w*(-ry, rx).
 */
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define RB_MAXB 12         /* bodies per ragdoll */
#define RB_MAXJ 12
#define RB_MAXC 320        /* contacts per substep */

typedef struct {
    double x, y, phi, vx, vy, w;       /* COM position, angle, velocities */
    double inv_m, inv_I;               /* 0 = immovable / rotation locked */
    int n; float *lx, *ly;             /* outline points, relative to COM, unrotated */
    float *wx, *wy, *pwy;              /* world points now / previous substep (scratch) */
    float *pwx;
    double com_sx, com_sy;             /* COM in sprite pixel coordinates (for drawing) */
    double c, s;                       /* cos/sin of phi (cached) */
    int scap, own;                     /* scratch capacity; own = lx/ly belong to this body */
    double area, iu;                   /* opaque pixel count, inertia per unit mass */
    int sw, sh;                        /* sprite size of the shape (for the span tables) */
    float *cl, *ch, *rl, *rh;          /* per column: first/last+1 opaque y; per row: first/last+1 opaque x (sprite px) */
} RBody;

typedef struct {                       /* revolute joint with optional limits + spring */
    int a, b;
    double lax, lay, lbx, lby;         /* anchor in each body's local (COM-relative) frame */
    int limit; double lo, hi;          /* allowed (phi_b - phi_a - ref) range */
    double ref;
    double k, damp;                    /* return-to-ref spring torque and damping */
} RBJoint;

typedef struct {                       /* a plane that bodies cannot pass */
    double nx, ny;                     /* unit normal, pointing to the free side */
    double d0, d1;                     /* n.p offset at frame start / end (moving surfaces) */
    double t0, t1;                     /* extent along tangent t=(-ny,nx) */
    double vsx, vsy;                   /* surface velocity (friction / bounce frame) */
    int oneway;                        /* only catches points arriving from the free side */
    int id;                            /* caller's identity (e.g. window index, -1 floor) */
    double mu, e;                      /* friction / restitution; <0 = world default */
} RBSurf;

typedef struct {
    double g;                          /* px/s^2 */
    double air_lin, air_ang;           /* velocity damping, 1/s */
    double mu, e;                      /* default friction / restitution */
    double e_thresh;                   /* below this approach speed (px/s) no bounce */
    int nsub, iters;
    double vmax, wmax;                 /* sanity caps */
} RBWorld;

typedef struct {                       /* held by the mouse */
    int body; double lx, ly;           /* grab point, body-local */
    double tx, ty;                     /* target (cursor) */
    double freq, zeta, max_f;          /* softness */
} RBPin;

typedef struct {
    double impact;                     /* strongest approach speed (px/s) at any new contact */
    int hit_id; int touching;          /* id of the surface carrying most load, any contact now */
    double hit_nx, hit_ny;
    double load;                       /* total normal impulse in the last substep */
} RBStats;

static inline double rb_clamp(double v, double a, double b) { return v < a ? a : v > b ? b : v; }

/* ------------------------------------------------------------------ shapes */
/* Build body shape from an image (alpha channel in top byte, opaque when > thr).
   Points are dense silhouette outline pixels (top+bottom of every column, left+right
   of every row) so contact is pixel exact. COM/inertia assume uniform density. */
static inline int rb_shape_from_alpha(RBody *b, const uint32_t *img, int w, int h, int thr, const unsigned char *mask)
{
    double sx = 0, sy = 0, cnt = 0;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        int on = mask ? mask[(size_t)y * w + x] : (int)((img[(size_t)y * w + x] >> 24) > (uint32_t)thr);
        if (on) { sx += x + 0.5; sy += y + 0.5; cnt++; }
    }
    if (cnt < 1) return 0;
    double cx = sx / cnt, cy = sy / cnt, I = 0;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        int on = mask ? mask[(size_t)y * w + x] : (int)((img[(size_t)y * w + x] >> 24) > (uint32_t)thr);
        if (on) { double dx = x + 0.5 - cx, dy = y + 0.5 - cy; I += dx * dx + dy * dy; }
    }
    I /= cnt;                                  /* per unit mass (m = 1) */
    int cap = 2 * (w + h) + 8, n = 0;
    float *px = (float *)malloc(sizeof(float) * cap), *py = (float *)malloc(sizeof(float) * cap);
    #define RB_ON(X_, Y_) (mask ? mask[(size_t)(Y_) * w + (X_)] : (int)((img[(size_t)(Y_) * w + (X_)] >> 24) > (uint32_t)thr))
    for (int x = 0; x < w; x++) {
        int f = -1, l = -1;
        for (int y = 0; y < h; y++) if (RB_ON(x, y)) { if (f < 0) f = y; l = y; }
        if (f >= 0) {
            px[n] = (float)(x + 0.5 - cx); py[n++] = (float)(f - cy);          /* top edge of the pixel */
            px[n] = (float)(x + 0.5 - cx); py[n++] = (float)(l + 1 - cy);      /* bottom edge */
        }
    }
    for (int y = 0; y < h; y++) {
        int f = -1, l = -1;
        for (int x = 0; x < w; x++) if (RB_ON(x, y)) { if (f < 0) f = x; l = x; }
        if (f >= 0) {
            px[n] = (float)(f - cx); py[n++] = (float)(y + 0.5 - cy);
            px[n] = (float)(l + 1 - cx); py[n++] = (float)(y + 0.5 - cy);
        }
    }
    float *scl = (float *)malloc(sizeof(float) * (4 * (size_t)(w > h ? w : h) + 4));
    float *sch = scl + w, *srl = sch + w, *srh = srl + h;
    for (int x = 0; x < w; x++) { scl[x] = 1e9f; sch[x] = -1e9f; for (int y = 0; y < h; y++) if (RB_ON(x, y)) { if (scl[x] > 5e8f) scl[x] = (float)y; sch[x] = (float)(y + 1); } }
    for (int y = 0; y < h; y++) { srl[y] = 1e9f; srh[y] = -1e9f; for (int x = 0; x < w; x++) if (RB_ON(x, y)) { if (srl[y] > 5e8f) srl[y] = (float)x; srh[y] = (float)(x + 1); } }
    #undef RB_ON
    memset(b, 0, sizeof(*b));
    b->sw = w; b->sh = h; b->cl = scl; b->ch = sch; b->rl = srl; b->rh = srh;
    b->n = n; b->lx = px; b->ly = py;
    b->wx = (float *)calloc(n, sizeof(float)); b->wy = (float *)calloc(n, sizeof(float));
    b->pwx = (float *)calloc(n, sizeof(float)); b->pwy = (float *)calloc(n, sizeof(float));
    b->inv_m = 1.0; b->inv_I = I > 1e-6 ? 1.0 / I : 0; b->area = cnt; b->iu = I;
    b->com_sx = cx; b->com_sy = cy; b->c = 1; b->s = 0; b->scap = n; b->own = 1;
    return 1;
}
static inline void rb_free(RBody *b)
{
    if (b->own) { free(b->lx); free(b->ly); free(b->cl); }
    free(b->wx); free(b->wy); free(b->pwx); free(b->pwy);
    memset(b, 0, sizeof(*b));
}
/* make dst use src's shape (points are shared, scratch arrays are dst's own) */
static inline void rb_borrow_shape(RBody *dst, const RBody *src)
{
    if (dst->scap < src->n) {
        free(dst->wx); free(dst->wy); free(dst->pwx); free(dst->pwy);
        dst->wx = (float *)calloc(src->n, sizeof(float)); dst->wy = (float *)calloc(src->n, sizeof(float));
        dst->pwx = (float *)calloc(src->n, sizeof(float)); dst->pwy = (float *)calloc(src->n, sizeof(float));
        dst->scap = src->n;
    }
    if (dst->own) { free(dst->lx); free(dst->ly); dst->own = 0; }
    dst->n = src->n; dst->lx = src->lx; dst->ly = src->ly;
    dst->inv_m = src->inv_m; dst->inv_I = src->inv_I; dst->com_sx = src->com_sx; dst->com_sy = src->com_sy;
    dst->area = src->area; dst->iu = src->iu;
    dst->sw = src->sw; dst->sh = src->sh; dst->cl = src->cl; dst->ch = src->ch; dst->rl = src->rl; dst->rh = src->rh;
}
static inline void rb_update_world(RBody *b)
{
    b->c = cos(b->phi); b->s = sin(b->phi);
    for (int i = 0; i < b->n; i++) {
        b->wx[i] = (float)(b->x + b->lx[i] * b->c - b->ly[i] * b->s);
        b->wy[i] = (float)(b->y + b->lx[i] * b->s + b->ly[i] * b->c);
    }
}
static inline void rb_sync_prev(RBody *b)
{
    memcpy(b->pwx, b->wx, sizeof(float) * b->n); memcpy(b->pwy, b->wy, sizeof(float) * b->n);
}
/* give a shape a real mass (uniform density: heavier parts carry more momentum) */
static inline void rb_set_mass(RBody *b, double m) { b->inv_m = 1.0 / m; b->inv_I = b->iu > 1e-9 ? 1.0 / (m * b->iu) : 0; }
/* world position of a body-local point */
static inline void rb_local_to_world(const RBody *b, double lx, double ly, double *wx, double *wy)
{
    *wx = b->x + lx * b->c - ly * b->s; *wy = b->y + lx * b->s + ly * b->c;
}
/* velocity of a body-local point */
static inline void rb_point_vel(const RBody *b, double lx, double ly, double *vx, double *vy)
{
    double rx = lx * b->c - ly * b->s, ry = lx * b->s + ly * b->c;
    *vx = b->vx - b->w * ry; *vy = b->vy + b->w * rx;
}

/* ------------------------------------------------------------------ surfaces */
static inline RBSurf rb_floor(double y0, double y1, double x0, double x1, int id)
{ RBSurf s; memset(&s, 0, sizeof s); s.nx = 0; s.ny = -1; s.d0 = -y0; s.d1 = -y1; s.t0 = x0; s.t1 = x1; s.id = id; s.mu = s.e = -1; return s; }
static inline RBSurf rb_top(double y0, double y1, double x0, double x1, double vsx, double vsy, int id)
{ RBSurf s = rb_floor(y0, y1, x0, x1, id); s.oneway = 1; s.vsx = vsx; s.vsy = vsy; return s; }
static inline RBSurf rb_wall_l(double x) { RBSurf s; memset(&s, 0, sizeof s); s.nx = 1; s.d0 = s.d1 = x; s.t0 = -1e9; s.t1 = 1e9; s.id = -2; s.mu = 0.1; s.e = -1; return s; }
static inline RBSurf rb_wall_r(double x) { RBSurf s; memset(&s, 0, sizeof s); s.nx = -1; s.d0 = s.d1 = -x; s.t0 = -1e9; s.t1 = 1e9; s.id = -3; s.mu = 0.1; s.e = -1; return s; }
static inline RBSurf rb_ceil(double y) { RBSurf s; memset(&s, 0, sizeof s); s.ny = 1; s.d0 = s.d1 = y; s.t0 = -1e9; s.t1 = 1e9; s.id = -4; s.mu = 0.1; s.e = -1; return s; }

/* ------------------------------------------------------------------ solver */
typedef struct {
    int b; double rx, ry, nx, ny, tx, ty, vsx, vsy;
    double jn, jt, target, kn, kt, mu, pen; int sid;
} RBContact;

static inline void rb_apply(RBody *b, double px, double py, double rx, double ry)
{
    b->vx += px * b->inv_m; b->vy += py * b->inv_m;
    b->w += b->inv_I * (rx * py - ry * px);
}

static inline void rb_step(RBody *bd, int nb, const RBJoint *jt, int nj, const RBSurf *sf, int ns,
                           const RBWorld *wd, const RBPin *pin, double dt, RBStats *st)
{
    int nsub = wd->nsub > 0 ? wd->nsub : 4;
    double h = dt / nsub;
    if (st) { st->impact = 0; st->hit_id = -9; st->touching = 0; st->load = 0; st->hit_nx = 0; st->hit_ny = -1; }
    for (int b = 0; b < nb; b++) { rb_update_world(&bd[b]); rb_sync_prev(&bd[b]); }
    RBContact cs[RB_MAXC];
    for (int sub = 0; sub < nsub; sub++) {
        double fa = (double)sub / nsub, fb = (double)(sub + 1) / nsub;
        /* 1. forces */
        for (int b = 0; b < nb; b++) {
            RBody *o = &bd[b];
            if (o->inv_m > 0) { o->vy += wd->g * h; double k = 1.0 / (1.0 + wd->air_lin * h); o->vx *= k; o->vy *= k; }
            if (o->inv_I > 0) o->w *= 1.0 / (1.0 + wd->air_ang * h);
        }
        for (int j = 0; j < nj; j++) {                  /* joint springs (limp limbs: return toward rest) */
            const RBJoint *J = &jt[j];
            if (J->k <= 0 && J->damp <= 0) continue;
            RBody *A = &bd[J->a], *B = &bd[J->b];
            double rel = B->phi - A->phi - J->ref;
            double tau = -J->k * rel - J->damp * (B->w - A->w);
            B->w += tau * h * B->inv_I; A->w -= tau * h * A->inv_I;
        }
        /* 2. integrate */
        for (int b = 0; b < nb; b++) {
            RBody *o = &bd[b];
            o->vx = rb_clamp(o->vx, -wd->vmax, wd->vmax); o->vy = rb_clamp(o->vy, -wd->vmax, wd->vmax);
            o->w = rb_clamp(o->w, -wd->wmax, wd->wmax);
            o->x += o->vx * h; o->y += o->vy * h; o->phi += o->w * h;
            rb_update_world(o);
        }
        /* 3. contacts: deepest + two tangential extremes per body per surface */
        int nc = 0;
        for (int si = 0; si < ns; si++) {
            const RBSurf *S = &sf[si];
            double d = S->d0 + (S->d1 - S->d0) * fb, dp = S->d0 + (S->d1 - S->d0) * fa;
            double tx = -S->ny, ty = S->nx;
            double mu = S->mu >= 0 ? S->mu : wd->mu;
            for (int b = 0; b < nb; b++) {
                RBody *o = &bd[b];
                int deep = -1, lo = -1, hi = -1; double dmin = 0, tlo = 1e18, thi = -1e18;
                double slack = 0;
                if (S->oneway) {
                    /* whole-body rule: a window top only catches a body that was entirely above it
                       a moment ago. One already partly inside the window falls through (no snap-up). */
                    double worst = 1e18;
                    slack = 1.5 + 1.5 * h * (fabs(o->vx) + fabs(o->vy) + fabs(o->w) * 100.0);
                    for (int i = 0; i < o->n; i++) {
                        double t = tx * o->pwx[i] + ty * o->pwy[i];
                        if (t < S->t0 || t > S->t1) continue;
                        double pd = S->nx * o->pwx[i] + S->ny * o->pwy[i] - dp;
                        if (pd < worst) worst = pd;
                    }
                    if (worst < -slack) continue;
                }
                for (int i = 0; i < o->n; i++) {
                    double wx = o->wx[i], wy = o->wy[i];
                    double dist = S->nx * wx + S->ny * wy - d;
                    if (dist >= 0) continue;
                    double t = tx * wx + ty * wy;
                    if (t < S->t0 || t > S->t1) continue;
                    /* per point: only a point that was above this window top a moment ago is caught by it. One
                       coming in from the side, already below the edge, passes (it must not be lifted to the top). */
                    if (S->oneway && S->nx * o->pwx[i] + S->ny * o->pwy[i] - S->d0 < -(slack > 4 ? slack : 4)) continue;
                    if (dist < dmin) { dmin = dist; deep = i; }
                    if (t < tlo) { tlo = t; lo = i; }
                    if (t > thi) { thi = t; hi = i; }
                }
                if (deep < 0) continue;
                int pick[3] = { deep, lo, hi };
                for (int k = 0; k < 3; k++) {
                    int i = pick[k]; if (i < 0 || (k > 0 && (i == deep || (k == 2 && i == lo)))) continue;
                    if (nc >= RB_MAXC) break;
                    RBContact *c = &cs[nc++];
                    memset(c, 0, sizeof *c);
                    c->b = b; c->nx = S->nx; c->ny = S->ny; c->tx = tx; c->ty = ty;
                    c->rx = o->wx[i] - o->x; c->ry = o->wy[i] - o->y;
                    c->vsx = S->vsx; c->vsy = S->vsy; c->mu = mu; c->sid = si;
                    c->pen = -(S->nx * o->wx[i] + S->ny * o->wy[i] - d);
                    double vpx = o->vx - o->w * c->ry - c->vsx, vpy = o->vy + o->w * c->rx - c->vsy;
                    double vn = vpx * c->nx + vpy * c->ny;
                    double e = S->e >= 0 ? S->e : wd->e;
                    c->target = (vn < -wd->e_thresh) ? -e * vn : 0;
                    double cn = c->rx * c->ny - c->ry * c->nx, ct = c->rx * ty - c->ry * tx;
                    c->kn = o->inv_m + o->inv_I * cn * cn; c->kt = o->inv_m + o->inv_I * ct * ct;
                    if (st && -vn > st->impact) st->impact = -vn;
                }
            }
        }
        /* pin (mouse joint) coefficients */
        double pgamma = 0, pbeta = 0, pacc_x = 0, pacc_y = 0;
        double pK[4] = {0, 0, 0, 0}, prx = 0, pry = 0, pcx = 0, pcy = 0;
        RBody *PB = NULL;
        if (pin) {
            PB = &bd[pin->body];
            double m = 1.0 / PB->inv_m, om = 2 * M_PI * pin->freq;
            double dd = 2 * m * pin->zeta * om, kk = m * om * om;
            pgamma = h * (dd + h * kk); pgamma = pgamma != 0 ? 1.0 / pgamma : 0; pbeta = h * kk * pgamma;
            prx = pin->lx * PB->c - pin->ly * PB->s; pry = pin->lx * PB->s + pin->ly * PB->c;
            double wx = PB->x + prx, wy = PB->y + pry;
            pcx = wx - pin->tx; pcy = wy - pin->ty;
            pK[0] = PB->inv_m + PB->inv_I * pry * pry + pgamma;
            pK[1] = -PB->inv_I * prx * pry; pK[2] = pK[1];
            pK[3] = PB->inv_m + PB->inv_I * prx * prx + pgamma;
        }
        /* 4. velocity iterations */
        for (int it = 0; it < wd->iters; it++) {
            for (int j = 0; j < nj; j++) {
                const RBJoint *J = &jt[j]; RBody *A = &bd[J->a], *B = &bd[J->b];
                double rax = J->lax * A->c - J->lay * A->s, ray = J->lax * A->s + J->lay * A->c;
                double rbx = J->lbx * B->c - J->lby * B->s, rby = J->lbx * B->s + J->lby * B->c;
                double cx = (B->x + rbx) - (A->x + rax), cy = (B->y + rby) - (A->y + ray);
                double dvx = (B->vx - B->w * rby) - (A->vx - A->w * ray);
                double dvy = (B->vy + B->w * rbx) - (A->vy + A->w * rax);
                double k11 = A->inv_m + B->inv_m + A->inv_I * ray * ray + B->inv_I * rby * rby;
                double k12 = -A->inv_I * rax * ray - B->inv_I * rbx * rby;
                double k22 = A->inv_m + B->inv_m + A->inv_I * rax * rax + B->inv_I * rbx * rbx;
                double det = k11 * k22 - k12 * k12; if (fabs(det) < 1e-12) continue;
                double bx = dvx + 0.2 / h * cx * 0.5, by = dvy + 0.2 / h * cy * 0.5;
                double px = -(k22 * bx - k12 * by) / det, py = -(-k12 * bx + k11 * by) / det;
                A->vx -= px * A->inv_m; A->vy -= py * A->inv_m; A->w -= A->inv_I * (rax * py - ray * px);
                B->vx += px * B->inv_m; B->vy += py * B->inv_m; B->w += B->inv_I * (rbx * py - rby * px);
                if (J->limit) {
                    double rel = B->phi - A->phi - J->ref, wr = B->w - A->w, kin = A->inv_I + B->inv_I;
                    if (kin > 0) {
                        if (rel < J->lo) { double L = -(wr + 0.2 / h * (rel - J->lo)) / kin; if (L < 0) L = 0; A->w -= L * A->inv_I; B->w += L * B->inv_I; }
                        else if (rel > J->hi) { double L = -(wr + 0.2 / h * (rel - J->hi)) / kin; if (L > 0) L = 0; A->w -= L * A->inv_I; B->w += L * B->inv_I; }
                    }
                }
            }
            if (pin) {
                double cdx = PB->vx - PB->w * pry, cdy = PB->vy + PB->w * prx;
                double bx = cdx + pbeta * pcx + pgamma * pacc_x, by = cdy + pbeta * pcy + pgamma * pacc_y;
                double det = pK[0] * pK[3] - pK[1] * pK[2];
                if (fabs(det) > 1e-12) {
                    double px = -(pK[3] * bx - pK[1] * by) / det, py = -(-pK[2] * bx + pK[0] * by) / det;
                    double ox = pacc_x, oy = pacc_y;
                    pacc_x += px; pacc_y += py;
                    double mx = pin->max_f * h, ml = sqrt(pacc_x * pacc_x + pacc_y * pacc_y);
                    if (ml > mx && ml > 0) { pacc_x *= mx / ml; pacc_y *= mx / ml; }
                    px = pacc_x - ox; py = pacc_y - oy;
                    rb_apply(PB, px, py, prx, pry);
                }
            }
            for (int ci = 0; ci < nc; ci++) {
                RBContact *c = &cs[ci]; RBody *o = &bd[c->b];
                double vpx = o->vx - o->w * c->ry - c->vsx, vpy = o->vy + o->w * c->rx - c->vsy;
                double vn = vpx * c->nx + vpy * c->ny;
                double l = -(vn - c->target) / c->kn;
                double nj_ = c->jn + l; if (nj_ < 0) nj_ = 0; l = nj_ - c->jn; c->jn = nj_;
                rb_apply(o, l * c->nx, l * c->ny, c->rx, c->ry);
                vpx = o->vx - o->w * c->ry - c->vsx; vpy = o->vy + o->w * c->rx - c->vsy;
                double vt = vpx * c->tx + vpy * c->ty;
                double lt = -vt / c->kt, mx = c->mu * c->jn;
                double nt = rb_clamp(c->jt + lt, -mx, mx); lt = nt - c->jt; c->jt = nt;
                rb_apply(o, lt * c->tx, lt * c->ty, c->rx, c->ry);
            }
        }
        /* 5. position correction: push every body out along the contact normals */
        for (int b = 0; b < nb; b++) {
            double sx = 0, sy = 0;
            RBody *o = &bd[b];
            for (int si = 0; si < ns; si++) {
                const RBSurf *S = &sf[si];
                double d = S->d0 + (S->d1 - S->d0) * fb;
                double worst = 0; int have = 0;
                for (int ci = 0; ci < nc; ci++) if (cs[ci].b == b && cs[ci].sid == si) {
                    double wx = o->x + cs[ci].rx + sx, wy = o->y + cs[ci].ry + sy;
                    double dist = S->nx * wx + S->ny * wy - d;
                    if (dist < worst) worst = dist;
                    have = 1;
                }
                if (have && worst < -1e-4) { sx -= S->nx * worst; sy -= S->ny * worst; }
            }
            o->x += sx; o->y += sy;
        }
        /* joint drift: split the error between both bodies */
        for (int it = 0; it < 2; it++) for (int j = 0; j < nj; j++) {
            const RBJoint *J = &jt[j]; RBody *A = &bd[J->a], *B = &bd[J->b];
            double rax = J->lax * A->c - J->lay * A->s, ray = J->lax * A->s + J->lay * A->c;
            double rbx = J->lbx * B->c - J->lby * B->s, rby = J->lbx * B->s + J->lby * B->c;
            double cx = (B->x + rbx) - (A->x + rax), cy = (B->y + rby) - (A->y + ray);
            double wa = A->inv_m, wb = B->inv_m, ws = wa + wb; if (ws <= 0) continue;
            A->x += cx * wa / ws * 0.5; A->y += cy * wa / ws * 0.5;
            B->x -= cx * wb / ws * 0.5; B->y -= cy * wb / ws * 0.5;
        }
        for (int b = 0; b < nb; b++) rb_update_world(&bd[b]);
        for (int b = 0; b < nb; b++) rb_sync_prev(&bd[b]);
        /* stats from the last substep's contacts */
        if (st && sub == nsub - 1) {
            double best = 0;
            for (int ci = 0; ci < nc; ci++) {
                st->touching = 1; st->load += cs[ci].jn;
                if (cs[ci].jn > best) { best = cs[ci].jn; st->hit_id = sf[cs[ci].sid].id; st->hit_nx = cs[ci].nx; st->hit_ny = cs[ci].ny; }
            }
        }
        if (st && nc && st->hit_id == -9) st->hit_id = sf[cs[0].sid].id;
    }
}
