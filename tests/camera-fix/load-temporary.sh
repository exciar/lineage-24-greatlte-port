# loadk5.sh LIB [XML]: temporary (gone after a restart). Removes all earlier bind mounts of this test, then mounts the given files once
C=android.hardware.camera.provider-service_32.samsung; N="nsenter -t 1 -m --"; am force-stop com.samsung.android.scan3d; sleep 1
for i in $(seq 200); do t=$(awk '/\/local\/tmp\/camfix\//{print $5}' /proc/1/mountinfo | tail -1); [ -z "$t" ] && break; $N umount -l "$t" || { echo "umount $t failed"; break; }; done
echo "left $(grep -c /local/tmp/camfix/ /proc/1/mountinfo), original $($N sha256sum /vendor/lib/libexynoscamera3.so | cut -c1-12)"
b(){ chown root:root $1; chmod 644 $1; chcon $($N stat -c %C $2) $1; $N mount --bind $1 $2 && $N mount --make-private $2; echo "$2 $($N sha256sum $2 | cut -c1-12)"; }
[ "$1" = orig ] || b $1 /vendor/lib/libexynoscamera3.so; [ -n "$2" ] && b $2 /vendor/etc/media_profiles_V1_0.xml
[ -n "$3" ] && b $3 /vendor/lib/hw/camera.universal8895.so; kill $(pidof $C); sleep 3; echo "provider $(pidof $C)"
