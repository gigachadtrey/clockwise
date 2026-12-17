/* Is the art really inside the program? Checks the frame blob's CRC and that every character file unpacks to its full size.
 * cc -Isrc tests/art_check.c src/art_blobs.c src/puff.c -o art_check && ./art_check        (the workflow also runs it as WASM) */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "frames.h"
#include "art_list.h"
#include "puff.h"
const unsigned char *cw_blob(int i, unsigned long *len);

int main(void)
{
    uint32_t crc = 0xffffffffu;
    for (unsigned i = 0; i < CW_Z_LEN; i++) { crc ^= cw_z[i]; for (int k = 0; k < 8; k++) crc = crc & 1 ? 0xEDB88320u ^ (crc >> 1) : crc >> 1; }
    int bad = ~crc != CW_Z_CRC;
    printf("frames: %s\n", bad ? "WRONG" : "ok");
#define X(i, NAME, file, l) { unsigned long zl = 0, out = 4ul << 20, used; const unsigned char *z = cw_blob(i, &zl); unsigned char *w = malloc(out); used = zl; \
        int r = puff(w, &out, z, &used); int ok = !r && used == zl && out % 4 == 0 && out > 2000000; bad |= !ok; printf("%s: %lu -> %lu %s\n", file, zl, out, ok ? "ok" : "WRONG"); free(w); }
    ART_LIST(X)
#undef X
    return bad;
}
