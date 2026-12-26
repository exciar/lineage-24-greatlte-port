#!/usr/bin/env bash
# commit-as.sh <git-dir> <patch> <note>  Commit the staged/working changes with the patch's author and message.
set -eu
dir="$1"; p="$2"; note="$3"
cd "$dir"
git mailinfo /tmp/cm-msg /tmp/cm-body < "$p" > /tmp/cm-info
author=$(sed -n 's/^Author: //p' /tmp/cm-info); email=$(sed -n 's/^Email: //p' /tmp/cm-info)
date=$(sed -n 's/^Date: //p' /tmp/cm-info); subj=$(sed -n 's/^Subject: //p' /tmp/cm-info)
git add -A
GIT_AUTHOR_DATE="$date" git commit -q --author="$author <$email>" -m "$subj" -m "$(cat /tmp/cm-msg)" -m "[hand-ported to the Codeberg universal8895 lineage-23.2 tree: $note]"
echo "PORTED  $(basename "$p")"
