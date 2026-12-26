# multi.sh n: restart GCam, take n photos in one session, report each one's finish time
P=com.samsung.android.scan3d; T=/data/local/tmp/gv/t4; am force-stop $P; sleep 1; am start -n $P/com.android.camera.CameraLauncher >/dev/null; sleep 7
dumpsys window > /data/local/tmp/gv/w.txt; grep mCurrentFocus /data/local/tmp/gv/w.txt | grep -q scan3d || { echo "GCam not in front"; exit; }
k=1; while [ $k -le $1 ]; do rm -f $T; touch $T; sleep 1; input keyevent KEYCODE_VOLUME_UP; i=0; ok=no; while [ $i -lt 14 ]; do sleep 1; i=$((i+1)); f=$(find /sdcard/DCIM/Camera -newer $T -iname '*.jpg' | tail -1); [ -n "$f" ] && [ "$(tail -c 2 "$f" | xxd -p)" = ffd9 ] && ok=yes && break; done; echo "photo $k $ok ${i}s $f"; [ $ok = no ] && break; k=$((k+1)); done
