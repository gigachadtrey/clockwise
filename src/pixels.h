/* Win32-free pixel helpers, shared by the pet and the Linux test harness. */
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static double clampd(double v, double a, double b) { return v < a ? a : v > b ? b : v; }

static void rle_decode(const unsigned int *p, uint32_t *out, int n)
{
    int k = 0;
    while (k < n) {
        unsigned int c = *p++;
        if (c & 0x80000000u) {
            unsigned int len = c & 0x7fffffffu;
            memcpy(out + k, p, len * 4); p += len; k += (int)len;
        } else {
            unsigned int v = *p++;
            for (unsigned int j = 0; j < c; j++) out[k++] = v;
        }
    }
}

typedef struct { int i0, n; float w[48]; } Taps;

static void make_taps(int sn, int dn, Taps *t)
{
    double f = (double)sn / dn, r = f > 1.0 ? f : 1.0;
    for (int d = 0; d < dn; d++) {
        double c = (d + 0.5) * f - 0.5;
        int i0 = (int)floor(c - r) + 1, i1 = (int)ceil(c + r) - 1;
        if (i0 < 0) i0 = 0;
        if (i1 > sn - 1) i1 = sn - 1;
        if (i1 - i0 + 1 > 48) i1 = i0 + 47;
        double sum = 0;
        t[d].i0 = i0; t[d].n = i1 - i0 + 1;
        for (int i = i0; i <= i1; i++) {
            double w = 1.0 - fabs(i - c) / r;
            if (w < 0) w = 0;
            t[d].w[i - i0] = (float)w; sum += w;
        }
        if (sum <= 0) { t[d].n = 1; t[d].i0 = (int)clampd(floor(c + 0.5), 0, sn - 1); t[d].w[0] = 1; sum = 1; }
        for (int i = 0; i < t[d].n; i++) t[d].w[i] /= (float)sum;
    }
}

static uint32_t *scale_img(const uint32_t *src, int sw, int sh, int dw, int dh, const Taps *tx, const Taps *ty)
{
    float *tmp = (float *)malloc(sizeof(float) * 4 * (size_t)dw * sh);
    for (int y = 0; y < sh; y++) {
        const uint32_t *row = src + (size_t)y * sw;
        for (int x = 0; x < dw; x++) {
            float a = 0, r = 0, g = 0, b = 0;
            const Taps *t = &tx[x];
            for (int k = 0; k < t->n; k++) {
                uint32_t p = row[t->i0 + k]; float w = t->w[k];
                a += w * (p >> 24); r += w * ((p >> 16) & 255); g += w * ((p >> 8) & 255); b += w * (p & 255);
            }
            float *o = tmp + 4 * ((size_t)y * dw + x);
            o[0] = a; o[1] = r; o[2] = g; o[3] = b;
        }
    }
    uint32_t *out = (uint32_t *)malloc(4 * (size_t)dw * dh);
    for (int y = 0; y < dh; y++) {
        const Taps *t = &ty[y];
        for (int x = 0; x < dw; x++) {
            float a = 0, r = 0, g = 0, b = 0;
            for (int k = 0; k < t->n; k++) {
                const float *s = tmp + 4 * ((size_t)(t->i0 + k) * dw + x); float w = t->w[k];
                a += w * s[0]; r += w * s[1]; g += w * s[2]; b += w * s[3];
            }
            int A = (int)(a + 0.5f), R = (int)(r + 0.5f), G = (int)(g + 0.5f), B = (int)(b + 0.5f);
            if (A > 255) A = 255; if (A < 0) A = 0;
            if (R > A) R = A; if (G > A) G = A; if (B > A) B = A;
            if (R < 0) R = 0; if (G < 0) G = 0; if (B < 0) B = 0;
            out[(size_t)y * dw + x] = ((uint32_t)A << 24) | ((uint32_t)R << 16) | ((uint32_t)G << 8) | (uint32_t)B;
        }
    }
    free(tmp);
    return out;
}

