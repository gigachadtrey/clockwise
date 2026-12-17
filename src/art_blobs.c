/* The art, taken straight from the binary files at build time (no text copies of it in the repository). Compile from the
 * project root, so the paths below are found. Used by every build except the Windows one, which embeds the same files as
 * resources (res/app.rc, src/main.c). */
#include <stdint.h>
#include "frames.h"
#include "art_list.h"

#if defined(__APPLE__)
#define BLOB(sym, file, len) __asm__(".const_data\n.globl _" #sym "\n_" #sym ":\n.incbin \"" file "\"\n.text\n");
#elif defined(__wasm__)
#define STR_(x) #x
#define STR(x) STR_(x)
#define BLOB(sym, file, len) __asm__(".section .rodata." #sym ",\"\",@\n.globl " #sym "\n" #sym ":\n.incbin \"" file "\"\n.size " #sym ", " STR(len) "\n.text\n");
#else
#define BLOB(sym, file, len) __asm__(".section .rodata\n.globl " #sym "\n" #sym ":\n.incbin \"" file "\"\n.text\n");
#endif

#define X(i, NAME, file, len) BLOB(cw_art_##i, file, len) extern const unsigned char cw_art_##i[];
ART_LIST(X)
#undef X

extern const unsigned char cw_dat[];
#if defined(__wasm__)
__asm__(".section .rodata.cw_dat,\"\",@\n.globl cw_dat\ncw_dat:\n.incbin \"res/Clockwise.dat\"\n.size cw_dat, " STR(CW_DAT_LEN) "\n.text\n");
#else
BLOB(cw_dat, "res/Clockwise.dat", 0)
#endif
const unsigned char *cw_z = cw_dat + 16;            /* past the "CWDAT1" header */

const unsigned char *cw_blob(int i, unsigned long *len)
{
#define X(n, NAME, file, l) if (i == n) { *len = l; return cw_art_##n; }
    ART_LIST(X)
#undef X
    return 0;
}
