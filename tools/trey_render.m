/* trey_render: draws Trey (a developer in a black jacket with neon-green trim, sunglasses and flame gloves) in the
   same flat, outlined style as the rest of the family, in every pose the game has, and writes src/trey_data.h
   (run-length frames, ragdoll parts and joint tables in the format of frames_data.c).
     clang -fobjc-arc -framework Cocoa tools/trey_render.m -o /tmp/trey_render && /tmp/trey_render src/trey_data.h [sheet.png] */
#import <Cocoa/Cocoa.h>

#define GW 120
#define GH 150
#define SS 2
#define PW_ (GW * SS)
#define PH_ (GH * SS)
#define FCOUNT 26
enum { F_STAND, F_STAND_BLINK, F_IDLE2, F_WALK0, F_WALK1, F_WALK2, F_WALK3, F_WALK4, F_WALK5, F_SIT, F_SIT_BLINK, F_SLEEP, F_FALL0, F_FALL1,
       F_POP, F_LAND, F_DANGLE0, F_DANGLE1, F_DANGLE2, F_DANGLE3, F_DANGLE4, F_WAVE0, F_WAVE1, F_SURPRISED, F_PET0, F_PET1 };
enum { P_TORSO, P_HEAD, P_ARMF, P_ARMN, P_LEGF, P_LEGN, P_COUNT };
enum { J_H, J_N, J_P, J_EF, J_WF, J_EN, J_WN, J_KF, J_AF, J_KN, J_AN, J_COUNT };
typedef struct { double x, y; } V;
#define D2R(a) ((a) * M_PI / 180.0)

/* ---------------------------------------------------------------- palette */
#define C_OUT   0x07070b
#define C_SKIN  0x6a4228
#define C_SKIN2 0x56341f
#define C_BLACK 0x1b1d1e
#define C_BLK2  0x2c2f31
#define C_NEON  0x45f02d
#define C_NEON2 0x2fb81f
#define C_PALE  0xc4f77a
#define C_GLOVE 0x1d5c26
#define C_GLOVE2 0x2f8138
#define C_HAIRG 0x35c428
#define C_HAIRK 0x131414
#define C_VISOR 0x0d0e10
#define C_SHOE  0x232425
static const double OL = 1.15;

static CGContextRef C;
static int ONLY = -1;
static void fillc(uint32_t c) { CGContextSetRGBFillColor(C, ((c >> 16) & 255) / 255.0, ((c >> 8) & 255) / 255.0, (c & 255) / 255.0, 1); }
static void strokec(uint32_t c) { CGContextSetRGBStrokeColor(C, ((c >> 16) & 255) / 255.0, ((c >> 8) & 255) / 255.0, (c & 255) / 255.0, 1); }
static void path_poly(const V *p, int n) { CGContextBeginPath(C); CGContextMoveToPoint(C, p[0].x, p[0].y); for (int i = 1; i < n; i++) CGContextAddLineToPoint(C, p[i].x, p[i].y); CGContextClosePath(C); }
static void poly(const V *p, int n, uint32_t col, double ol)       /* outlined polygon */
{
    path_poly(p, n); CGContextSetLineJoin(C, kCGLineJoinRound); CGContextSetLineWidth(C, 2 * ol); strokec(C_OUT); fillc(C_OUT); CGContextDrawPath(C, kCGPathFillStroke);
    path_poly(p, n); fillc(col); CGContextFillPath(C);
}
static void line(V a, V b, double w, uint32_t col)
{
    CGContextBeginPath(C); CGContextMoveToPoint(C, a.x, a.y); CGContextAddLineToPoint(C, b.x, b.y);
    CGContextSetLineCap(C, kCGLineCapRound); CGContextSetLineWidth(C, w); strokec(col); CGContextStrokePath(C);
}
static void capsule(V a, V b, double w, uint32_t col) { line(a, b, w + 2 * OL, C_OUT); line(a, b, w, col); }
static void circle(V c, double r, uint32_t col)
{
    CGContextBeginPath(C); CGContextAddArc(C, c.x, c.y, r + OL, 0, 2 * M_PI, 0); fillc(C_OUT); CGContextFillPath(C);
    CGContextBeginPath(C); CGContextAddArc(C, c.x, c.y, r, 0, 2 * M_PI, 0); fillc(col); CGContextFillPath(C);
}
static V vadd(V a, V b, double k) { V r = { a.x + b.x * k, a.y + b.y * k }; return r; }
static V dirv(double a) { V r = { -sin(a), cos(a) }; return r; }      /* from straight down, positive = toward the front (left) */

