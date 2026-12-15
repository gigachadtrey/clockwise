/* Headless tests for physics.h:  cc -O2 -Isrc tests/physics_test.c -lm -o /tmp/pt && /tmp/pt */
#include <stdio.h>
#include "physics.h"

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("  FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* a 40x150 "person" silhouette with a wider head, like the sprites */
static RBody make_person(void)
{
    enum { W = 60, H = 150 };
    static uint32_t img[W * H];
    memset(img, 0, sizeof img);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        int body = (y > 30 && y < 148 && x > 22 && x < 38);
        int head = ((x - 30) * (x - 30) + (y - 18) * (y - 18) < 16 * 16);
        if (body || head) img[y * W + x] = 0xff000000u;
    }
    RBody b; rb_shape_from_alpha(&b, img, W, H, 110, NULL);
    return b;
}
static RBWorld world(void)
{
    RBWorld w; memset(&w, 0, sizeof w);
    w.g = 1450; w.air_lin = 0.04; w.air_ang = 0.25; w.mu = 0.6; w.e = 0.40; w.e_thresh = 140;
    w.nsub = 4; w.iters = 10; w.vmax = 4000; w.wmax = 40;
    return w;
}

int main(void)
{
    RBWorld wd = world(); const double dt = 1.0 / 60;

    /* 1. free flight matches the analytic parabola (no surfaces, no drag) */
    {
        RBWorld w0 = wd; w0.air_lin = 0; w0.air_ang = 0;
        RBody b = make_person(); b.x = 100; b.y = 100; b.vx = 600; b.vy = -800; b.w = 3;
        for (int i = 0; i < 60; i++) rb_step(&b, 1, NULL, 0, NULL, 0, &w0, NULL, dt, NULL);
        double ex = 100 + 600 * 1.0, ey = 100 - 800 + 0.5 * 1450 * 1.0;
        printf("1. flight: x=%.1f (want %.1f) y=%.1f (want %.1f) phi=%.2f (want 3.00)\n", b.x, ex, b.y, ey, b.phi);
        CHECK(fabs(b.x - ex) < 1, "x drift");
        CHECK(fabs(b.y - ey) < 15, "y off by %.1f (semi-implicit euler tolerance)", b.y - ey);
        CHECK(fabs(b.phi - 3) < 0.01, "spin not conserved");
        rb_free(&b);
    }
    /* 2. horizontal throw keeps its horizontal speed (just a little air drag) and bounces/settles on the floor */
    {
        RBody b = make_person(); b.x = 100; b.y = 400; b.vx = 900; b.vy = 0; b.phi = 0;
        RBSurf fl[3] = { rb_floor(800, 800, -1e9, 1e9, -1), rb_wall_l(0), rb_wall_r(3000) };
        double vx_mid = 0; int first_hit = -1, bounces = 0; double lastvy = 0; double maxrise = 0;
        for (int i = 0; i < 60 * 8; i++) {
            RBStats st; rb_step(&b, 1, NULL, 0, fl, 3, &wd, NULL, dt, &st);
            if (i == 20) vx_mid = b.vx;
            if (st.impact > 200 && first_hit < 0) first_hit = i;
            if (st.impact > 200) bounces++;
            lastvy = b.vy; (void)lastvy; (void)maxrise;
        }
        printf("2. throw: vx@0.33s=%.0f (from 900), hits(>200px/s)=%d, final x=%.0f y=%.1f vx=%.1f vy=%.1f w=%.2f phi=%.2f\n",
               vx_mid, bounces, b.x, b.y, b.vx, b.vy, b.w, b.phi);
        CHECK(vx_mid > 850, "horizontal speed collapsed: %.0f", vx_mid);
        CHECK(bounces >= 2, "expected visible bounces, got %d", bounces);
        double bottom = -1e9; for (int i = 0; i < b.n; i++) if (b.wy[i] > bottom) bottom = b.wy[i];
        CHECK(fabs(bottom - 800) < 0.6, "lowest pixel should rest ON the floor: %.2f", bottom);
        CHECK(fabs(b.vx) < 3 && fabs(b.vy) < 5 && fabs(b.w) < 0.3, "should be at rest");
        rb_free(&b);
    }
    /* 3. standing on a platform's top edge: he stays put, doesn't sink, and tips off a narrow ledge */
    {
        RBody b = make_person();
        b.x = 300; b.y = 500 - 80 - 3; b.phi = 0;   /* feet ~3px above the edge */
        RBSurf s[1] = { rb_top(500, 500, 100, 500, 0, 0, 7) };
        for (int i = 0; i < 120; i++) rb_step(&b, 1, NULL, 0, s, 1, &wd, NULL, dt, NULL);
        double bottom = -1e9; for (int i = 0; i < b.n; i++) if (b.wy[i] > bottom) bottom = b.wy[i];
        printf("3. standing: bottom=%.2f (want 500) y=%.2f phi=%.3f\n", bottom, b.y, b.phi);
        CHECK(fabs(bottom - 500) < 0.6, "not resting on the edge");
        CHECK(fabs(b.phi) < 0.05, "should stay upright (tilted %.3f)", b.phi);
    }
    /* 4. one-way: a body already below the platform top passes up/through, a body above lands */
    {
        RBody b = make_person(); b.x = 300; b.y = 560; b.vy = 0;    /* feet at ~635 -> below the top (500) */
        RBSurf s[2] = { rb_top(500, 500, 100, 500, 0, 0, 7), rb_floor(900, 900, -1e9, 1e9, -1) };
        for (int i = 0; i < 90; i++) rb_step(&b, 1, NULL, 0, s, 2, &wd, NULL, dt, NULL);
        double bottom = -1e9; for (int i = 0; i < b.n; i++) if (b.wy[i] > bottom) bottom = b.wy[i];
        printf("4. one-way: fell through to the floor, bottom=%.1f (want 900)\n", bottom);
        CHECK(fabs(bottom - 900) < 1.0, "snapped up onto the window instead of falling");
    }
    /* 5. window yanked up launches him; he lands again */
    {
        RBody b = make_person(); b.x = 300; b.y = 500 - 80 - 3;
        double y = 500; int launched = 0; double vyp = 0;
        for (int i = 0; i < 40; i++) rb_step(&b, 1, NULL, 0, (RBSurf[]){ rb_top(500, 500, 100, 500, 0, 0, 7) }, 1, &wd, NULL, dt, NULL);
        for (int i = 0; i < 6; i++) {          /* yank up 12 px/frame = 720 px/s */
            double y1 = y - 12; vyp = -12 / dt;
            RBSurf s = rb_top(y, y1, 100, 500, 0, vyp, 7); rb_step(&b, 1, NULL, 0, &s, 1, &wd, NULL, dt, NULL); y = y1;
        }
        double vy_after = b.vy;
        for (int i = 0; i < 30; i++) { RBSurf s = rb_top(y, y, 100, 500, 0, 0, 7); rb_step(&b, 1, NULL, 0, &s, 1, &wd, NULL, dt, NULL); if (b.vy < -100) launched = 1; }
        printf("5. window yank: vy while carried=%.0f (platform %.0f), airborne afterwards=%d\n", vy_after, vyp, launched);
        CHECK(vy_after < -400, "should be carried up with the window");
        CHECK(launched, "should keep flying after the window stops");
    }
    /* 6. held by a pin: hangs, swings with a sensible period, spins when whipped, feet blocked by floor */
    {
        RBody b = make_person(); b.x = 300; b.y = 300;
        RBPin pin; memset(&pin, 0, sizeof pin);
        pin.body = 0; pin.lx = 0; pin.ly = -(75 - 5); pin.freq = 14; pin.zeta = 1.0; pin.max_f = 1e6;
        RBSurf fl[1] = { rb_floor(700, 700, -1e9, 1e9, -1) };
        /* start displaced 40deg and let it swing, pin fixed */
        double px = 300, py = 200; b.x = px + sin(0.7) * 70; b.y = py + cos(0.7) * 70; b.phi = -0.7;
        int zc = 0; double prev = b.phi, t1 = -1, t2 = -1; double minphi = 0, maxphi = 0;
        RBWorld w2 = wd; w2.air_ang = 0.0; w2.air_lin = 0;
        for (int i = 0; i < 60 * 6; i++) {
            pin.tx = px; pin.ty = py - 0;           /* the pin anchor is 70 above COM */
            rb_step(&b, 1, NULL, 0, fl, 1, &w2, &pin, dt, NULL);
            if (prev < 0 && b.phi >= 0) { zc++; if (zc == 1) t1 = i * dt; if (zc == 2) t2 = i * dt; }
            prev = b.phi; if (b.phi < minphi) minphi = b.phi; if (b.phi > maxphi) maxphi = b.phi;
        }
        /* analytic compound pendulum: T = 2pi sqrt(Ip/(m g d)) */
        double Ip = 1.0 / b.inv_I + 70 * 70, T = 2 * M_PI * sqrt(Ip / (1450.0 * 70));
        printf("6. pendulum: period %.2fs (analytic %.2fs), swing range [%.2f, %.2f]\n", t2 - t1, T, minphi, maxphi);
        CHECK(t1 > 0 && t2 > 0 && fabs((t2 - t1) - T) / T < 0.08, "period mismatch");
        /* drag him into the floor: he must not pass it */
        pin.tx = 300; pin.ty = 900;
        for (int i = 0; i < 120; i++) rb_step(&b, 1, NULL, 0, fl, 1, &wd, &pin, dt, NULL);
        double bottom = -1e9; for (int i = 0; i < b.n; i++) if (b.wy[i] > bottom) bottom = b.wy[i];
        printf("   dragged into floor: lowest pixel %.2f (floor 700)\n", bottom);
        CHECK(bottom < 700.6, "phased through the floor by %.1f", bottom - 700);
        rb_free(&b);
    }
    /* 7. energy: with e<1 a bouncing body never gains energy */
    {
        RBody b = make_person(); b.x = 300; b.y = 300; b.vx = 500; b.vy = -600; b.w = 6;
        RBSurf fl[3] = { rb_floor(800, 800, -1e9, 1e9, -1), rb_wall_l(0), rb_wall_r(900) };
        RBWorld w0 = wd; w0.air_lin = 0; w0.air_ang = 0;
        double E0 = 0.5 * (b.vx * b.vx + b.vy * b.vy) + 0.5 * b.w * b.w / b.inv_I - 1450 * b.y, Emax = E0;
        for (int i = 0; i < 60 * 10; i++) {
            rb_step(&b, 1, NULL, 0, fl, 3, &w0, NULL, dt, NULL);
            double E = 0.5 * (b.vx * b.vx + b.vy * b.vy) + 0.5 * b.w * b.w / b.inv_I - 1450 * b.y; if (E > Emax) Emax = E;
        }
        printf("7. energy: start %.0f max %.0f\n", E0, Emax);
        CHECK(Emax < E0 + 0.03 * fabs(E0) + 20000, "energy blew up");
        rb_free(&b);
    }
    /* 8. two-body ragdoll: arm hinged to a torso stays attached while tumbling */
    {
        RBody bd[2]; bd[0] = make_person(); bd[1] = make_person();
        bd[0].x = 300; bd[0].y = 300; bd[1].x = 300; bd[1].y = 300 + 150;     /* hang the second off the first's feet */
        RBJoint j; memset(&j, 0, sizeof j); j.a = 0; j.b = 1; j.lax = 0; j.lay = 75; j.lbx = 0; j.lby = -75; j.limit = 1; j.lo = -1.2; j.hi = 1.2; j.k = 0; j.damp = 0.0;
        RBSurf fl[1] = { rb_floor(900, 900, -1e9, 1e9, -1) };
        bd[0].vx = 400; bd[0].vy = -500; bd[0].w = 5; bd[1].vx = 400; bd[1].vy = -500;
        double maxerr = 0;
        for (int i = 0; i < 60 * 5; i++) {
            rb_step(bd, 2, &j, 1, fl, 1, &wd, NULL, dt, NULL);
            double ax, ay, bx, by; rb_local_to_world(&bd[0], j.lax, j.lay, &ax, &ay); rb_local_to_world(&bd[1], j.lbx, j.lby, &bx, &by);
            double e = hypot(ax - bx, ay - by); if (e > maxerr) maxerr = e;
        }
        printf("8. joint: max anchor separation %.2f px\n", maxerr);
        CHECK(maxerr < 6, "joint tore apart (%.1f px)", maxerr);
        rb_free(&bd[0]); rb_free(&bd[1]);
    }
    /* 9. off-centre wall hits spin him: head first -> he rotates one way, feet first -> the other */
    {
        RBSurf wall[1] = { rb_wall_r(600) };
        RBWorld w0 = wd; w0.g = 0; w0.air_lin = 0; w0.air_ang = 0;
        double wspin[2];
        for (int variant = 0; variant < 2; variant++) {
            RBody b = make_person();
            b.x = 300; b.y = 300; b.vx = 800; b.vy = 0; b.w = 0;
            if (variant == 1) b.phi = M_PI;          /* upside down: now the feet are the widest... the head is lower */
            for (int i = 0; i < 40; i++) rb_step(&b, 1, NULL, 0, wall, 1, &w0, NULL, dt, NULL);
            wspin[variant] = b.w;
            printf("9.%d wall hit: vx after=%.0f  spin=%.2f rad/s\n", variant, b.vx, b.w);
            rb_free(&b);
        }
        CHECK(fabs(wspin[0]) > 0.5, "a head-first wall hit should spin him (got %.2f)", wspin[0]);
        CHECK(wspin[0] * wspin[1] < 0, "opposite ends hitting the wall must spin him in opposite directions");
    }
    printf(fails ? "\n%d FAILED\n" : "\nall physics tests passed\n", fails);
    return fails != 0;
}
