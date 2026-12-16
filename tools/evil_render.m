// cuts the head out of art/evil_gotham.png and embeds it with the two sounds into src/evil_data.h
//   clang -fobjc-arc -framework Cocoa tools/evil_render.m -o /tmp/er && /tmp/er   (run from the repo root)
#import <Cocoa/Cocoa.h>
int main(void) { @autoreleasepool {
    const int W = 160, H = 230;                         // head crop: x 140..490, y 0..503 of the 616x595 picture
    const double X0 = 140, Y0 = 0, K = W / 350.0;
    static const double P[][2] = {{168,115},{172,45},{205,4},{425,4},{462,45},{470,110},{466,170},{485,172},{486,225},{470,280},{448,292},{432,350},{420,385},{392,445},{352,484},{312,498},{270,484},{228,440},{192,378},{176,292},{155,278},{143,215},{143,172},{165,167}};
    NSImage *im = [[NSImage alloc] initWithContentsOfFile:@"art/evil_gotham.png"];
    CGImageRef cg = [im CGImageForProposedRect:NULL context:nil hints:nil]; if (!cg) return 1;
    static uint32_t px[160 * 230];
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    CGContextRef g = CGBitmapContextCreate(px, W, H, 8, W * 4, cs, kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Little);
    CGContextSetInterpolationQuality(g, kCGInterpolationHigh);
    for (int i = 0; i < (int)(sizeof P / sizeof P[0]); i++) { double x = (P[i][0] - X0) * K, y = H - (P[i][1] - Y0) * K; if (!i) CGContextMoveToPoint(g, x, y); else CGContextAddLineToPoint(g, x, y); }
    CGContextClosePath(g); CGContextClip(g);
    CGContextDrawImage(g, CGRectMake(-X0 * K, H - (595 - Y0) * K, 616 * K, 595 * K), cg);
    NSMutableString *s = [NSMutableString stringWithFormat:@"/* made by tools/evil_render.m */\n#define EVIL_W %d\n#define EVIL_H %d\nstatic const uint32_t EVIL_PX[%d] = {", W, H, W * H];
    for (int i = 0; i < W * H; i++) [s appendFormat:@"%s0x%x,", i % 16 ? "" : "\n", px[i]];
    [s appendString:@"\n};\n"];
    for (NSArray *a in @[@[@"EVIL_VOICE", @"art/evil_voice.wav"], @[@"EVIL_LASER", @"art/evil_laser.wav"]]) {
        NSData *d = [NSData dataWithContentsOfFile:a[1]]; const unsigned char *b = d.bytes;
        [s appendFormat:@"static const unsigned char %@[%lu] = {", a[0], d.length];
        for (NSUInteger i = 0; i < d.length; i++) [s appendFormat:@"%s%d,", i % 32 ? "" : "\n", b[i]];
        [s appendString:@"\n};\n"];
    }
    return ![s writeToFile:@"src/evil_data.h" atomically:YES encoding:NSUTF8StringEncoding error:nil];
} }