/* ---------------------------------------------------------------- poses */
typedef struct {
    V hip; double lean, htilt, hdy; int expr;
    double arm[2][2];                    /* far, near: upper arm and forearm angles from straight down */
    int leg_ik[2]; V ank[2]; double th[2], sh[2], foot[2];
    double rot, pivy; int heart, wave;
} Pose;
typedef struct { V neck, sh[2], el[2], wr[2], glove[2], hipj[2], knee[2], ank[2], hc; double hang; V axis, perp; } Skel;
static const double TORSO = 38, UARM = 16, FARM = 14, THIGH = 20.5, SHIN = 20.5, HK = 1.14;

static void ik(V hip, V t, V *knee)
{
    double dx = t.x - hip.x, dy = t.y - hip.y, d = hypot(dx, dy), mx = THIGH + SHIN - 0.3;
    if (d > mx) { dx *= mx / d; dy *= mx / d; d = mx; }
    double a = (THIGH * THIGH - SHIN * SHIN + d * d) / (2 * d), h = sqrt(fmax(0, THIGH * THIGH - a * a));
    V m = { hip.x + dx / d * a, hip.y + dy / d * a }, k1 = { m.x - dy / d * h, m.y + dx / d * h }, k2 = { m.x + dy / d * h, m.y - dx / d * h };
    *knee = k1.x < k2.x ? k1 : k2;                                   /* knee points to the front (left) */
}
static void skel(const Pose *p, Skel *s)
{
    double c = cos(p->lean), sn = sin(p->lean);
    s->axis = (V){ -sn, -c }; s->perp = (V){ c, -sn };
    s->neck = vadd(p->hip, s->axis, TORSO);
    V base = vadd(s->neck, s->axis, -7);
    s->sh[0] = vadd(base, s->perp, 5); s->sh[1] = vadd(base, s->perp, -4.0);
    for (int i = 0; i < 2; i++) {
        s->el[i] = vadd(s->sh[i], dirv(p->arm[i][0]), UARM);
        s->wr[i] = vadd(s->el[i], dirv(p->arm[i][1]), FARM);
        s->glove[i] = vadd(s->wr[i], dirv(p->arm[i][1]), 6.5);
    }
    s->hipj[0] = vadd(p->hip, s->perp, 3.4); s->hipj[1] = vadd(p->hip, s->perp, -3.4);
    for (int i = 0; i < 2; i++) {
        if (p->leg_ik[i]) { ik(s->hipj[i], p->ank[i], &s->knee[i]); s->ank[i] = p->ank[i]; }
        else { s->knee[i] = vadd(s->hipj[i], dirv(p->th[i]), THIGH); s->ank[i] = vadd(s->knee[i], dirv(p->sh[i]), SHIN); }
    }
    s->hang = p->lean + p->htilt;
    s->hc = (V){ s->neck.x - sin(s->hang) * 15.5, s->neck.y - cos(s->hang) * 15.5 + p->hdy };
}
/* head-local (x right, y down, front = -x) -> world */
static V HL(const Skel *s, double lx, double ly) { lx *= HK; ly *= HK; double c = cos(s->hang), sn = sin(s->hang); V r = { s->hc.x + c * lx + sn * ly, s->hc.y - sn * lx + c * ly }; return r; }

