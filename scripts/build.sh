#!/bin/bash
# LineageOS 14.1 for the ZTE Kis II Max (kis2max). Runs in container kis2max-los14-build-<n>,
# image rom-build:kis2max-los14, <tree> -> /src, <ccache> -> /ccache.
# MODE=lunch only checks the product config; default builds the flashable zip (mka bacon).
set -e
step(){ echo "##### [$(date "+%Y-%m-%d %H:%M:%S")] $*"; }
cd /src
export USE_CCACHE=1 CCACHE_DIR=/ccache LC_ALL=C
ccache -M 30G >/dev/null
export ANDROID_JACK_VM_ARGS="-Dfile.encoding=UTF-8 -XX:+TieredCompilation -Xmx4g"
step "envsetup + lunch lineage_v815w-userdebug"
source build/envsetup.sh >/dev/null
lunch lineage_v815w-userdebug
if [ "$MODE" = lunch ]; then step "DONE (lunch only)"; exit 0; fi
step "build (mka bacon, -j${JOBS:-4})"
make -j${JOBS:-4} bacon
step "DONE"
ls -l $OUT/lineage-14.1-*.zip $OUT/boot.img
sha256sum $OUT/lineage-14.1-*.zip $OUT/boot.img
