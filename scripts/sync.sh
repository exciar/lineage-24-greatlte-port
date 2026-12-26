#!/usr/bin/env bash
# repo sync with retries; logs to ~/l24/logs/sync-<date>.log
set -u
cd ~/l24/src
mkdir -p ~/l24/logs
log=~/l24/logs/sync-$(date +%Y%m%d-%H%M).log
for try in 1 2 3 4 5; do
  echo "=== sync attempt $try $(date -u)" | tee -a "$log"
  if repo sync -c -j8 --no-tags --no-clone-bundle --optimized-fetch --force-sync --fail-fast >>"$log" 2>&1; then
    echo "=== SYNC OK $(date -u)" | tee -a "$log"; exit 0
  fi
  sleep 30
done
echo "=== SYNC FAILED after 5 attempts $(date -u)" | tee -a "$log"; exit 1
