C=/sys/devices/system/cpu/cpu4/cpufreq; cd /data/local/tmp/part; chmod 755 kb; uname -v; echo 1703000 > $C/scaling_max_freq; echo 1703000 > $C/scaling_min_freq
for i in 1 2 3; do timeout 25 taskset 40 ./kb > kb.$i < /dev/null; killall kb 2>/dev/null; done; echo 741000 > $C/scaling_min_freq; echo 2314000 > $C/scaling_max_freq
paste kb.1 kb.2 kb.3 2>/dev/null || cat kb.1 kb.2 kb.3; cat /sys/class/thermal/thermal_zone0/temp $C/scaling_max_freq
