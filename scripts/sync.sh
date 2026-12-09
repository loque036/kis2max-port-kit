#!/bin/bash
# LineageOS 14.1 + TestMT6572 MTK patches for the ZTE Kis II Max (kis2max). Runs in container
# kis2max-los14-sync, image rom-build:kis2max-sync (repo needs python3 >= 3.6), <tree> -> /src.
set -e
step(){ echo "##### [$(date "+%Y-%m-%d %H:%M:%S")] $*"; }
cd /src
git config --global user.name "kis2max builder"; git config --global user.email "builder@localhost"
git config --global color.ui false
step "repo init cm-14.1"
[ -d .repo/manifests ] || repo init --depth=1 -u https://github.com/LineageOS/android.git -b cm-14.1 --no-clone-bundle
step "repo sync"
for i in 1 2 3; do
  repo sync -c --no-tags --no-clone-bundle -j6 --force-sync --optimized-fetch && break
  step "repo sync failed (try $i), retrying"; sleep 30
done
step "git lfs pull (WebView prebuilt, arm only)"
git config --global --add safe.directory "*"
(cd external/chromium-webview/prebuilt/arm && git lfs install --local >/dev/null && git lfs pull)
step "DONE"
du -sh /src
