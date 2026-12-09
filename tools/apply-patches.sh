#!/bin/bash
# Apply device/zte/v815w/patches/<project path>/*.patch to the source tree.
# Run from the top of the Android tree. Already-applied patches are skipped.
set -e
P=device/zte/v815w/patches
for dir in $(cd "$P" && find . -name '*.patch' -printf '%h\n' | sort -u); do
  proj=${dir#./}
  for p in "$P/$proj"/*.patch; do
    if git -C "$proj" apply --reverse --check "$PWD/$p" 2>/dev/null; then
      echo "already applied: $proj $(basename "$p")"
    else
      git -C "$proj" apply "$PWD/$p"
      echo "applied: $proj $(basename "$p")"
    fi
  done
done
