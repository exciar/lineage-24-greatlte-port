#!/usr/bin/env bash
# apply-patch.sh <git-dir> <patch>...  Apply format-patch files one per commit, keeping author+message.
# Order: git am -3; else fuzzy `patch`; reports ALREADY if the patch is already in the tree.
set -u
dir="$1"; shift
cd "$dir" || exit 2
for p in "$@"; do
  n=$(basename "$p")
  if git am -3 -q "$p" >/tmp/am.log 2>&1; then echo "OK      $n"; continue; fi
  git am --abort >/dev/null 2>&1
  if patch -p1 -R --dry-run -s -f < "$p" >/dev/null 2>&1; then echo "ALREADY $n"; continue; fi
  if patch -p1 --dry-run -s -f -F3 < "$p" >/tmp/patch.log 2>&1; then
    patch -p1 -s -f -F3 --no-backup-if-mismatch < "$p" >/dev/null
    git mailinfo /tmp/msg /tmp/body < "$p" > /tmp/info
    author=$(sed -n 's/^Author: //p' /tmp/info); email=$(sed -n 's/^Email: //p' /tmp/info)
    date=$(sed -n 's/^Date: //p' /tmp/info); subj=$(sed -n 's/^Subject: //p' /tmp/info)
    git add -A
    GIT_AUTHOR_DATE="$date" git commit -q --author="$author <$email>" -m "$subj" -m "$(cat /tmp/msg)" \
      -m "[forward-ported to the Codeberg universal8895 lineage-23.2 tree with fuzz]"
    echo "FUZZED  $n"; continue
  fi
  echo "CONFLICT $n"; head -6 /tmp/patch.log; exit 1
done
