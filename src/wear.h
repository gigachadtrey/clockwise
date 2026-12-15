/* Accessory placement (no Windows code): shared by the pet program and the Linux test. */
#pragma once
#include "sprites.h"
#include "frames.h"

/* sprite B point = A moved "up" so rs_blit can turn the accessory to match the head */
static void wear_set_axis(RSprite *w) { w->bx = w->ax; w->by = w->ay - 10; }

/* r/top/eye: head radius, head top above centre, eye line below centre (px).
 * f: facing (-1 left, +1 right). H = head centre, (ux,uy) = head up, N = neck, (dnx,dny) = down the torso. */
static void wear_draw(const RSprite *wear, const int *kind, int n, uint32_t *dst, int dw, int dh, int stride,
                      float r, float top, float eye, float f, float hx, float hy, float ux, float uy,
                      float nx, float ny, float dnx, float dny)
{
    float rx = -uy, ry = ux;
    for (int k = 0; k < n; k++) {
        const RSprite *w = &wear[k];
        if (!w->px) continue;
        float x, y, dx = ux, dy = uy;
        switch (kind[k]) {
        case ACC_TOP:  x = hx + ux * top; y = hy + uy * top; break;
        case ACC_SIDE: x = hx + ux * 0.62f * r - rx * f * 0.7f * r; y = hy + uy * 0.62f * r - ry * f * 0.7f * r; break;
        case ACC_FACE: x = hx - ux * eye + rx * f * 0.06f * r; y = hy - uy * eye + ry * f * 0.06f * r; break;
        case ACC_NECK: x = nx + dnx * 0.55f * r; y = ny + dny * 0.55f * r; dx = -dnx; dy = -dny; break;
        default:       x = hx; y = hy; break;
        }
        rs_blit(dst, dw, dh, stride, w, x, y, dx, dy);
    }
}