/* ---------------------------------------------------------------- parts */
static void draw_head(const Pose *P, const Skel *s)
{
    if (ONLY >= 0 && ONLY != P_HEAD) return;
    /* the black crown: long thin horns fanning out behind */
    static const double H[4][6] = { { 4, -11, 8, -12, 13, -31 }, { 7, -9, 12, -10, 25, -25 }, { 2, -12, 5, -12, 3, -33 }, { 8, -7, 13, -7, 27, -15 } };
    for (int i = 0; i < 4; i++) {
        V t[3] = { HL(s, H[i][0], H[i][1]), HL(s, H[i][2], H[i][3]), HL(s, H[i][4], H[i][5]) };
        poly(t, 3, C_BLK2, 0.9); line(t[0], t[2], 0.7, C_NEON2);
    }
    /* back hair */
    V back[6] = { HL(s, 2, -12), HL(s, 15, -9), HL(s, 15, 8), HL(s, 9, 14), HL(s, 3, 9), HL(s, 0, -2) };
    poly(back, 6, C_HAIRK, OL);
    /* head */
    CGContextSaveGState(C);
    CGContextTranslateCTM(C, s->hc.x, s->hc.y); CGContextRotateCTM(C, -s->hang); CGContextScaleCTM(C, HK, HK);
    CGContextBeginPath(C); CGPathRef rr = CGPathCreateWithRoundedRect(CGRectMake(-13, -12.5, 26, 25.5), 5.5, 5.5, NULL); CGContextAddPath(C, rr);
    CGContextSetLineJoin(C, kCGLineJoinRound); CGContextSetLineWidth(C, 2 * OL); strokec(C_OUT); fillc(C_SKIN); CGContextDrawPath(C, kCGPathFillStroke);
    CGPathRelease(rr);
    CGContextRestoreGState(C);
    V ear[1] = { HL(s, 5.5, 2.5) }; circle(ear[0], 2.4, C_SKIN2);
    /* back-side hair shadow */
    V sd[4] = { HL(s, 6, -9), HL(s, 13, -9), HL(s, 13, 10), HL(s, 8, 5) }; poly(sd, 4, C_HAIRK, 0.6);
    /* headband and chevron */
    V hb[4] = { HL(s, -13.4, -9.5), HL(s, 9, -9.5), HL(s, 9, -3.6), HL(s, -13.4, -3.6) }; poly(hb, 4, C_PALE, 0.8);
    V ch[3] = { HL(s, -9, -8.8), HL(s, -3.2, -8.8), HL(s, -6.1, -4.2) }; fillc(C_VISOR); path_poly(ch, 3); CGContextFillPath(C);
    V ht[3] = { HL(s, 8, -9.5), HL(s, 13, -12), HL(s, 13, -3.6) }; (void)ht;
    /* sunglasses */
    V gl[4] = { HL(s, -14.2, -2.3), HL(s, 3.8, -2.3), HL(s, 3.8, 5.6), HL(s, -14.2, 5.6) }; poly(gl, 4, C_VISOR, 0.8);
    line(HL(s, -11, 4.6), HL(s, -7.5, -1.2), 1.7, 0xf2f2f2); line(HL(s, -5.5, 4.6), HL(s, -2.2, -1.2), 1.7, 0xdfe6e6);
    /* green spiky hair on top, over the band */
    for (int i = 0; i < 7; i++) {
        double x0 = -12 + i * 3.7, hgt = 4 + (i * 5 % 4) * 1.6;
        V sp[3] = { HL(s, x0, -10), HL(s, x0 + 4.6, -10), HL(s, x0 + 2.0 + (i % 3 - 1) * 2, -12.5 - hgt) };
        poly(sp, 3, i % 2 ? C_HAIRG : C_NEON2, 0.7);
    }
    V fr[5] = { HL(s, -13.3, -11), HL(s, 10, -11.5), HL(s, 9, -9.4), HL(s, -4, -8.6), HL(s, -13.3, -8) }; poly(fr, 5, C_HAIRG, 0.6);
    /* mouth */
    CGContextSaveGState(C); CGContextTranslateCTM(C, s->hc.x, s->hc.y); CGContextRotateCTM(C, -s->hang); CGContextScaleCTM(C, HK, HK);
    strokec(0x2a160c); CGContextSetLineWidth(C, 1.5); CGContextSetLineCap(C, kCGLineCapRound);
    CGContextBeginPath(C);
    switch (P->expr) {
        case 1: CGContextAddEllipseInRect(C, CGRectMake(-10.5, 7.2, 4.4, 5)); fillc(0x2a160c); CGContextFillPath(C); break;      /* wide: open mouth */
        case 2: CGContextMoveToPoint(C, -11, 9.5); CGContextAddLineToPoint(C, -5, 9.5); CGContextStrokePath(C); break;            /* squint */
        case 3: CGContextMoveToPoint(C, -11, 10); CGContextAddQuadCurveToPoint(C, -8, 8, -5, 10); CGContextStrokePath(C); break; /* annoyed */
        case 4: CGContextMoveToPoint(C, -10, 9.5); CGContextAddLineToPoint(C, -6, 9.5); CGContextStrokePath(C); break;            /* asleep */
        case 5: CGContextMoveToPoint(C, -12, 7.6); CGContextAddQuadCurveToPoint(C, -8, 13.5, -3.5, 7.6); CGContextStrokePath(C);
                fillc(0xc2573f); CGContextSetAlpha(C, 0.55); CGContextFillEllipseInRect(C, CGRectMake(-4, 4.5, 5.5, 3.5)); CGContextSetAlpha(C, 1); break;
        default: CGContextMoveToPoint(C, -11, 7.6); CGContextAddQuadCurveToPoint(C, -8, 11.5, -4.5, 7.6); CGContextStrokePath(C);
    }
    CGContextRestoreGState(C);
}
static void draw_torso(const Pose *P, const Skel *s)
{
    if (ONLY >= 0 && ONLY != P_TORSO) return;
    V pb = vadd(P->hip, s->axis, -4.5);
    V t[6] = { vadd(pb, s->perp, 13.5), vadd(pb, s->perp, -13.5), vadd(vadd(s->neck, s->axis, -1.5), s->perp, -15), vadd(s->neck, s->perp, -8), vadd(s->neck, s->perp, 8), vadd(vadd(s->neck, s->axis, -1.5), s->perp, 15) };
    poly(t, 6, C_BLACK, OL);
    /* inner green shirt, down the front */
    V sh[4] = { vadd(vadd(s->neck, s->axis, -1), s->perp, -8), vadd(vadd(s->neck, s->axis, -1), s->perp, -1.5), vadd(vadd(P->hip, s->axis, 3), s->perp, -1.5), vadd(vadd(P->hip, s->axis, 3), s->perp, -8) };
    fillc(C_NEON); path_poly(sh, 4); CGContextFillPath(C);
    line(vadd(vadd(s->neck, s->axis, -1), s->perp, -8.4), vadd(vadd(P->hip, s->axis, 3), s->perp, -8.4), 1.0, C_BLK2);
    line(vadd(vadd(s->neck, s->axis, -1), s->perp, -1.1), vadd(vadd(P->hip, s->axis, 3), s->perp, -1.1), 1.0, C_BLK2);
    /* pocket marks, hem trim */
    V k1[3] = { vadd(vadd(P->hip, s->axis, 24), s->perp, -11.5), vadd(vadd(P->hip, s->axis, 24), s->perp, -6), vadd(vadd(P->hip, s->axis, 18.5), s->perp, -8.7) };
    fillc(C_NEON2); path_poly(k1, 3); CGContextFillPath(C);
    line(vadd(vadd(P->hip, s->axis, 2.5), s->perp, -11), vadd(vadd(P->hip, s->axis, 2.5), s->perp, 10.5), 2.2, C_NEON);
    line(vadd(vadd(s->neck, s->axis, -3), s->perp, 8), vadd(vadd(s->neck, s->axis, -3), s->perp, 12), 2.2, C_NEON2);   /* shoulder trim */
    line(vadd(vadd(s->neck, s->axis, -4), s->perp, -12), vadd(vadd(s->neck, s->axis, -4), s->perp, -9), 2.2, C_NEON2);
}
static void draw_arm(const Pose *P, const Skel *s, int i)
{
    if (ONLY >= 0 && ONLY != P_ARMF + i) return;
    (void)P;
    capsule(s->sh[i], s->el[i], 12.6, C_BLACK);
    V mid = { (s->sh[i].x * 2 + s->el[i].x) / 3, (s->sh[i].y * 2 + s->el[i].y) / 3 };
    line(vadd(mid, dirv(P->arm[i][0]), -1.5), vadd(mid, dirv(P->arm[i][0]), 5), 2.0, C_NEON2);
    capsule(s->el[i], s->wr[i], 11.6, C_BLACK);
    line(vadd(s->wr[i], dirv(P->arm[i][1]), -3.2), vadd(s->wr[i], dirv(P->arm[i][1]), -3.2), 0.1, C_NEON);
    /* flame glove: a big dark-green mitten whose flames lick back up the arm */
    V g = s->glove[i], fd = dirv(P->arm[i][1]), perp = { fd.y, -fd.x };
    for (int k = -1; k <= 1; k++) {
        V base = vadd(vadd(g, perp, k * 5.2), fd, -2.5);
        V tip = vadd(vadd(g, perp, k * 6.2), fd, -13 + (k == 0 ? -2 : 1));
        V f[3] = { vadd(base, perp, -3.2), tip, vadd(base, perp, 3.2) };
        poly(f, 3, C_GLOVE, 0.8);
    }
    circle(g, 8.2, C_GLOVE);
    CGContextSetAlpha(C, 0.8); circle(vadd(g, fd, 1.5), 4.4, C_GLOVE2); CGContextSetAlpha(C, 1);
}
static void draw_leg(const Pose *P, const Skel *s, int i)
{
    if (ONLY >= 0 && ONLY != P_LEGF + i) return;
    capsule(s->hipj[i], s->knee[i], 16, C_BLACK);
    capsule(s->knee[i], s->ank[i], 14.8, C_BLACK);
    V sd = { s->ank[i].x - s->knee[i].x, s->ank[i].y - s->knee[i].y }; double L = hypot(sd.x, sd.y); sd.x /= L; sd.y /= L;
    V pp = { sd.y, -sd.x };
    V b1 = vadd(s->ank[i], sd, -3.5);
    line(vadd(b1, pp, -6.2), vadd(b1, pp, 6.2), 3.0, C_NEON);                                      /* neon band above the shoe */
    line(vadd(s->knee[i], sd, 4), vadd(s->knee[i], sd, 12), 1.5, C_BLK2);
    double f = P->foot[i], cf = cos(f), sf = sin(f);
    V heel = { s->ank[i].x + 4.2, s->ank[i].y + 1.8 }, toe = { s->ank[i].x - 10.5 * cf, s->ank[i].y + 3.0 - 10.5 * sf };
    heel.x = s->ank[i].x + 4.2 * cf; heel.y = s->ank[i].y + 1.8 + 4.2 * sf;
    capsule(heel, toe, 6.6, C_SHOE);
    line(vadd(heel, (V){ 0, 3.1 }, 1), vadd(toe, (V){ 0, 3.1 }, 1), 1.1, C_NEON);                 /* green sole */
}
static void draw_all(const Pose *P)
{
    Skel s; skel(P, &s);
    draw_arm(P, &s, 0); draw_leg(P, &s, 0); draw_torso(P, &s); draw_leg(P, &s, 1); draw_head(P, &s); draw_arm(P, &s, 1);
    if (P->heart && ONLY < 0) {
        V h = vadd(s.hc, (V){ 1, 0 }, 24 + 0); h.y = s.hc.y - 30 - 3 * (P->heart - 1);
        fillc(0xff3a6a);
        CGContextBeginPath(C); CGContextMoveToPoint(C, h.x, h.y + 6); CGContextAddCurveToPoint(C, h.x - 10, h.y - 1, h.x - 5, h.y - 8, h.x, h.y - 3);
        CGContextAddCurveToPoint(C, h.x + 5, h.y - 8, h.x + 10, h.y - 1, h.x, h.y + 6); fillc(C_NEON); CGContextFillPath(C);
    }
}
static void joints(const Pose *P, double J[J_COUNT][2])
{
    Skel s; skel(P, &s);
    V v[J_COUNT] = { s.hc, s.neck, P->hip, s.el[0], s.wr[0], s.el[1], s.wr[1], s.knee[0], s.ank[0], s.knee[1], s.ank[1] };
    double c = cos(P->rot), sn = sin(P->rot);
    for (int i = 0; i < J_COUNT; i++) {
        double dx = v[i].x - 60, dy = v[i].y - P->pivy;
        J[i][0] = 60 + dx * c - dy * sn; J[i][1] = P->pivy + dx * sn + dy * c;
    }
}

