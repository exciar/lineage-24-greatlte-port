# LineageOS 24.0 (Android 17) for the Galaxy Note8 (SM-N950F, greatlte)

Unofficial LineageOS 24.0 port: patches, manifests and build scripts. It still runs Samsung's 4.4 kernel. The device side is the
universal8895 LineageOS 23.2 trees, moved up to Android 17.

## What's added

This is what's different from plain LineageOS and from the trees I started with. All numbers are from my own phone.
The parts marked (new) are from 2026-12-28. They're in the patches here, but not in the 2026-12-27 release yet.

### Google build only

I can't redistribute these apps, so they're not in the releases. You can build this variant yourself with the scripts here.

- Google Camera (ZGCAM 7.4) as a system app, with HDR+ photos and 1080p and 4K video. My Note8 settings file is in `/system/etc/gcam/`, load it once in the camera
- NikGapps Core 17: Play Store, Play services, contacts and calendar sync
- Circle to Search. Hold the navigation handle or the home button. It runs natively and the Google app it needs is built in
- A short press on the Bixby key also starts Circle to Search. You can change that in Settings -> Buttons

### Camera and video (both builds)

- Electronic video stabilization on top of the optical one, up to 1080p at 30 fps. It's off in 4K and slow motion
- 4K video (3840x2160, 30 fps) with the back camera
- Fixed the camera library: it froze after one photo, started clips about 3.5 s late and crashed when the camera was closed abruptly
- Recordings no longer stall while the phone writes to storage
- Tapping the thumbnail in Google Camera opens the photo in the gallery (Glimpse)
- Hardware VP9 decoding works and takes about a third of the CPU time of software decoding
- Video colours are correct (BT.709, BT.2020, full range). The stock Mali driver draws every video as BT.601
- (new) HDR10. The screen can report HDR10 to apps (540 nits), and HDR10 video is converted to the normal range by the GPU. The panel's own
  HDR mode isn't used. It's off until `debug.hwc.hdr10` is 1 when the display service starts. I set that at every start with a script in
  `/data/adb/post-fs-data.d` (KernelSU)

### Graphics (both builds)

64-bit apps use Panfrost and PanVK by default: OpenGL ES 3.2 and Vulkan from Mesa, adapted to the Mali-G71 and Samsung's kernel.
Drawing off-screen, it averages 9 to 22 % faster than stock Mali in OpenGL ES and 2 to 3 % faster in Vulkan, depending on which test
scenes you count. A few single scenes are slower.

- Genshin Impact used to crash at sign-in because of its shaders. That's fixed, and large shaders compile several times faster
- (new) Driver v2.0 has the Vulkan features DXVK asks for: Vulkan 1.3, geometry and tessellation shaders, transform feedback, BC1 to BC7
  textures, descriptor indexing and more. It needs about 0.8 µs more CPU time per draw call than the version before. OpenGL ES didn't change
- (new) The GPU runs at up to 764 MHz instead of 546. In my off-screen tests that gave 1.15 to 1.45 times the frames. It holds 764 MHz for about
  9 seconds of full load, then settles at 572 to 683 MHz at 78 °C
- (new) The heat control of the GPU works. It mixed up kHz and MHz and never slowed the GPU down, and it took empty rows of the clock table
  for the fastest step
- Stock Mali is still there as the fallback. Switch as root with `panfrost status`, `panfrost gles on|off` and `panfrost vulkan on|off`, then restart.
  If the phone doesn't finish starting with Panfrost, the next start goes back to Mali
- Apps can use the stock driver's Vulkan too. It was missing from the image

### Speed and battery (both builds)

| Change | Before | After |
|---|---|---|
| Missed frames in one app drawer scrolling test | 65-72 | 1-5 |
| Starting seven apps one after the other | 3.90 s | 3.26 s |
| CPU load when idle with the screen on (endless Wi-Fi signal reports) | 107 % of a core | 32-36 % |
| Compressed swap (zram) | 2.7 GB | 4.2 GB |
| Finding and opening files, with the kernel built for speed (`-O2`) | | 11-17 % faster |

- (new) The 352 MB of memory reserved for the camera is lent out as file cache while the camera is closed
- (new) The kernel can run the little cores at 1794 MHz instead of 1690. That's off, and I haven't tested it. `scripts/make-test-image.py` turns it on in a
  finished `boot.img`

### Desktop mode (both builds)

Plug in a monitor over USB-C (DisplayPort) and you get a desktop with windows. I build the display adapter from source and only send a
new picture to the screen that changed, which should stop the phone screen from flickering.

- (new) Apps pinned to the monitor's taskbar should stay there after a restart. The launcher used to delete the ones that didn't fit the phone's own dock
- (new) The phone's own screen stays on by default now. To turn it off while you use the monitor, set the time in milliseconds:
  `settings put global desktop_built_in_screen_off_timeout 15000`

### System (both builds)

