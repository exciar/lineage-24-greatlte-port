# Camera fixes for the Note8 (GCam)

All of it is in the ROM from the build of 2026-12-26 on. Use these files to change something or to try it without flashing.

| File | What it is |
|---|---|
| `slot.c`, `caves.S`, `patch.py`, `build.sh` | Patch for the 32-bit `/vendor/lib/libexynoscamera3.so` (original `4149f431...`, result `38596dc1...` = `libexynoscamera3-fixed.so`). `patch.py original slot.bin caves.bin output`. |
| `media_profiles_V1_0.xml` | Adds 3840x2160 for the back camera. Read when Android's interface starts. |
| `stabilizer/` | Electronic video stabilization in the camera wrapper (`device/samsung/universal8895-common/hardware/camera`). `test.cpp` runs it on a raw NV21 clip on a PC. |
| `Note8-Pixel4.xml` | GCam settings: `/sdcard/GCam/Configs7/`, in the Google ROM also `/system/etc/gcam/`. |
| `load-temporary.sh LIB [XML] [WRAPPER]` | Phone, root: mounts the given files over the ones of the ROM until the next restart (`orig` = the ROM's library). |
| `multi.sh N`, `late.sh SECONDS...`, `crash.sh N`, `mp4g.py FILES` | Tests: N photos in a row, clips recorded some seconds after a mode change, N abrupt exits, frame counts and gaps of clips. |

What the library patch does:

1. `getIndexByHandle`: reuses the buffer slot registered longest ago. The original never frees one of its 32 slots, so GCam's preview stopped after one photo.
2. RAW buffers are given back at once on a flush. Android waited 5 s for them on every change of mode, so clips started late.
3. Late results of deleted streams are skipped. They crashed the camera service when the camera was closed abruptly.
4. The YUV size table has 3840x2160 in place of 2880x2160.

Buffer flags: this driver uses an older numbering (`0x66`). A flag added with `|=` gives `0x77`, which gralloc takes for uncached memory (10 ms instead of 0.6 ms to read a frame). Replace the CPU bits instead.
