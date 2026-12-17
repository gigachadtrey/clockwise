/* Headless test of core.h: a fake 1280x720 desktop with app windows, a scripted cursor, everything rendered
 * to a video with ffmpeg. Speech goes to stdout.   cc -O2 -Isrc tests/test_core.c src/frames_data.c src/art_blobs.c src/puff.c -lm -o /tmp/tc && /tmp/tc /tmp/out.mp4 all */
typedef unsigned long Window;
#include "core.h"

#define SW 1280
#define SH 720
#define WORK_B 680
static uint32_t fb[SH][SW];
typedef struct { Window id; int x0, y0, x1, y1, alive; uint32_t col; } FWin;
static FWin wins[4] = { { 101, 300, 430, 760, 620, 1, 0xe9ebef }, { 102, 820, 260, 1180, 520, 1, 0xdfe6ee } };
static int nwins = 2;
static int g_cx = 640, g_cy = 300;
static int g_quit_flag;
typedef struct { uint32_t *buf; int w, h, x, y, alpha; } Shot;
static Shot g_img[WHO_COUNT];
static Blood g_blood;
static uint32_t g_blood_bits[WORK_B * SW];
static int g_said_frame;

static int win_rect(Window w, int *x0, int *yt, int *x1, int *yb)
{
    for (int i = 0; i < nwins; i++) if (wins[i].id == w && wins[i].alive) { *x0 = wins[i].x0; *yt = wins[i].y0; *x1 = wins[i].x1; *yb = wins[i].y1; return 1; }
    return 0;
}
static void pointer_pos(int *x, int *y) { *x = g_cx; *y = g_cy; }
static void plat_present(Pet *p, const uint32_t *bits, int W, int H, int x, int y, int alpha)
{
    Shot *s = &g_img[p->who];
    s->buf = (uint32_t *)realloc(s->buf, (size_t)W * H * 4); memcpy(s->buf, bits, (size_t)W * H * 4);
    s->w = W; s->h = H; s->x = x; s->y = y; s->alpha = alpha;
}
static void plat_move(Pet *p, int x, int y) { g_img[p->who].x = x; g_img[p->who].y = y; }
static void plat_say(Pet *p, const wchar_t *text, int ticks)
{
    printf("[%5.2fs] %-17ls %ls\n", g_frame / 60.0, CHARS[p->who].name, text);
    p->b_life = ticks; g_said_frame = g_frame;
}
static void plat_bubble_place(Pet *p) { (void)p; }
static void plat_bubble_hide(Pet *p) { (void)p; }
static void plat_pet_create(Pet *p) { (void)p; }
static void plat_pet_destroy(Pet *p) { free(g_img[p->who].buf); memset(&g_img[p->who], 0, sizeof(Shot)); }
static void plat_pet_monitor(Pet *p) { p->work_l = 0; p->work_t = 0; p->work_r = SW; p->work_b = WORK_B; p->dpi_k = 1; p->mon_l = 0; p->mon_t = 0; p->mon_r = SW; p->mon_b = SH; }
static Blood *plat_blood(Pet *p, float *ox, float *oy) { (void)p; *ox = 0; *oy = 0; return &g_blood; }
static void plat_blood_release(Pet *p) { bl_release(&g_blood, p); }
static void plat_blood_clear(void) { bl_clear(&g_blood); }
static void plat_shot_sound(int weapon) { (void)weapon; }
static uint32_t *plat_load_image(const wchar_t *path, int *w, int *h) { (void)path; (void)w; (void)h; return NULL; }
static int ini_get(const wchar_t *sec, const wchar_t *key, int def) { (void)sec; (void)key; return def; }
static void ini_put(const wchar_t *sec, const wchar_t *key, int v) { (void)sec; (void)key; (void)v; }
static void ini_gets(const wchar_t *sec, const wchar_t *key, wchar_t *out, int cap) { (void)sec; (void)key; (void)cap; out[0] = 0; }
static void ini_puts(const wchar_t *sec, const wchar_t *key, const wchar_t *v) { (void)sec; (void)key; (void)v; }
static void plat_quit(void) { g_quit_flag = 1; }
static void refresh_plats(void)
{
    plats_begin();
    for (int i = nwins - 1; i >= 0; i--) if (wins[i].alive) plats_window(wins[i].id, wins[i].x0, wins[i].y0, wins[i].x1, wins[i].y1, 1);
}

