# sc2.sh "mode mode ..." : scroll the app drawer the same way with each setting. base | rt (display thread first) | lat (no deep CPU sleep) | rtlat | cpu
D=/data/local/tmp/part; T=$(ps -A -o PID,NAME | awk '$2=="[decon0]"||$2=="decon0"{print $1;exit}'); B=/sys/devices/system/cpu/cpu4/cpufreq/interactive/boost; L=/sys/devices/system/cpu/cpu0/cpufreq/interactive/boost
O=$(chrt -p $T | grep -oE '[0-9]+$'); chrt -p $T | tr '\n' ' '; echo; exec 9>&-
off(){ chrt -o -p $T 0; exec 9>&-; echo 0 > $B; echo 0 > $L; }; trap 'off; dumpsys SurfaceFlinger --timestats -disable >/dev/null; input keyevent KEYCODE_HOME' EXIT INT TERM HUP
pr(){ awk "{print \$41\"/\"\$40}" /proc/$T/stat; }
sf(){ dumpsys SurfaceFlinger 2>/dev/null | grep -iE "total missed frame count" | grep -oE "[0-9]+"; }
case "$(dumpsys window | grep mCurrentFocus)" in *launcher3*) ;; *) echo "another app is open: $(dumpsys window | grep mCurrentFocus)"; exit;; esac
input keyevent KEYCODE_HOME; sleep 0.6; input swipe 720 2300 720 700 150; sleep 1
for m in $1; do off; case $m in rt*) chrt -f -p $T 98;; esac; case $m in *lat) exec 9>/dev/cpu_dma_latency; printf '\001\000\000\000' >&9;; esac; case $m in cpu) echo 1 > $B; echo 1 > $L;; esac
dumpsys gfxinfo com.android.launcher3 reset >/dev/null 2>&1; dumpsys SurfaceFlinger --timestats -clear -enable >/dev/null; a=$(sf)
for i in 1 2 3; do input swipe 720 2200 720 900 700; input swipe 720 900 720 2200 700; done; b=$(sf); dumpsys SurfaceFlinger --timestats -dump > $D/ts.x
P=$(pr); h=$(grep -m1 -A1 'presentToPresent' $D/ts.x | tail -1 | grep -oE '[0-9]+ms=[1-9][0-9]*'); echo "$m pol/prio $P missed $((b-a)) | one refresh $(echo "$h" | awk -F'ms=' '$1<24{s+=$2}END{print s+0}') two $(echo "$h" | awk -F'ms=' '$1>=24&&$1<42{s+=$2}END{print s+0}') more $(echo "$h" | awk -F'ms=' '$1>=42&&$1<100{s+=$2}END{print s+0}') | app $(dumpsys gfxinfo com.android.launcher3 2>/dev/null | grep -m5 -E 'Total frames|Janky frames:|50th perc|90th perc' | sed 's/.*: //' | tr '\n' ' ')"; done
