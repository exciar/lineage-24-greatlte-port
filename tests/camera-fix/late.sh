# late.sh wait...: open GCam in video mode, wait N s after the mode is up, press record, hold 6 s, press stop
G=/data/local/tmp/gv; P=com.samsung.android.scan3d; rm -f $G/l0; touch $G/l0
sh $G/setp.sh $G/good_prefs.xml 2>/dev/null
front(){ dumpsys window | grep mCurrentFocus | grep -q scan3d; }
for w in "$@"; do am force-stop $P; sleep 1; am start -n $P/com.android.camera.CameraLauncher >/dev/null; sleep 5; sh $G/tapn.sh 'Switch to Video Camera' >/dev/null; log -t LATE "tapped"; sleep $w; front || { echo "not in front"; continue; }
 log -t LATE "press $w"; input keyevent KEYCODE_VOLUME_UP; log -t LATE "pressed"; sleep 6; log -t LATE "stop"; input keyevent KEYCODE_VOLUME_UP; sleep 4; done
am force-stop $P
for f in $(find /sdcard/DCIM/Camera -newer $G/l0 -type f | sort); do cp $f $G/late_$(basename $f); echo $(basename $f) $(stat -c %s $f); done