- KernelSU is in the kernel. It does nothing until you install its manager app
- VoLTE and VoWiFi through PhhIms, if your carrier plays along
- Installing apps from F-Droid and opening recent apps no longer crash on the 4.4 kernel
- Fixed a kernel panic while decoding media (memory requests without a valid heap)

### Not working or not confirmed yet

- The released build (no Google apps) hasn't been run on a phone in this version. I use the Google build myself
- 764 MHz is an overclock. Samsung has the step in its tables but gives no voltage for it on my chip, so the patch uses the voltage of another
  grade. It passed my stress tests on one phone, but no real game yet, and yours may not take it. Leave out kernel patch 0013 to stay at 546 MHz
- Driver v2.0 passed my feature tests, but I haven't tried DXVK, a Windows game launcher or a real game with it
- HDR10 with a monitor connected isn't tested, and neither are the pinned taskbar apps after a restart
- I haven't tested the front camera, 4K recording or sleep since lending out the camera memory
- Stabilization while walking and the newest Google Camera white balance still need real test shots
- I don't know yet if the phone screen flicker in desktop mode is gone. With a monitor connected the phone also loses about 1 % of battery a minute
- Play Integrity doesn't pass
- Very large games can run out of memory. Zenless Zone Zero needs about 5.3 GB
- 32-bit apps always use stock Mali

## Layout

- `local_manifests/`: extra repositories on top of the LineageOS 24.0 manifest
- `patches/<project>/`: one `git format-patch` series per project (`/` in the path is `_`)
- `scripts/`: sync, patch and build helpers. They expect the sources in `~/l24/src` and this repository in `~/l24/port`. `scripts/zip/` makes the flashable zip,
  `scripts/make-test-image.py` changes the clocks in a finished `boot.img` without a new build
- `notes/`: how the common tree was ported
- `tests/camera-fix/`: source of the camera library patch and the stabilizer, with tests
- `tests/speed/`: what I used to measure scrolling, app starts, idle load and the VP9 decoder

## Building

```bash
mkdir -p ~/l24/src && cd ~/l24/src
repo init -u https://github.com/LineageOS/android.git -b lineage-24.0 --git-lfs
mkdir -p .repo/local_manifests && cp ~/l24/port/local_manifests/*.xml .repo/local_manifests/
~/l24/port/scripts/sync.sh

# apply the patches, e.g. for frameworks/av, then the same for every directory in patches/
~/l24/port/scripts/apply-patch.sh ~/l24/src/frameworks/av ~/l24/port/patches/frameworks_av/*.patch

~/l24/port/scripts/build.sh                 # without Google apps
~/l24/port/scripts/setup-nikgapps.sh        # once, for the Google variant
WITH_GAPPS=1 ~/l24/port/scripts/build.sh
```

The Google variant also needs the camera app, see the `.txt` file in `patches/device_samsung_greatlte/`.

## Flashing

SM-N950F (greatlte) only, with TWRP. I've only tested the zip's installer on a PC with test partitions, not in TWRP, so keep a way back at hand.

1. Back up **EFS and CPEFS** first and keep the copy off the phone. Your IMEI is in there.
2. Download the zip from the [releases](../../releases), compare its SHA-256 and copy it to the phone or a microSD card.
3. In TWRP, tap Install, pick the zip and swipe. It checks the phone and the files, writes SYSTEM (vendor is inside) and BOOT, then reads both back.
4. Coming from another ROM, or switching between the builds with and without Google apps, use Wipe -> Format Data. **This erases the phone.** You don't need it for an update.
5. Restart. The first start takes a minute or more.

If you want Google apps on the released build, flash a package for Android 17 (ARM64) after the ROM and before the first start. I haven't
tested that. MindTheGapps 17.0.0 doesn't work, because the 4.4 kernel can't mount its Play services.

To make a zip from your own build, run `scripts/zip/make-zip.py` on its `system.img` and `boot.img`. The normal LineageOS zip won't install
here, its installer stops on TWRP's 4.4 kernel. Builds are signed with test keys.

## Credits

- [CakesTwix](https://github.com/CakesTwix) for the [universal8895 trees](https://codeberg.org/universal8895) this port is based on
- [qcom-toolbox](https://github.com/qcom-toolbox) for the [Android 17 port for the Galaxy S8](https://github.com/qcom-toolbox/lineage-24-dreamlte-port).
  The patches I took from it keep their author
- [zenithblue-oss](https://github.com/zenithblue-oss/panvk-kbase-android) for the PanVK patches (MIT) that driver v2.0 builds on
- [LineageOS](https://github.com/LineageOS), [Mesa](https://mesa3d.org) (Panfrost and PanVK), [acroreiser](https://github.com/acroreiser) (PhhIms),
  [KernelSU](https://github.com/tiann/KernelSU), [NikGapps](https://nikgapps.com), Zoran (ZGCAM)

## License

Each patch is under the license of the project it changes. The Panfrost and PanVK libraries inside the patches are
builds of Mesa (MIT).
