#!/usr/bin/env bash
# Export every local commit (manifest revision..HEAD) of every project as a format-patch series
# into ~/l24/port/patches/<path with / -> _>/, replacing the previous export.
set -eu
out=~/l24/port/patches
rm -rf "$out"; mkdir -p "$out"
cd ~/l24/src
repo forall -c '
  base=$(git rev-parse -q --verify "refs/remotes/m/lineage-24.0" || true)
  [ -n "$base" ] || exit 0
  n=$(git rev-list --count "$base"..HEAD 2>/dev/null || echo 0)
  [ "$n" -gt 0 ] || exit 0
  d='"$out"'/$(echo "$REPO_PATH" | tr / _)
  git format-patch -q --no-signature --zero-commit -o "$d" "$base"..HEAD
  echo "$REPO_PATH: $n"
'

# Leave out co-author lines, only in the message above the diff
find "$out" -name '*.patch' -exec sed -i '1,/^diff --git/{/^Co-Authored-By: /d}' {} +

# The binaries of Google Camera are too big for this repository: only say how to get them back
f=$(ls "$out"/device_samsung_greatlte/*-greatlte-gcam-add-the-package-and-its-libraries-bina.patch 2>/dev/null || true)
if [ -n "$f" ]; then
  rm "$f"
  cat > "${f%.patch}.txt" <<EOF
device/samsung/greatlte/gcam/GCamZGCAM.apk = ZGCAM_7.4_V1.03415.apk (Zoran, celsoazevedo.com)
sha256 $(sha256sum device/samsung/greatlte/gcam/GCamZGCAM.apk | cut -d' ' -f1)
Then: cd device/samsung/greatlte/gcam && mkdir -p lib/arm64 && unzip -j GCamZGCAM.apk 'lib/arm64-v8a/*.so' -d lib/arm64
EOF
fi