/* ---------------------------------------------------------------- pose list */
static const double ANK_Y = GH - 4 - 5.0 - 0;      /* feet rest at the same line as the others (ground 146, shoe is 4 thick) */
static void base_stand(Pose *p)
{
    memset(p, 0, sizeof *p);
    p->hip = (V){ 60, 101.0 }; p->lean = D2R(-1.5); p->pivy = 28;
    p->arm[0][0] = D2R(7); p->arm[0][1] = D2R(16); p->arm[1][0] = D2R(2); p->arm[1][1] = D2R(14);
    p->leg_ik[0] = p->leg_ik[1] = 1; p->ank[0] = (V){ 55, ANK_Y }; p->ank[1] = (V){ 66, ANK_Y };
}
static void frame_pose(int f, Pose *p)
{
    base_stand(p);
    if (f == F_IDLE2) p->hip.y += 0.8;
    if (f >= F_WALK0 && f <= F_WALK5) {
        double ph = (f - F_WALK0) / 6.0, stride = 15.0;
        for (int i = 0; i < 2; i++) {
            double q = fmod(ph + (i ? 0.5 : 0.0), 1.0), base = i ? 66 : 55;
            if (q < 0.5) { double t = q / 0.5; p->ank[i] = (V){ base - stride / 2 + stride * t, ANK_Y }; p->foot[i] = 0; }
            else { double t = (q - 0.5) / 0.5; p->ank[i] = (V){ base + stride / 2 - stride * (0.5 - 0.5 * cos(M_PI * t)), ANK_Y - 5 * sin(M_PI * t) }; p->foot[i] = D2R(-18) * sin(M_PI * t); }
        }
        double sw = sin(2 * M_PI * ph);
        p->hip.y += 1.0 - 1.4 * fabs(cos(2 * M_PI * ph)); p->lean = D2R(-4);
        p->arm[0][0] = D2R(-18 * sw + 4); p->arm[0][1] = D2R(-8 * sw + 24); p->arm[1][0] = D2R(18 * sw + 2); p->arm[1][1] = D2R(18 * sw + 26);
    }
    if (f == F_SIT || f == F_SIT_BLINK || f == F_SLEEP) {
        p->hip = (V){ 68, 136 }; p->lean = D2R(5); p->hdy = 0.5;
        p->arm[0][0] = D2R(40); p->arm[0][1] = D2R(70); p->arm[1][0] = D2R(34); p->arm[1][1] = D2R(60);
        for (int i = 0; i < 2; i++) { p->leg_ik[i] = 0; p->th[i] = D2R(i ? 80 : 84); p->sh[i] = D2R(i ? 8 : 4); p->foot[i] = D2R(-80); }
        if (f == F_SLEEP) { p->htilt = D2R(14); p->hdy = 3; p->expr = 4; p->lean = D2R(8); }
    }
    if (f == F_FALL0 || f == F_FALL1) {
        int k = f == F_FALL1; double a = k ? -1 : 1;
        p->hip = (V){ 60, 106 }; p->lean = D2R(3); p->expr = 1;
        p->arm[0][0] = D2R(-160 - 12 * a); p->arm[0][1] = D2R(-170 - 16 * a); p->arm[1][0] = D2R(-150 + 12 * a); p->arm[1][1] = D2R(-165 + 14 * a);
        for (int i = 0; i < 2; i++) { p->leg_ik[i] = 0; p->th[i] = D2R(i ? 28 - 10 * a : 46 + 10 * a); p->sh[i] = D2R(i ? -10 + 12 * a : 18 - 12 * a); p->foot[i] = D2R(i ? 40 : 20); }
    }
    if (f == F_POP) {
        p->hip = (V){ 60, 102 }; p->lean = D2R(-3); p->expr = 1;
        p->arm[0][0] = D2R(-160); p->arm[0][1] = D2R(-172); p->arm[1][0] = D2R(-130); p->arm[1][1] = D2R(-160);
        for (int i = 0; i < 2; i++) { p->leg_ik[i] = 0; p->th[i] = D2R(i ? 14 : 24); p->sh[i] = D2R(i ? -6 : 4); p->foot[i] = D2R(30); }
    }
    if (f == F_LAND) {
        p->hip = (V){ 60, 108 }; p->lean = D2R(14); p->expr = 2; p->hdy = 2;
        p->arm[0][0] = D2R(-70); p->arm[0][1] = D2R(-52); p->arm[1][0] = D2R(60); p->arm[1][1] = D2R(70);
        p->ank[0] = (V){ 50, ANK_Y }; p->ank[1] = (V){ 68, ANK_Y };
    }
    if (f >= F_DANGLE0 && f <= F_DANGLE4) {
        static const double ang[5] = { 15, 7.5, 0, -7.5, -15 };
        double a = ang[f - F_DANGLE0], k = a / 15;
        p->hip = (V){ 60, 100 }; p->lean = 0; p->expr = 3; p->rot = D2R(a); p->pivy = 28;
        p->arm[0][0] = D2R(8 + 8 * k); p->arm[0][1] = D2R(14 + 6 * k); p->arm[1][0] = D2R(2 + 8 * k); p->arm[1][1] = D2R(10 + 6 * k);
        for (int i = 0; i < 2; i++) { p->leg_ik[i] = 0; p->th[i] = D2R(-4 + 14 * k + (i ? 6 : 0)); p->sh[i] = D2R(2 + 12 * k); p->foot[i] = D2R(55); }
    }
    if (f == F_WAVE0 || f == F_WAVE1) {
        double s = f == F_WAVE0 ? 1 : -1;
        p->arm[1][0] = D2R(-150); p->arm[1][1] = D2R(-175 + 22 * s);
    }
    if (f == F_SURPRISED) {
        p->hip.y -= 1; p->expr = 1; p->lean = D2R(-6);
        p->arm[0][0] = D2R(-78); p->arm[0][1] = D2R(-92); p->arm[1][0] = D2R(70); p->arm[1][1] = D2R(80);
    }
    if (f == F_PET0 || f == F_PET1) {
        int k = f == F_PET1; p->expr = 5; p->htilt = D2R(k ? 2 : 6); p->heart = 1 + k; p->hip.y += 0.4 * k;
        p->arm[0][0] = D2R(-8); p->arm[0][1] = D2R(14); p->arm[1][0] = D2R(26); p->arm[1][1] = D2R(60);
    }
    if (f == F_STAND_BLINK) p->hdy = 0.6;
}

