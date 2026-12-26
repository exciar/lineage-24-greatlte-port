A="com.android.settings/.Settings org.lineageos.glimpse/.MainActivity com.android.deskclock/.DeskClock com.android.contacts/.activities.PeopleActivity com.android.dialer/.main.impl.MainActivity org.lineageos.etar/com.android.calendar.AllInOneActivity com.android.calculator2/.Calculator"
P=/vendor/etc/powerhint.json; Q=/data/local/tmp/part/powerhint.json; N="nsenter -t 1 -m --"
mode(){ $N umount $P 2>/dev/null; if [ $1 = new ]; then $N mount --bind $Q $P 2>/dev/null; fi; kill $(pidof android.hardware.power-service.pixel-libperfmgr); sleep 3; [ -n "$(pidof android.hardware.power-service.pixel-libperfmgr)" ] || start vendor.power-hal-aidl; }
sed '/"PowerHint": "LAUNCH"/,/}/ s/"1937000"/"2314000"/' $P > $Q; chmod 644 $Q; chcon $(stat -c %C $P) $Q; diff $P $Q
for a in $A; do am start -S -W -n $a >/dev/null 2>&1; sleep 0.5; done
for r in 1 2 3; do for m in old new; do mode $m; o=""; for a in $A; do input keyevent KEYCODE_HOME; sleep 0.7; am force-stop ${a%%/*}; sleep 0.3; t=$(am start -S -W -n $a 2>/dev/null | sed -n 's/TotalTime: //p'); o="$o $t"; done; echo "$m$o"; done; done
mode old; input keyevent KEYCODE_HOME; cat /sys/class/thermal/thermal_zone0/temp; dumpsys battery | grep -E "temperature|level: "