static void blend(const uint32_t *src, int stride, int w, int h, int ox, int oy, int alpha)
{
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        int X = ox + x, Y = oy + y; if (X < 0 || Y < 0 || X >= SW || Y >= SH) continue;
        uint32_t p = src[(size_t)y * stride + x]; int a = (p >> 24) * alpha / 255; if (!a) continue;
        uint32_t d = fb[Y][X];
        int r = ((p >> 16) & 255) * alpha / 255 + ((d >> 16) & 255) * (255 - a) / 255;
        int g = ((p >> 8) & 255) * alpha / 255 + ((d >> 8) & 255) * (255 - a) / 255;
        int b = (p & 255) * alpha / 255 + (d & 255) * (255 - a) / 255;
        fb[Y][X] = ((uint32_t)(r > 255 ? 255 : r) << 16) | ((uint32_t)(g > 255 ? 255 : g) << 8) | (uint32_t)(b > 255 ? 255 : b);
    }
}

static void compose(void)
{
    for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) {
        int g = 52 + y * 14 / SH;
        fb[y][x] = y >= WORK_B ? 0x1d1f26 : (uint32_t)(((g + 6) << 16) | ((g + 18) << 8) | (g + 40));
    }
    for (int i = 0; i < nwins; i++) {
        if (!wins[i].alive) continue;
        for (int y = wins[i].y0; y < wins[i].y1 && y < SH; y++) for (int x = wins[i].x0; x < wins[i].x1; x++)
            if (x >= 0 && x < SW && y >= 0) fb[y][x] = y < wins[i].y0 + 30 ? 0xc9ced8 : wins[i].col;
    }
    blend(g_blood_bits, SW, SW, WORK_B, 0, 0, 255);
    for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive && g_img[i].buf) blend(g_img[i].buf, g_img[i].w, g_img[i].w, g_img[i].h, g_img[i].x, g_img[i].y, g_img[i].alpha);
    for (int dy = -5; dy <= 5; dy++) for (int dx = -5; dx <= 5; dx++)                /* the cursor */
        if ((dx == 0 || dy == 0) && g_cx + dx >= 0 && g_cx + dx < SW && g_cy + dy >= 0 && g_cy + dy < SH) fb[g_cy + dy][g_cx + dx] = 0xffff40;
}

static Pet *P(int who) { return &g_pets[who]; }
static void press(Pet *p, int x, int y) { g_cx = x; g_cy = y; p->pressed = 1; p->down_x = x; p->down_y = y; begin_drag(p); }
static void release(Pet *p) { if (p->dragging) end_drag(p); p->pressed = 0; }

