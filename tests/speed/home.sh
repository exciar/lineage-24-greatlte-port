# home.sh : swipe the home screen sideways and open/close the app drawer, print frame spacing
D=/data/local/tmp/part; trap 'dumpsys SurfaceFlinger --timestats -disable >/dev/null; input keyevent KEYCODE_HOME' EXIT INT TERM HUP
case "$(dumpsys window | grep mCurrentFocus)" in *launcher3*) ;; *) echo "another app is open: $(dumpsys window | grep mCurrentFocus)"; exit;; esac
dumpsys SurfaceFlinger | grep -m1 "SF phase"
for m in side drawer side drawer; do input keyevent KEYCODE_HOME; sleep 0.8; dumpsys gfxinfo com.android.launcher3 reset >/dev/null 2>&1; dumpsys SurfaceFlinger --timestats -clear -enable >/dev/null
for i in 1 2 3; do case $m in side) input swipe 1150 1300 250 1300 400; input swipe 250 1300 1150 1300 400;; drawer) input swipe 720 2300 720 800 300; sleep 0.3; input swipe 720 900 720 2500 300; sleep 0.3;; esac; done; dumpsys SurfaceFlinger --timestats -dump > $D/ts.x
h=$(grep -m1 -A1 'presentToPresent' $D/ts.x | tail -1 | grep -oE '[0-9]+ms=[1-9][0-9]*'); echo "$m one refresh $(echo "$h" | awk -F'ms=' '$1<24{s+=$2}END{print s+0}') two $(echo "$h" | awk -F'ms=' '$1>=24&&$1<42{s+=$2}END{print s+0}') more $(echo "$h" | awk -F'ms=' '$1>=42&&$1<100{s+=$2}END{print s+0}') | app $(dumpsys gfxinfo com.android.launcher3 2>/dev/null | grep -m5 -E 'Total frames|Janky frames:|50th perc|90th perc' | sed 's/.*: //' | tr '\n' ' ')"; done
