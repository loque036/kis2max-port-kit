#!/bin/bash
# LineageOS 15.1 for the ZTE Kis II Max (kis2max). Runs in container kis2max-los15-build-<n>,
# image rom-build:kis2max-los14 (openjdk 8), /hdd/kis2max/los15 -> /src, /hdd/kis2max/ccache -> /ccache,
# the kernel tree (branch oreo) -> /kernel:ro. Start it through /hdd/kis2max/qbuild.sh (build queue).
set -e
step(){ echo "##### [$(date "+%Y-%m-%d %H:%M:%S")] $*"; }
cd /src
export USE_CCACHE=1 CCACHE_DIR=/ccache LC_ALL=C
ccache -M 30G >/dev/null
step "kernel: zImage from the kernel tree"
Z=/kernel/out/target/product/v815w/obj/KERNEL_OBJ/arch/arm/boot/zImage
[ -s "$Z" ] || { echo "no zImage at $Z: build the kernel first"; exit 1; }
mkdir -p device/zte/v815w/prebuilt && cp "$Z" device/zte/v815w/prebuilt/kernel
sha256sum device/zte/v815w/prebuilt/kernel
step "patches"
bash device/zte/v815w/tools/apply-patches.sh | grep -v "already applied" || true
step "envsetup + lunch lineage_v815w-userdebug"
source build/envsetup.sh >/dev/null
lunch lineage_v815w-userdebug
step "installclean (drop stale installed files)"
make installclean
step "build (mka bacon, -j${JOBS:-3})"
# -k during bring-up: one round shows every independent error (KEEP_GOING=0 to stop at the first)
make -j${JOBS:-3} $([ "${KEEP_GOING:-1}" = 1 ] && echo -k) bacon
step "DONE"
ls -l $OUT/lineage-15.1-*.zip $OUT/boot.img
sha256sum $OUT/lineage-15.1-*.zip $OUT/boot.img
