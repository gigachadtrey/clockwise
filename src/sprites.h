/* Rotated sprite compositing (premultiplied BGRA). Plain C: used by the pet program and the Linux tests. */
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

typedef struct { int w, h; float ax, ay, bx, by; uint32_t *px; } RSprite;   /* anchor A, axis A->B */

/* ---------------------------------------------------------------- drawing */
static inline uint32_t rs_at(const RSprite *s, int x, int y)
{
    if (x < 0 || y < 0 || x >= s->w || y >= s->h) return 0;
    return s->px[y * s->w + x];
}

/* composite sprite s so its anchor A sits at (x, y) and its A->B axis points along (dx, dy) */
static void rs_blit(uint32_t *dst, int dw, int dh, int stride, const RSprite *s, float x, float y, float dx, float dy)
{
    if (!s->px || s->w <= 0) return;
    float th = atan2f(dy, dx) - atan2f(s->by - s->ay, s->bx - s->ax);
    float c = cosf(th), sn = sinf(th);
    float cx[4] = { -s->ax, s->w - s->ax, -s->ax, s->w - s->ax }, cy[4] = { -s->ay, -s->ay, s->h - s->ay, s->h - s->ay };
    float mnx = 1e9f, mny = 1e9f, mxx = -1e9f, mxy = -1e9f;
    for (int k = 0; k < 4; k++) {
        float X = cx[k] * c - cy[k] * sn + x, Y = cx[k] * sn + cy[k] * c + y;
        if (X < mnx) mnx = X; if (X > mxx) mxx = X; if (Y < mny) mny = Y; if (Y > mxy) mxy = Y;
    }
    int x0 = (int)floorf(mnx) - 1, x1 = (int)ceilf(mxx) + 1, y0 = (int)floorf(mny) - 1, y1 = (int)ceilf(mxy) + 1;
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > dw) x1 = dw; if (y1 > dh) y1 = dh;
    for (int py = y0; py < y1; py++) {
        uint32_t *row = dst + (size_t)py * stride;
        float ry = py + 0.5f - y;
        for (int px = x0; px < x1; px++) {
            float rx = px + 0.5f - x;
            float sx = rx * c + ry * sn + s->ax - 0.5f, sy = -rx * sn + ry * c + s->ay - 0.5f;
            if (sx < -1 || sy < -1 || sx > s->w || sy > s->h) continue;
            int ix = (int)floorf(sx), iy = (int)floorf(sy);
            float fx = sx - ix, fy = sy - iy;
            uint32_t p00 = rs_at(s, ix, iy), p10 = rs_at(s, ix + 1, iy), p01 = rs_at(s, ix, iy + 1), p11 = rs_at(s, ix + 1, iy + 1);
            if (!(p00 | p10 | p01 | p11)) continue;
            float w00 = (1 - fx) * (1 - fy), w10 = fx * (1 - fy), w01 = (1 - fx) * fy, w11 = fx * fy;
            float ch[4];
            for (int k = 0; k < 4; k++) {
                int sh = 24 - 8 * k;   /* A R G B */
                ch[k] = w00 * ((p00 >> sh) & 255) + w10 * ((p10 >> sh) & 255) + w01 * ((p01 >> sh) & 255) + w11 * ((p11 >> sh) & 255);
            }
            if (ch[0] < 0.5f) continue;
            uint32_t d = row[px];
            float inv = 1.0f - ch[0] / 255.0f;
            int A = (int)(ch[0] + ((d >> 24) & 255) * inv + 0.5f);
            int Rr = (int)(ch[1] + ((d >> 16) & 255) * inv + 0.5f);
            int G = (int)(ch[2] + ((d >> 8) & 255) * inv + 0.5f);
            int B = (int)(ch[3] + (d & 255) * inv + 0.5f);
            if (A > 255) A = 255; if (Rr > A) Rr = A; if (G > A) G = A; if (B > A) B = A;
            row[px] = ((uint32_t)A << 24) | ((uint32_t)Rr << 16) | ((uint32_t)G << 8) | (uint32_t)B;
        }
    }
}

/* draw the whole ragdoll; (ox, oy) is the screen position of the canvas's top-left pixel */
