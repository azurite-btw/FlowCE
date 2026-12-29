/* Does the Evo take and run an app as large as FlowCE? Code at the start, the middle and the end of the file,
 * filler between, all of it checked in place. The order in the file is that of the names. */
#include "sizetest.h"

static int (*const parts[])(int) = {mid_check, end_check}; /* (addresses, adjusted by the loader) */

static char *put(char *o, const char *s) { while (*s) *o++ = *s++; *o = 0; return o; }
static char *put_u(char *o, u32 v) {
    char t[10]; int n = 0;
    do t[n++] = (char)('0' + v % 10); while (v /= 10);
    while (n) *o++ = t[--n];
    *o = 0;
    return o;
}

/* the loader's four arguments (api/crt0.S): the table, the RAM block, and the heap in it */
__attribute__((section(".text.entry"))) int app_main(AppAPI *api, u32 ram, u32 heap, u32 heap_end) {
    const char *name[] = {"MIDDLE CODE", "END CODE", "FIRST HALF", "SECOND HALF"};
    char t[64];
    int bad = 0, y = 50;
    (void)ram;
    api->clear(0);
    api->draw_text(20, 16, "FLOWCE SIZE TEST", 0xFFFF, 1);
    api->draw_text(20, 32, "CHECKING...", 0x8410, 1);
    api->present();
    const u32 t0 = api->ticks();
    for (int i = 0; i < 4; i++) {
        u32 at = ~0u;
        int ok;
        if (i < 2) {
            volatile int x = 20 + i;                          /* called directly, and through the table */
            const int want = i ? x * 7 + 3 : x * 5 + 1;
            ok = parts[i](x) == want && (i ? end_check(x) : mid_check(x)) == want;
        } else {
            at = i == 2 ? bad_word(fill1, fill1_end, 0x1111u) : bad_word(fill2, fill2_end, 0x2222u);
            ok = at == ~0u;
        }
        char *o = put(put(t, name[i]), ok ? ": OK" : ": FAILED");
        if (at != ~0u) put_u(put(o, " AT WORD "), at);
        bad += !ok;
        api->draw_text(20, y += 16, t, ok ? 0x07E0 : 0xF800, 1);
    }
    const u32 ms = api->ticks() - t0;
    put(put_u(put(t, "FILLER: "), (u32)((fill1_end - fill1) + (fill2_end - fill2)) * 4u), " BYTES");
    api->draw_text(20, y += 24, t, 0xFFFF, 1);
    put(put_u(put(t, "READ IN: "), ms), " MS");
    api->draw_text(20, y += 16, t, 0xFFFF, 1);
    put(put_u(put(t, "FREE RAM: "), heap_end - heap), " BYTES");
    api->draw_text(20, y += 16, t, 0xFFFF, 1);
    api->draw_text(20, y += 24, bad ? "FAILED" : "ALL PARTS OK", bad ? 0xF800 : 0x07E0, 2);
    api->present();
    api->wait_key();
    return 0;
}