int main(int argc, char **argv)
{
    const char *out = argc > 1 ? argv[1] : "/tmp/core.mp4";
    const char *scenario = argc > 2 ? argv[2] : "all";
    srand(7); bl_seed_state = 12345;
    work_r = SW; work_b = WORK_B;
    core_init();
    g_size = SIZE_MEDIUM;
    bl_init(&g_blood, SW, WORK_B, 1.0f);
    refresh_plats();
    spawn(WHO_CLOCKWISE, NULL);
    char cmd[512];
    snprintf(cmd, sizeof cmd, "ffmpeg -loglevel error -y -f rawvideo -pix_fmt bgr0 -s %dx%d -r 60 -i - -c:v libx264 -preset veryfast -crf 24 -pix_fmt yuv420p %s", SW, SH, out);
    FILE *ff = popen(cmd, "w");
    double acc_tick = 0;
    int total = !strcmp(scenario, "hang") ? 60 * 14 : !strcmp(scenario, "new") ? 60 * 14 : 60 * 26;
    for (int f = 0; f < total && !g_quit_flag; f++) {
        double t = f / 60.0;
        /* ---------------- the script */
        if (f == 30) { spawn(WHO_CCW, P(WHO_CLOCKWISE)); spawn(WHO_MINA, P(WHO_CLOCKWISE)); spawn(WHO_YOTTSU, P(WHO_CLOCKWISE)); }
        if (!strcmp(scenario, "new")) {
            if (f == 40) for (int w = WHO_BRANDON; w < WHO_COUNT; w++) spawn(w, P(WHO_CLOCKWISE));
            if (f == 300) { Pet *p = P(WHO_CICI); double hx, hy; head_center(p, &hx, &hy); press(p, (int)hx, (int)hy); }
            if (f > 300 && f < 340) { g_cx += 14; g_cy -= 9; }
            if (f == 340) release(P(WHO_CICI));
            if (f == 500) { g_weapon = GUN_PISTOL; set_gun(1); }
            if (f == 540) { Pet *p = P(WHO_ELIA); double hx, hy; head_center(p, &hx, &hy); shoot_pet(p, hx, hy + 30 * p->s); }
            if (f == 600) { Pet *p = P(WHO_NONAME); double hx, hy; head_center(p, &hx, &hy); g_weapon = GUN_SHOTGUN; shoot_pet(p, hx, hy); }
            if (f == 640) { Pet *p = P(WHO_GABRIELLE); double hx, hy; head_center(p, &hx, &hy); g_weapon = GUN_PISTOL; shoot_pet(p, hx, hy + 40 * p->s); }
            if (f == 700) { Pet *p = P(WHO_BRANDON); p->acc[SLOT_HEAD] = 2; p->acc[SLOT_FACE] = 11; acc_rebuild(p); }
            if (f == 230 || f == 420 || f == 620 || f == 760) { char fn[64]; snprintf(fn, sizeof fn, "/tmp/new_%04d.ppm", f); compose(); FILE *fo = fopen(fn, "wb"); fprintf(fo, "P6 %d %d 255\n", SW, SH); for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) { uint32_t c = fb[y][x]; fputc(c >> 16, fo); fputc((c >> 8) & 255, fo); fputc(c & 255, fo); } fclose(fo); }
        } else
        if (f == 60) { P(WHO_CLOCKWISE)->acc[SLOT_HEAD] = 0; P(WHO_CLOCKWISE)->acc[SLOT_NECK] = ACC_COUNT - 2; acc_rebuild(P(WHO_CLOCKWISE)); }
        if (!strcmp(scenario, "all") || !strcmp(scenario, "throw")) {
            if (f == 150) { Pet *p = P(WHO_CLOCKWISE); double hx, hy; head_center(p, &hx, &hy); press(p, (int)hx, (int)hy); }
            if (f > 150 && f < 200) { g_cx = 640 + (int)(260 * cos((f - 150) * 0.16)); g_cy = 250 + (int)(140 * sin((f - 150) * 0.16)); }
            if (f == 200) release(P(WHO_CLOCKWISE));
        }
        if (!strcmp(scenario, "hang")) {
            if (f == 200) { Pet *p = P(WHO_YOTTSU); p->px = 1000; set_state(p, ST_STAND, 400); printf("hang try: %d\n", try_hang(p)); }
            if (f == 200) { Pet *p = P(WHO_CCW); p->px = 520; p->py = 430; attach_plat(p, 101); set_state(p, ST_STAND, 400); printf("edge try: %d plat=%lu\n", try_edge(p), (unsigned long)p->plat); }
            if (f == 500) { Pet *p = P(WHO_CLOCKWISE); double hx, hy; head_center(p, &hx, &hy); press(p, (int)p->px, (int)(p->py - 60)); }
            if (f > 500 && f < 540) { g_cy -= 4; }
            if (f == 760) release(P(WHO_CLOCKWISE));
            if (f % 30 == 0) printf("  f%d YO %s hp=%d | CC %s | CW %s hang_phase=%d limbs=%d\n", f, st_names[P(WHO_YOTTSU)->st], P(WHO_YOTTSU)->hang_phase, st_names[P(WHO_CCW)->st], st_names[P(WHO_CLOCKWISE)->st], P(WHO_CLOCKWISE)->hang_phase, P(WHO_CLOCKWISE)->limbs);
            if (f == 330 || f == 420 || f == 700) { char fn[64]; snprintf(fn, sizeof fn, "/tmp/hang_%04d.ppm", f); compose(); FILE *fo = fopen(fn, "wb"); fprintf(fo, "P6 %d %d 255\n", SW, SH); for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) { uint32_t c = fb[y][x]; fputc(c >> 16, fo); fputc((c >> 8) & 255, fo); fputc(c & 255, fo); } fclose(fo); }
        } else
        if (f == 330) { Pet *p = P(WHO_YOTTSU); if (on_ground(p)) { if (!try_hang(p)) printf("[%5.2fs] (no hang candidate)\n", t); } }
        if (strcmp(scenario, "hang") && f == 420) { Pet *p = P(WHO_CCW); if (on_ground(p)) { if (!try_jump(p)) printf("[%5.2fs] (no jump)\n", t); } }
        if (f == 520) { wins[0].x0 += 0; }
        if (f >= 560 && f < 600) { wins[1].x0 += 6; wins[1].x1 += 6; }                       /* drag a window with someone on it */
        if (!strcmp(scenario, "all") || !strcmp(scenario, "gun")) {
            if (f == 700) { g_weapon = GUN_PISTOL; set_gun(1); }
            if (f == 760) { Pet *p = P(WHO_MINA); double hx, hy; head_center(p, &hx, &hy); shoot_pet(p, hx, hy + 30 * p->s); }
            if (f >= 820 && f < 900 && f % 6 == 0) { Pet *p = P(WHO_CCW); double hx, hy; head_center(p, &hx, &hy); g_weapon = GUN_MACHINE; shoot_pet(p, hx + 2, hy + 35 * p->s); }
            if (f == 960) { g_weapon = GUN_SHOTGUN; Pet *p = P(WHO_CLOCKWISE); double hx, hy; head_center(p, &hx, &hy); shoot_pet(p, hx, hy + 20 * p->s); }
            if (f == 1300) handle_cmd(P(WHO_CCW), IDM_REVIVE);
        }
        /* ---------------- one frame, like the real loop */
        acc_tick += FRAME_DT * 1000.0;
        int legacy = 0, refreshed = 0;
        if (acc_tick >= TICK_MS) { acc_tick -= TICK_MS; legacy = 1; }
        if (legacy) { refreshed = (++g_tick % 2) == 0; if (refreshed) refresh_plats(); }
        core_frame(legacy, refreshed);
        if (legacy) { bl_step(&g_blood, NULL, 0); int rc[4]; bl_draw(&g_blood, g_blood_bits, rc); }
        compose();
        fwrite(fb, 4, SW * SH, ff);
        if (f % 120 == 0) {
            printf("  -- t=%4.1fs", t);
            static const char *ab[] = { "CW", "CC", "MI", "YO", "BR", "GA", "CI", "EL", "NN" };
            for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive) printf(" | %s %s%s%s", ab[i], st_names[g_pets[i].st], g_pets[i].limbs ? "+L" : "", g_pets[i].dead ? " DEAD" : "");
            printf("\n");
        }
        if (f == 210 || f == 380 || f == 800 || f == 1000 || f == 1250 || f == 1500) {
            char fn[64]; snprintf(fn, sizeof fn, "/tmp/core_%04d.ppm", f);
            FILE *fo = fopen(fn, "wb"); fprintf(fo, "P6 %d %d 255\n", SW, SH);
            for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) { uint32_t c = fb[y][x]; fputc(c >> 16, fo); fputc((c >> 8) & 255, fo); fputc(c & 255, fo); }
            fclose(fo);
        }
    }
    pclose(ff);
    return 0;
}