static float sd_round_rect(float x, float y, float cx, float cy, float hw, float hh, float r)
{
    float qx = fabsf(x - cx) - hw + r, qy = fabsf(y - cy) - hh + r;
    float ox = qx > 0 ? qx : 0, oy = qy > 0 ? qy : 0;
    float in = qx > qy ? qx : qy; if (in > 0) in = 0;
    return sqrtf(ox * ox + oy * oy) + in - r;
}

static float sd_tri(float px_, float py_, float ax, float ay, float bx, float by, float cx, float cy)
{
    float e0x = bx - ax, e0y = by - ay, e1x = cx - bx, e1y = cy - by, e2x = ax - cx, e2y = ay - cy;
    float v0x = px_ - ax, v0y = py_ - ay, v1x = px_ - bx, v1y = py_ - by, v2x = px_ - cx, v2y = py_ - cy;
    float t0 = clampd((v0x * e0x + v0y * e0y) / (e0x * e0x + e0y * e0y), 0, 1);
    float t1 = clampd((v1x * e1x + v1y * e1y) / (e1x * e1x + e1y * e1y), 0, 1);
    float t2 = clampd((v2x * e2x + v2y * e2y) / (e2x * e2x + e2y * e2y), 0, 1);
    float q0x = v0x - e0x * t0, q0y = v0y - e0y * t0;
    float q1x = v1x - e1x * t1, q1y = v1y - e1y * t1;
    float q2x = v2x - e2x * t2, q2y = v2y - e2y * t2;
    float s = (e0x * e2y - e0y * e2x) > 0 ? 1.0f : -1.0f;
    float d0 = q0x * q0x + q0y * q0y, d1 = q1x * q1x + q1y * q1y, d2 = q2x * q2x + q2y * q2y;
    float s0 = s * (v0x * e0y - v0y * e0x), s1 = s * (v1x * e1y - v1y * e1x), s2 = s * (v2x * e2y - v2y * e2x);
    float d = d0 < d1 ? d0 : d1; d = d < d2 ? d : d2;
    float sg = s0 < s1 ? s0 : s1; sg = sg < s2 ? sg : s2;
    return sg > 0 ? -sqrtf(d) : sqrtf(d);   /* negative inside */
}

/* Turn a dark-text-on-white bitmap into an antialiased speech bubble with a tail (premultiplied BGRA). */
static void bubble_shape(uint32_t *bits, int W, int H, int m, int bw, int bh, double k)
{
    float cx = m + bw / 2.0f, cy = m + bh / 2.0f, hwid = bw / 2.0f, hh = bh / 2.0f, rad = (float)(9 * k);
    float border = (float)(1.6 * k);
    float tx = cx, ty0 = m + bh - 2.0f, tw = (float)(6.5 * k), tip = (float)(H - m);
    const float BR = 44, BG = 40, BB = 56;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float sx = x + 0.5f, sy = y + 0.5f;
            float d = sd_round_rect(sx, sy, cx, cy, hwid, hh, rad);
            float dt = sd_tri(sx, sy, tx - tw, ty0, tx + tw * 0.35f, ty0, tx - tw * 0.6f, tip);
            if (dt < d) d = dt;
            float cov = clampd(0.5f - d, 0, 1), inner = clampd(0.5f - (d + border), 0, 1);
            uint32_t p = bits[y * W + x];
            float r = (p >> 16) & 255, g = (p >> 8) & 255, b = p & 255;
            float ring = cov - inner;
            int A = (int)(cov * 255 + 0.5f);
            int R = (int)(inner * r + ring * BR + 0.5f), G = (int)(inner * g + ring * BG + 0.5f), B = (int)(inner * b + ring * BB + 0.5f);
            if (R > A) R = A; if (G > A) G = A; if (B > A) B = A;
            bits[y * W + x] = ((uint32_t)A << 24) | ((uint32_t)R << 16) | ((uint32_t)G << 8) | (uint32_t)B;
        }
}
