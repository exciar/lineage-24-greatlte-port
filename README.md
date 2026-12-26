# LineageOS 24.0 (Android 17) for the Galaxy Note8 (SM-N950F, greatlte)

Patches, manifests and build scripts for an unofficial LineageOS 24.0 port. It keeps Samsung's
4.4 kernel and forward-ports the universal8895 LineageOS 23.2 trees to Android 17.

**Status: runs on the author's phone. Personal project, use at your own risk.** No images are published here.

## What is in it

- **Graphics:** Mesa Panfrost (OpenGL ES 3.2) and PanVK (Vulkan) for the Mali-G71 as the default driver for 64-bit apps.
  The stock Mali driver stays in the ROM as the fallback and for 32-bit apps.
- **Display:** compositing starts 4 ms after the refresh, so Android 17 no longer skips a third of the frames while scrolling
- **Camera:** fixes in the camera library, electronic video stabilization, 4K video
- **Video:** hardware VP9, playback with Panfrost
- **Desktop mode** on an external DisplayPort monitor (USB-C)
- **VoLTE / VoWiFi** through the open-source PhhIms; whether it registers depends on the carrier
- **KernelSU** in the kernel
- **Tuning:** kernel built with `-O2`, 80 % zram, full clock when apps start, no more endless Wi-Fi signal reports
- **Google variant** (optional): NikGapps Core 17, Circle to Search on the Bixby key, Google Camera 7.4 (ZGCAM).
  The apps are not in this repository.

Known limits: Panfrost is 64-bit only, Play Integrity does not pass, and the desktop mode still has open issues
(the phone screen can flicker while a monitor is connected).

## Layout

- `local_manifests/` - extra repositories, on top of the LineageOS 24.0 manifest
- `patches/<project>/` - `git format-patch` series per project (`/` in the path is `_`)
- `scripts/` - sync, patch and build helpers. They expect the sources in `~/l24/src` and this repository in `~/l24/port`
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

Back up **EFS and CPEFS** first and keep the copy off the phone: they hold the IMEI.
There is no flashable zip and no separate vendor image. In TWRP, write `system.img` to SYSTEM (it is a sparse image) and
`boot.img` to BOOT. Coming from another ROM, or changing between the variants with and without Google apps, needs
**Format Data**, which erases the phone.

## Credits

- [CakesTwix](https://github.com/CakesTwix): the [universal8895 trees](https://codeberg.org/universal8895) this port is based on
- [qcom-toolbox](https://github.com/qcom-toolbox): the [Android 17 port for the Galaxy S8](https://github.com/qcom-toolbox/lineage-24-dreamlte-port);
  the patches taken from it keep their author
- [LineageOS](https://github.com/LineageOS), [Mesa](https://mesa3d.org) (Panfrost and PanVK), [acroreiser](https://github.com/acroreiser) (PhhIms),
  [KernelSU](https://github.com/tiann/KernelSU), [NikGapps](https://nikgapps.com), Zoran (ZGCAM)

## License

Each patch is under the license of the project it changes. The Panfrost and PanVK libraries inside the patches are
builds of Mesa (MIT).
