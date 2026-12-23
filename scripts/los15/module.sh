#!/bin/bash
# Build single modules of the kis2max LOS15.1 tree (quick tests). Args: module names.
set -e
cd /src
export USE_CCACHE=1 CCACHE_DIR=/ccache LC_ALL=C
source build/envsetup.sh >/dev/null
lunch lineage_v815w-userdebug >/dev/null
make -j${JOBS:-3} "$@"
