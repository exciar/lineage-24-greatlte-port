// Replacement for ServiceExynosCameraBufferManager::getIndexByHandle (Samsung libexynoscamera3.so).
// The original gives every new buffer handle one of 32 slots and never frees one, so the camera freezes once a
// stream has seen more than 32 buffers. When no slot is empty, this one reuses the slot registered longest ago.
// The HAL never holds more than 6 buffers of a stream; the oldest of 32 slots is at least 31 registrations back.
// Ages live in the last 32 bytes of the manager's 256-byte name field (names are short, the rest is zero).
#define I(o) (*(int *)(t + (o)))
int slot(char *t, void *h, int *out) {
    int base = I(0x28c0), n = I(0x0c), alloc = I(0x14), i, end, pick = -1, old = -1, max = -1;
    void **tab = (void **)(t + 0x2a08);
    unsigned char *age = (unsigned char *)t + 0x288c;
    if (!h || base < 0 || base + n > 32) return -22;
    if (alloc < n) n = alloc;
    end = base + n;
    for (i = base; i < end; i++) {
        if (age[i] < 255) age[i]++;
        if (tab[i] == h) pick = i | 64;
        else if (!tab[i] && pick < 64) pick = i;
        if (age[i] > max) { max = age[i]; old = i; }
    }
    if (pick < 0) {
        if (max < 16) return -22;
        pick = old; t[0x2a88 + old] = 0;
    }
    pick &= 63; age[pick] = 0; *out = pick; return 0;
}
