#!/usr/bin/env bash
# build.sh [targets...]  Build greatlte (default: bootimage systemimage) and log to ~/l24/logs.
# Writes "=== BUILD OK" or "=== BUILD FAILED" as the last log line.
# DEBUG_ADB=1: build with WITH_ADB_INSECURE=true (adb on from early boot, no auth,
#   ro.debuggable=1, adb root) for bootloop debugging. Never ship such a build.
set -u
cd ~/l24/src
export USE_CCACHE=1 CCACHE_EXEC=/usr/bin/ccache CCACHE_DIR=$HOME/.ccache
if [ "${DEBUG_ADB:-0}" = 1 ]; then export WITH_ADB_INSECURE=true; tag=-debugadb; else unset WITH_ADB_INSECURE; tag=; fi
if [ "${WITH_GAPPS:-0}" = 1 ]; then product=lineage_greatlte_gms; tag=-gapps${tag}; else product=lineage_greatlte; fi
log=~/l24/logs/build-$(date +%Y%m%d-%H%M)${tag}.log
ln -sfn "$log" ~/l24/logs/build-latest.log
targets="${*:-bootimage systemimage}"
{
  echo "=== build $product $targets start $(date -u) WITH_ADB_INSECURE=${WITH_ADB_INSECURE:-}"
  source build/envsetup.sh >/dev/null
  lunch "${product}-cp2a-userdebug"
  if m -j"$(nproc)" $targets; then echo "=== BUILD OK $(date -u)"; else echo "=== BUILD FAILED $(date -u)"; fi
} >"$log" 2>&1
tail -1 "$log"
