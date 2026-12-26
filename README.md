# LineageOS 24.0 (Android 17) for the Galaxy Note8 (SM-N950F, greatlte)

Patches, manifests and build scripts for an unofficial LineageOS 24.0 port. It keeps Samsung's
4.4 kernel and forward-ports the universal8895 LineageOS 23.2 trees to Android 17.


## What's added

Compared with plain LineageOS and the trees this port is based on. Numbers were measured on the author's phone.

### Google build only

Not in the releases, because these apps may not be redistributed. The scripts here build it.

| Added | Details |
|---|---|
| **Google Camera built in** | ZGCAM 7.4 as a system app, with a settings file made for the Note8 (`/system/etc/gcam/`, load it once in the camera). HDR+ photos, 1080p and 4K video |
| **Google apps built in** | NikGapps Core 17: Play Store, Play services, contacts and calendar sync |
| **Circle to Search** | Works natively: hold the navigation handle or the home button. The Google app is built in |
| **Bixby key** | A short press starts Circle to Search. Can be changed in Settings -> Buttons |

### Camera and video (both builds)

- **Electronic video stabilization** on top of the optical one, up to 1080p at 30 fps. Off in 4K and slow motion
- **4K video** (3840x2160, 30 fps) with the back camera
- Camera library fixed: no more freeze after one photo, clips no longer start about 3.5 s late, no crash when the camera is closed abruptly
- Recordings no longer stall while the phone writes to storage
- Gallery (Glimpse) opens the photo when its thumbnail is tapped in Google Camera
- Hardware **VP9** decoding works, with about a third of the processor time of software decoding
- Correct **video colours** (BT.709, BT.2020, full range). The stock Mali driver draws every video as BT.601

### Graphics (both builds)

- **Panfrost and PanVK as the default driver** for 64-bit apps: OpenGL ES 3.2 and Vulkan from Mesa, adapted to the Mali-G71 and Samsung's kernel.
  On average 9 to 22 % faster than stock Mali in OpenGL ES and 2 to 3 % in Vulkan, depending on the set of test scenes (drawn off-screen);
  some single scenes are slower
- Shaders fixed for Genshin Impact, which crashed at sign-in, and compiled several times faster when they are large
- Stock Mali stays as the fallback. `panfrost status`, `panfrost gles on|off`, `panfrost vulkan on|off` as root switch between them after a restart.
  If a start with Panfrost doesn't finish, the next one goes back to Mali
- Vulkan of the stock Mali driver works for apps as well (it was missing from the image)

### Speed and battery (both builds)

| Change | Before | After |
|---|---|---|
| Scrolling: missed frames in one app drawer test | 65-72 | 1-5 |
| Seven apps started one after the other | 3.90 s | 3.26 s |
| Processor load when idle with the screen on (endless Wi-Fi signal reports) | 107 % of a core | 32-36 % |
| Compressed swap (zram) | 2.7 GB | 4.2 GB |
| Kernel built for speed (`-O2`): finding and opening files | | 11-17 % faster |

### Desktop mode (both builds)

- Desktop with windows on an external monitor over USB-C (DisplayPort)
- The phone's own screen turns off 15 s after the last touch while the monitor is in use; the power button should wake it
- The display adapter is now built from source and only sends a new picture to the screen that changed. Meant to stop the phone screen from flickering

### System (both builds)

- **KernelSU** in the kernel (does nothing until its manager app is installed)
- **VoLTE and VoWiFi** through PhhIms, depending on the carrier
- App installs from F-Droid and the recent apps screen no longer crash on the 4.4 kernel
- Kernel panic while decoding media fixed (memory requests without a valid heap)

### Not confirmed yet

- Stabilization while walking and the newest white balance in Google Camera still wait for real test shots
- Whether the flicker of the phone screen in desktop mode is gone. The phone also loses about 1 % of battery a minute with a monitor connected
- Play Integrity does not pass
- Very large games can run out of memory (Zenless Zone Zero needs about 5.3 GB)
- 32-bit apps always use stock Mali
- The build without Google apps, which is the one in the releases, has not been run on a phone in this version. The author uses the Google build

## Layout

- `local_manifests/` - extra repositories, on top of the LineageOS 24.0 manifest
- `patches/<project>/` - `git format-patch` series per project (`/` in the path is `_`)
- `scripts/` - sync, patch and build helpers, `scripts/zip/` makes the flashable zip. They expect the sources in `~/l24/src` and this repository in `~/l24/port`
- `notes/` - how the common tree was ported
- `tests/camera-fix/` - source of the camera library patch and the stabilizer, with tests
- `tests/speed/` - what was used to measure scrolling, app starts, idle load and the VP9 decoder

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

Only for the **SM-N950F** (greatlte), with TWRP. The installer of the zip was tested on a PC with test partitions, not in TWRP yet:
keep a way back at hand.

1. Back up **EFS and CPEFS** first and keep the copy off the phone: they hold the IMEI.
2. Copy the zip from the [releases](../../releases) to the phone or a microSD card. Compare its SHA-256.
3. In TWRP: **Install**, pick the zip, swipe. It checks the phone and the files, writes SYSTEM (vendor is inside) and BOOT, and reads both back.
4. Coming from another ROM, or changing between the builds with and without Google apps: **Wipe -> Format Data**. This erases the phone.
   Not needed for an update.
   For Google apps on the released build, flash a package for Android 17 (ARM64) after the ROM, before the first start. Not tested.
   MindTheGapps 17.0.0 does not work: the 4.4 kernel can't mount its Play services.
5. Restart. The first start takes a minute or more.

`scripts/zip/make-zip.py` makes such a zip from the `system.img` and `boot.img` of a build. The normal LineageOS zip does not work here:
its installer stops on TWRP's 4.4 kernel. The builds are signed with test keys.

## Credits

- [CakesTwix](https://github.com/CakesTwix): the [universal8895 trees](https://codeberg.org/universal8895) this port is based on
- [qcom-toolbox](https://github.com/qcom-toolbox): the [Android 17 port for the Galaxy S8](https://github.com/qcom-toolbox/lineage-24-dreamlte-port);
  the patches taken from it keep their author
- [LineageOS](https://github.com/LineageOS), [Mesa](https://mesa3d.org) (Panfrost and PanVK), [acroreiser](https://github.com/acroreiser) (PhhIms),
  [KernelSU](https://github.com/tiann/KernelSU), [NikGapps](https://nikgapps.com), Zoran (ZGCAM)

## License

Each patch is under the license of the project it changes. The Panfrost and PanVK libraries inside the patches are
builds of Mesa (MIT).
