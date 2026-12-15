/* Test driver for main_macos.m (only with -DCLOCKWISE_TESTHOOK): runs a script of menu commands and
 * writes pictures of what the pets' windows are showing. CLOCKWISE_SHOTS = output folder. */
static void hook_shot(const char *name)
{
    int W = work_r - work_l, H = work_b - work_t;
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    CGContextRef c = CGBitmapContextCreate(NULL, W, H, 8, 0, cs, kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Little);
    CGColorSpaceRelease(cs);
    CGContextSetRGBFillColor(c, 0.25, 0.3, 0.4, 1); CGContextFillRect(c, CGRectMake(0, 0, W, H));
#define PUT(bits, bw, bh, x, y, dw, dh) do { CGImageRef im = image_from_bits(bits, bw, bh); \
    CGContextDrawImage(c, CGRectMake((x) - work_l, H - ((y) - work_t) - (dh), dw, dh), im); CGImageRelease(im); } while (0)
    for (int i = 0; i < MAX_GORE; i++) if (g_gore[i].used) PUT(g_gore[i].bits, g_gore[i].w, g_gore[i].h, g_gore[i].x, g_gore[i].y, g_gore[i].w, g_gore[i].h);
    for (int i = 0; i < WHO_COUNT; i++) { Pet *p = &g_pets[i]; if (p->alive && PW(p)->bits) PUT(PW(p)->bits, PW(p)->w, PW(p)->h, PW(p)->x, PW(p)->y, PW(p)->w, PW(p)->h); }
    for (int i = 0; i < WHO_COUNT; i++) { Pet *p = &g_pets[i]; if (p->alive && p->b_life > 0 && PW(p)->bbits) PUT(PW(p)->bbits, PW(p)->bbw, PW(p)->bbh, PW(p)->bx, PW(p)->by, p->b_w, p->b_h); }
    CGImageRef out = CGBitmapContextCreateImage(c);
    NSBitmapImageRep *rep = [[NSBitmapImageRep alloc] initWithCGImage:out];
    NSString *path = [NSString stringWithFormat:@"%s/%s.png", getenv("CLOCKWISE_SHOTS"), name];
    [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:path atomically:YES];
    CGImageRelease(out); CGContextRelease(c);
    for (int i = 0; i < WHO_COUNT; i++) { Pet *p = &g_pets[i]; if (p->alive) fprintf(stderr, "  %ls st=%d t=%d px=%.0f py=%.0f vy=%.0f frame=%d plat=%lu rb=%d alpha=%d win=%d,%d work=%d..%d\n", CHARS[i].name, p->st, p->st_t, p->px, p->py, p->vy, p->frame, (unsigned long)p->plat, p->rb_on, p->alpha, PW(p)->x, PW(p)->y, p->work_t, p->work_b); }
    for (int i = 0; i < g_nplats; i++) fprintf(stderr, "  plat %lu x%d..%d y%d\n", (unsigned long)g_plats[i].win, g_plats[i].x0, g_plats[i].x1, g_plats[i].y);
    int n = 0, dead = 0; for (int i = 0; i < WHO_COUNT; i++) { n += g_pets[i].alive; dead += g_pets[i].alive && g_pets[i].dead; }
    fprintf(stderr, "[shot %s] alive=%d dead=%d platforms=%d\n", name, n, dead, g_nplats);
}
static void hook_at(double t, void (^b)(void)) { dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(t * 1e9)), dispatch_get_main_queue(), b); }
static void hook_dump_menu(NSMenu *m, int depth)
{
    for (NSMenuItem *it in m.itemArray) {
        if (it.separatorItem) continue;
        fprintf(stderr, "%*s%s\n", depth * 2, "", it.title.UTF8String);
        if (it.submenu && depth < 1) hook_dump_menu(it.submenu, depth + 1);
    }
}
static void hook_sheet(Pet *p, const char *name)       /* the run-time poses of both facings, side by side */
{
    int W = p->fw * XF_COUNT, H = p->fh * 2;
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    CGContextRef c = CGBitmapContextCreate(NULL, W, H, 8, 0, cs, kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Little);
    CGContextSetRGBFillColor(c, 0.25, 0.3, 0.4, 1); CGContextFillRect(c, CGRectMake(0, 0, W, H));
    for (int f = 0; f < 2; f++) for (int k = 0; k < XF_COUNT; k++) {
        CGImageRef im = image_from_bits(p->frm[f][F_COUNT + k], p->fw, p->fh);
        CGContextDrawImage(c, CGRectMake(k * p->fw, H - (f + 1) * p->fh, p->fw, p->fh), im); CGImageRelease(im);
    }
    CGImageRef out = CGBitmapContextCreateImage(c);
    NSBitmapImageRep *rep = [[NSBitmapImageRep alloc] initWithCGImage:out];
    [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:[NSString stringWithFormat:@"%s/%s.png", getenv("CLOCKWISE_SHOTS"), name] atomically:YES];
    CGImageRelease(out); CGContextRelease(c); CGColorSpaceRelease(cs);
}
static void hook_frames(Pet *p, const char *name)       /* every ordinary frame, both facings */
{
    int cols = 13, W = p->fw * cols, H = p->fh * 4;
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    CGContextRef c = CGBitmapContextCreate(NULL, W, H, 8, 0, cs, kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Little);
    CGContextSetRGBFillColor(c, 0.25, 0.3, 0.4, 1); CGContextFillRect(c, CGRectMake(0, 0, W, H));
    for (int f = 0; f < 2; f++) for (int k = 0; k < F_COUNT; k++) {
        CGImageRef im = image_from_bits(p->frm[f][k], p->fw, p->fh);
        CGContextDrawImage(c, CGRectMake((k % cols) * p->fw, H - ((f * 2 + k / cols) + 1) * p->fh, p->fw, p->fh), im); CGImageRelease(im);
    }
    CGImageRef out = CGBitmapContextCreateImage(c);
    NSBitmapImageRep *rep = [[NSBitmapImageRep alloc] initWithCGImage:out];
    [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:[NSString stringWithFormat:@"%s/%s.png", getenv("CLOCKWISE_SHOTS"), name] atomically:YES];
    CGImageRelease(out); CGContextRelease(c); CGColorSpaceRelease(cs);
}
static void hook_rest(void);
static void hook_start(void)
{
    handle_cmd(NULL, IDM_SET + 0);   /* normal gravity for the test */
    if (getenv("CLOCKWISE_TREY")) {
        hook_at(1, ^{ handle_cmd(&g_pets[0], IDM_BRING + (getenv("CLOCKWISE_WHO") ? atoi(getenv("CLOCKWISE_WHO")) : WHO_MAXI)); });
        hook_at(3, ^{ hook_frames(&g_pets[getenv("CLOCKWISE_WHO") ? atoi(getenv("CLOCKWISE_WHO")) : WHO_MAXI], "trey_frames"); hook_shot("trey"); });
        hook_at(4, ^{ handle_cmd(&g_pets[WHO_TREY], IDM_SAY); });
        hook_at(5, ^{ hook_shot("trey2"); [NSApp terminate:nil]; });
        return;
    }
    if (getenv("CLOCKWISE_CG")) {                      /* pointer grab test: 1 swing, 2 carry */
        g_cg_force = atoi(getenv("CLOCKWISE_CG"));
        hook_at(1, ^{ handle_cmd(&g_pets[0], IDM_BRING + 1); });
        hook_at(3, ^{ for (int i = 0; i < WHO_COUNT; i++) if (g_pets[i].alive) { char nm[32]; sprintf(nm, "xf_%d", i); hook_sheet(&g_pets[i], nm); } });
        hook_at(8, ^{ g_cg_next = 0; cursor_warp(work_l + 700, work_b - 330); int ok = try_cgrab(&g_pets[1]); fprintf(stderr, "try_cgrab=%d\n", ok); });
        for (int k = 0; k < 24; k++) hook_at(8.2 + k * 0.5, ^{ int cx, cy; pointer_pos(&cx, &cy); Pet *p = &g_pets[1];
            fprintf(stderr, "t cur=%d,%d st=%d ph=%d cg=%d pet=%.0f,%.0f rb=%d\n", cx, cy, p->st, p->cg_ph, p->cg, p->px, p->py, p->rb_on); if (k == 6) hook_shot("cg"); });
        hook_at(14, ^{ __block int n = 0; NSTimer *t = [NSTimer scheduledTimerWithTimeInterval:1.0/60 repeats:YES block:^(NSTimer *tm) {
            int cx, cy; pointer_pos(&cx, &cy); cursor_warp(cx + ((n / 3) % 2 ? 24 : -24), cy); if (++n > 90) [tm invalidate]; }]; (void)t; });
        hook_at(21, ^{ [NSApp terminate:nil]; });
        return;
    }
    if (getenv("CLOCKWISE_ALL")) {
        hook_at(atof(getenv("CLOCKWISE_ALL")), ^{ bring_all(&g_pets[0]); });
        hook_at(15, ^{ hook_shot("all"); [NSApp terminate:nil]; });
        return;
    }
    hook_at(20, ^{ hook_rest(); });
    for (int i = 1; i < WHO_COUNT; i++) hook_at(2.0 * i, ^{ handle_cmd(&g_pets[0], IDM_BRING + i); });
}
static void hook_rest(void)
{
    hook_at(6, ^{ hook_shot("1_everyone"); hook_dump_menu(build_menu(&g_pets[0]), 0); });
    hook_at(6.2, ^{ for (int i = 0; i < WHO_COUNT; i++) { handle_cmd(&g_pets[i], IDM_ACC + i % ACC_COUNT); handle_cmd(&g_pets[i], IDM_SAY); } });
    hook_at(7, ^{ hook_shot("2_accessories_speech"); });
    hook_at(8, ^{ handle_cmd(NULL, IDM_BIG); handle_cmd(&g_pets[0], IDM_HEAD); });
    hook_at(10, ^{ hook_shot("3_big_teen"); handle_cmd(NULL, IDM_MEDIUM); });
    hook_at(12, ^{ handle_cmd(NULL, IDM_GUN); handle_cmd(NULL, IDM_WEAPON + GUN_SHOTGUN);
        for (int i = 0; i < 3; i++) { Pet *p = &g_pets[i]; double x, y; head_center(p, &x, &y); plat_shot_sound(g_weapon);
            for (int k = 0; k < 3 && !p->dead; k++) shoot_pet(p, (int)x, (int)y + 20); } });
    hook_at(12.3, ^{ hook_shot("4_shot"); });
    hook_at(17, ^{ hook_shot("5_down"); handle_cmd(NULL, IDM_REVIVE_ALL); });
    hook_at(21, ^{ hook_shot("6_revived"); wchar_t path[260]; wcopy(@(getenv("CLOCKWISE_PIC")), path, 260);
        fprintf(stderr, "custom_set=%d\n", custom_set(&g_pets[3], path)); });
    hook_at(22, ^{ hook_shot("7_custom"); int x, y; Pet *p = &g_pets[3]; x = PW(p)->x + PW(p)->w / 2; int hit = 0;
        for (y = PW(p)->y; y < PW(p)->y + PW(p)->h && !hit; y += 2) hit = pet_opaque_at(p, x, y);
        fprintf(stderr, "hit_test=%d\n", hit); });
    hook_at(23, ^{ handle_cmd(NULL, IDM_BYE_ALL); });
}