/* ---------------------------------------------------------------- output */
static uint32_t *render(const Pose *P, int only, int mirror)
{
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    CGContextRef c = CGBitmapContextCreate(NULL, PW_, PH_, 8, PW_ * 4, cs, kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Little);
    CGColorSpaceRelease(cs);
    C = c; ONLY = only;
    CGContextSetShouldAntialias(c, true); CGContextSetAllowsAntialiasing(c, true);
    CGContextTranslateCTM(c, 0, PH_); CGContextScaleCTM(c, SS, -SS);
    if (P->rot) { CGContextTranslateCTM(c, 60, P->pivy); CGContextRotateCTM(c, P->rot); CGContextTranslateCTM(c, -60, -P->pivy); }
    draw_all(P);
    uint32_t *out = (uint32_t *)malloc((size_t)PW_ * PH_ * 4);
    memcpy(out, CGBitmapContextGetData(c), (size_t)PW_ * PH_ * 4);
    CGContextRelease(c);
    if (mirror) for (int y = 0; y < PH_; y++) for (int x = 0; x < PW_ / 2; x++) { uint32_t t = out[y * PW_ + x]; out[y * PW_ + x] = out[y * PW_ + PW_ - 1 - x]; out[y * PW_ + PW_ - 1 - x] = t; }
    return out;
}
static void halo(uint32_t *im)
{
    int n = PW_ * PH_;
    float *a = calloc(n, sizeof(float)), *b = calloc(n, sizeof(float));
    for (int i = 0; i < n; i++) a[i] = (im[i] >> 24) / 255.0f;
    for (int y = 0; y < PH_; y++) for (int x = 0; x < PW_; x++) { float m = 0; for (int d = -2; d <= 2; d++) { int xx = x + d; if (xx >= 0 && xx < PW_ && a[y * PW_ + xx] > m) m = a[y * PW_ + xx]; } b[y * PW_ + x] = m; }
    for (int y = 0; y < PH_; y++) for (int x = 0; x < PW_; x++) { float m = 0; for (int d = -2; d <= 2; d++) { int yy = y + d; if (yy >= 0 && yy < PH_ && b[yy * PW_ + x] > m) m = b[yy * PW_ + x]; } a[y * PW_ + x] = m; }
    for (int y = 0; y < PH_; y++) for (int x = 0; x < PW_; x++) {
        float sacc = 0; int k = 0;
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { int xx = x + dx, yy = y + dy; if (xx >= 0 && xx < PW_ && yy >= 0 && yy < PH_) { sacc += a[yy * PW_ + xx]; k++; } }
        float ha = sacc / k * 0.42f; uint32_t o = im[y * PW_ + x]; float ia = 1.0f - (o >> 24) / 255.0f; if (ia <= 0) continue;
        unsigned A = (o >> 24) + (unsigned)(ha * ia * 255 + 0.5f), R = ((o >> 16) & 255) + (unsigned)(236 * ha * ia + 0.5f);
        unsigned G = ((o >> 8) & 255) + (unsigned)(222 * ha * ia + 0.5f), B = (o & 255) + (unsigned)(206 * ha * ia + 0.5f);
        im[y * PW_ + x] = ((A > 255 ? 255 : A) << 24) | ((R > 255 ? 255 : R) << 16) | ((G > 255 ? 255 : G) << 8) | (B > 255 ? 255 : B);
    }
    free(a); free(b);
}
static uint32_t *W_; static int NW, CAP;
static int store(const uint32_t *im)
{
    int n = PW_ * PH_, start = NW;
    if (NW + n * 2 + 16 > CAP) { CAP = (NW + n * 2 + 16) * 2; W_ = realloc(W_, (size_t)CAP * 4); }
    int i = 0, lit = -1;
    while (i < n) {
        int j = i; while (j < n && im[j] == im[i]) j++;
        if (j - i >= 3) { lit = -1; W_[NW++] = (uint32_t)(j - i); W_[NW++] = im[i]; i = j; }
        else { if (lit < 0) { lit = NW; W_[NW++] = 0x80000000u; } for (int k = i; k < j; k++) { W_[NW++] = im[k]; W_[lit]++; } i = j; }
    }
    return start;
}
static short S10(double v) { return (short)lround(v * 10); }
int main(int argc, char **argv)
{
    @autoreleasepool {
        if (argc < 2) return 1;
        static int off[2][FCOUNT]; static short head[2][FCOUNT][2], jt[2][FCOUNT][J_COUNT][2];
        static int loff[6][P_COUNT]; static short lj[6][5][2];
        uint32_t *sheet = NULL; int cols = 13;
        if (argc > 2) sheet = calloc((size_t)PW_ * cols * PH_ * 4, 4);
        for (int fi = 0; fi < 2; fi++)
            for (int f = 0; f < FCOUNT; f++) {
                Pose P; frame_pose(f, &P);
                uint32_t *im = render(&P, -1, fi); halo(im); off[fi][f] = store(im);
                if (sheet) for (int y = 0; y < PH_; y++) for (int x = 0; x < PW_; x++) { uint32_t v = im[y * PW_ + x]; if (v >> 24) sheet[(size_t)(((fi * 2 + f / cols) * PH_ + y) * PW_ * cols) + (f % cols) * PW_ + x] = v; }
                free(im);
                double J[J_COUNT][2]; joints(&P, J);
                for (int k = 0; k < J_COUNT; k++) { double x = fi ? GW - J[k][0] : J[k][0]; jt[fi][f][k][0] = S10(x); jt[fi][f][k][1] = S10(J[k][1]); }
                head[fi][f][0] = jt[fi][f][J_H][0]; head[fi][f][1] = jt[fi][f][J_H][1];
            }
        /* ragdoll parts for the falling, sitting and standing layouts */
        static const int rowpose[3] = { F_FALL0, F_SIT, F_STAND };
        for (int row = 0; row < 3; row++) for (int fi = 0; fi < 2; fi++) {
            Pose P; frame_pose(rowpose[row], &P); Skel s; skel(&P, &s);
            for (int l = 0; l < P_COUNT; l++) { uint32_t *im = render(&P, l, fi); loff[row * 2 + fi][l] = store(im); free(im); }
            V pts[5] = { s.neck, s.sh[0], s.sh[1], s.hipj[0], s.hipj[1] };
            for (int j = 0; j < 5; j++) { double x = fi ? GW - pts[j].x : pts[j].x; lj[row * 2 + fi][j][0] = S10(x); lj[row * 2 + fi][j][1] = S10(pts[j].y); }
        }
        FILE *o = fopen(argv[1], "w");
        fprintf(o, "/* generated by tools/trey_render.m: Trey's frames, ragdoll parts and joint tables (run-length words, like frames_z.c) */\n#pragma once\n");
        fprintf(o, "static const uint32_t TREY_W[%d] = {", NW);
        for (int i = 0; i < NW; i++) fprintf(o, "%s0x%x,", i % 14 ? "" : "\n", W_[i]);
        fprintf(o, "\n};\nstatic const FrameSet TREY_FS = {\n  .words = %d,\n  .off = {", NW);
        for (int fi = 0; fi < 2; fi++) { fprintf(o, "{"); for (int f = 0; f < FCOUNT; f++) fprintf(o, "%d,", off[fi][f]); fprintf(o, "},"); }
        fprintf(o, "},\n  .head = {");
        for (int fi = 0; fi < 2; fi++) { fprintf(o, "{"); for (int f = 0; f < FCOUNT; f++) fprintf(o, "{%d,%d},", head[fi][f][0], head[fi][f][1]); fprintf(o, "},"); }
        fprintf(o, "},\n  .grab_y10 = 290, .head_r10 = 135, .head_top10 = 150, .half_w = 20,\n  .joint = {");
        for (int fi = 0; fi < 2; fi++) { fprintf(o, "{"); for (int f = 0; f < FCOUNT; f++) { fprintf(o, "{"); for (int k = 0; k < J_COUNT; k++) fprintf(o, "{%d,%d},", jt[fi][f][k][0], jt[fi][f][k][1]); fprintf(o, "},"); } fprintf(o, "},"); }
        fprintf(o, "},\n  .loff = {");
        for (int r = 0; r < 6; r++) { fprintf(o, "{"); for (int l = 0; l < P_COUNT; l++) fprintf(o, "%d,", loff[r][l]); fprintf(o, "},"); }
        fprintf(o, "},\n  .ljoint = {");
        for (int r = 0; r < 6; r++) { fprintf(o, "{"); for (int j = 0; j < 5; j++) fprintf(o, "{%d,%d},", lj[r][j][0], lj[r][j][1]); fprintf(o, "},"); }
        fprintf(o, "},\n  .rigid = 0, .acc_r10 = 135, .acc_top10 = 150, .acc_eye10 = 10,\n};\n");
        fclose(o);
        fprintf(stderr, "%d words\n", NW);
        if (sheet) {
            CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
            CGContextRef c = CGBitmapContextCreate(NULL, PW_ * cols, PH_ * 4, 8, PW_ * cols * 4, cs, kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Little);
            CGContextSetRGBFillColor(c, 0.25, 0.3, 0.4, 1); CGContextFillRect(c, CGRectMake(0, 0, PW_ * cols, PH_ * 4));
            CGDataProviderRef dp = CGDataProviderCreateWithData(NULL, sheet, (size_t)PW_ * cols * PH_ * 4 * 4, NULL);
            CGImageRef im = CGImageCreate(PW_ * cols, PH_ * 4, 8, 32, PW_ * cols * 4, cs, kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Little, dp, NULL, false, kCGRenderingIntentDefault);
            CGContextDrawImage(c, CGRectMake(0, 0, PW_ * cols, PH_ * 4), im);
            CGImageRef out = CGBitmapContextCreateImage(c);
            NSBitmapImageRep *rep = [[NSBitmapImageRep alloc] initWithCGImage:out];
            [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:@(argv[2]) atomically:YES];
        }
    }
    return 0;
}
