#!/usr/bin/env bash
# build-both.sh [--clean] [--gapps-only]  Build the vanilla (lineage_greatlte) and Google
# (lineage_greatlte_gms: NikGapps Core + Google app with native Circle to Search)
# variants one after the other, verify them and archive each to
# ~/l24/release/<date>-{vanilla,gapps}/ with SHA256SUMS and images.tar.xz.
# --clean removes out/ first (full rebuild; ccache is kept).
# Writes "=== ALL OK" or "=== FAILED: <step>" as the last line of ~/l24/logs/both-latest.log.
set -uo pipefail
SRC=~/l24/src
D=$(TZ=Asia/Manila date +%Y%m%d)  # the date of the owner, UTC would reuse the folder of the day before
OUT=$SRC/out/target/product/greatlte
PART=4508876800
log=~/l24/logs/both-$(date +%Y%m%d-%H%M).log
ln -sfn "$log" ~/l24/logs/both-latest.log
exec >>"$log" 2>&1

fail() { echo "=== FAILED: $*  $(date -u)"; exit 1; }

check_common() {  # KernelSU, Bitmap fix, size
  grep -q '^CONFIG_KSU=y' "$OUT/obj/KERNEL_OBJ/.config" || fail "CONFIG_KSU missing"
  [ -f "$OUT/system/lib64/libhwui.so" ] || fail "libhwui missing"
  [ -d "$OUT/system/vendor/panfrost" ] || [ -n "$(find "$OUT/system/vendor" -path '*panfrost*' -print -quit)" ] \
    || fail "Panfrost payload missing"
  [ -n "$(find "$OUT/system" -path '*PhhIms*' -print -quit)" ] || fail "PhhIms missing"
  sz=$(stat -c %s "$OUT/system.img")
  python3 -c "s=$sz;p=$PART;print(f'system.img {s} / {p} ({s/p*100:.1f}%, free {(p-s)/2**20:.1f} MiB)')"
  [ "$sz" -lt "$PART" ] || fail "system.img too big"
}

archive() {  # $1 = variant name
  local rel=~/l24/release/$D-$1
  rm -rf "$rel"; mkdir -p "$rel"
  mv "$OUT/boot.img" "$OUT/system.img" "$rel/"  # not cp: the disk is nearly full
  (cd "$rel" && sha256sum boot.img system.img > SHA256SUMS && cat SHA256SUMS)
  tar -C "$rel" -cf - boot.img system.img | xz -T0 -3 > "$rel/images.tar.xz"
  ls -l "$rel"
}

echo "=== build-both start $(date -u)  port $(git -C ~/l24/port log --oneline -1)"

clean=0; vanilla=1
for a in "$@"; do
  case "$a" in
    --clean) clean=1 ;;
    --gapps-only) vanilla=0 ;;
    *) fail "unknown option $a" ;;
  esac
done

if [ $clean = 1 ]; then
  echo "=== clean: removing out/"
  rm -rf "$SRC/out" || fail "clean"
fi

if [ $vanilla = 1 ]; then
echo "=== [1/2] vanilla"
WITH_GAPPS=0 ~/l24/port/scripts/build.sh | grep -q '=== BUILD OK' || fail "vanilla build (see build-latest.log)"
check_common
if find "$OUT/system" \( -name 'PrebuiltGmsCore*' -o -name 'Phonesky*' -o -name 'Velvet*' \) | grep -q .; then
  fail "vanilla contains Google apps"
fi
[ -f "$OUT/system/product/etc/sysconfig/contextual_search.xml" ] && fail "vanilla has CTS feature"
echo "OK: vanilla has no Google apps"
archive vanilla
fi

echo "=== [2/2] gapps: installclean"
(cd "$SRC" && source build/envsetup.sh >/dev/null && lunch lineage_greatlte_gms-cp2a-userdebug >/dev/null && m installclean) \
  || fail "installclean"
WITH_GAPPS=1 ~/l24/port/scripts/build.sh | grep -q '=== BUILD OK' || fail "gapps build (see build-latest.log)"
check_common
for f in product/priv-app/PrebuiltGmsCoreVic/PrebuiltGmsCoreVic.apk \
         product/priv-app/Phonesky/Phonesky.apk \
         product/priv-app/Velvet/Velvet.apk \
         product/etc/permissions/com.google.android.googlequicksearchbox.xml \
         product/etc/sysconfig/contextual_search.xml; do
  [ -f "$OUT/system/$f" ] || fail "missing $f"
done
find "$OUT/system" -iname '*gmssystem*' | grep -q . && fail "GMS EROFS APEX present"
grep -q 'ro.opa.eligible_device=true' "$OUT/system/product/etc/build.prop" || fail "ro.opa.eligible_device"
ov=$(find "$OUT/system/product/overlay" -name 'GmsCoreOverlay*.apk' | head -1)
AAPT2=$SRC/prebuilts/sdk/tools/linux/bin/aapt2
for k in config_defaultContextualSearchPackageName config_defaultAssistant; do
  "$AAPT2" dump resources "$ov" | grep -A1 "string/$k\b" | grep -q googlequicksearchbox || fail "overlay $k"
done
found=0
for a in $(find "$OUT/system/product/overlay" -name '*auto_generated_rro_product*.apk'); do
  "$AAPT2" dump resources "$a" | grep -A1 'integer/config_pressOnAssistBehavior\b' | grep -qw 15 && found=1
done
[ $found = 1 ] || fail "Bixby key default is not Circle to Search"
echo "OK: gapps has GMS, Play Store, Google app, CTS feature, overlay and Bixby key default"
archive gapps

echo "=== ALL OK $(date -u)"
