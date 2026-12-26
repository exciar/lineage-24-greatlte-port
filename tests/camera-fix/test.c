#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int slot(char *t, void *h, int *out);
static char o[0x3000]; static int fails;
#define I(x) (*(int *)(o + (x)))
#define CK(c) do { if (!(c)) { fails++; printf("FAIL line %d\n", __LINE__); } } while (0)
static unsigned seed = 7; static unsigned rnd(void) { seed = seed * 1103515245 + 12345; return seed >> 16; }
// live buffers of a stream, 'fl' in flight in FIFO order; every step registers one, sometimes a buffer is replaced
static void run(int live, int depth, int churn, int steps) {
    void **tab = (void **)(o + 0x2a08); memset(o, 0, sizeof o); I(0xc) = 32; I(0x14) = 32; strcpy(o + 0x27ac, "[CAM_ID(0)][PREVIEW_CB_STREAM_BUF]");
    static void *L[80]; static int busy[80]; int fs[8], fb[8], x, r, evict = 0, next = 0x1000; memset(busy, 0, sizeof busy);
    for (int i = 0; i < live; i++) L[i] = (void *)(size_t)(next += 16);
    for (int i = 0; i < 8; i++) fs[i] = fb[i] = -1;
    for (int s = 0; s < steps && !fails; s++) {
        int k = s % depth, b; if (fb[k] >= 0) busy[fb[k]] = 0;
        do b = rnd() % live; while (busy[b]);
        if (churn && rnd() % 100 < (unsigned)churn) L[b] = (void *)(size_t)(next += 16);
        fs[k] = fb[k] = -1; r = slot(o, L[b], &x); CK(!r && x >= 0 && x < 32);
        for (int j = 0; j < depth; j++) CK(fs[j] != x);
        if (tab[x] && tab[x] != L[b]) { evict++; CK(o[0x2a88 + x] == 0); }
        tab[x] = L[b]; o[0x2a88 + x] = 1; fs[k] = x; fb[k] = b; busy[b] = 1;
    }
    CK(!strcmp(o + 0x27ac, "[CAM_ID(0)][PREVIEW_CB_STREAM_BUF]"));
    printf("live %d in flight %d replaced %d%%: %d steps, %d slots reused, %d failures\n", live, depth, churn, steps, evict, fails);
}
int main(void) {
    int x = -9; void **tab = (void **)(o + 0x2a08); I(0xc) = 32; I(0x14) = 32;
    for (int i = 0; i < 32; i++) { CK(!slot(o, (void *)(size_t)(100 + i), &x) && x == 31 - i); tab[x] = (void *)(size_t)(100 + i); o[0x2a88 + x] = 1; }
    for (int i = 0; i < 32; i++) CK(!slot(o, (void *)(size_t)(100 + i), &x) && x == 31 - i);
    CK(!slot(o, (void *)200, &x) && x == 31); x = -9; CK(slot(o, 0, &x) == -22 && x == -9); I(0x28c0) = 1; CK(slot(o, (void *)5, &x) == -22);
    run(28, 6, 0, 100000); run(28, 6, 5, 100000); run(61, 6, 0, 100000); run(61, 8, 20, 100000); run(12, 7, 1, 100000);
    printf("%s\n", fails ? "FAILED" : "PASS"); return !!fails;
}
