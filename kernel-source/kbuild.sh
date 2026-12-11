#!/bin/bash
# usage: kbuild.sh <project> [variant]   (inside container, tree at /k)
# variant: user (default, as the stock ZTE kernel) or eng.
cd /k
export PATH=/k/prebuilts/gcc/linux-x86/arm/arm-linux-androideabi-4.7/bin:$PATH
export TARGET_PRODUCT=$1
V=${2:-user}
# Neutral build identity in the kernel version string.
export KBUILD_BUILD_USER=builder KBUILD_BUILD_HOST=v815w
chmod +x makeMtk mk 2>/dev/null
O=out/target/product/$1
# ptgen first: the scatter file it writes is needed by a rule that runs in parallel with it
[ -f $O/MT6572_Android_scatter.txt ] || ./makeMtk -o=TARGET_BUILD_VARIANT=$V $1 ptgen > /dev/null 2>&1
./makeMtk -o=-j2,TARGET_BUILD_VARIANT=$V $1 n k > /dev/null 2>&1
# The merged kernel config goes missing after custgen; write it and rebuild the kernel only.
# A user build adds MediaTek's USER overlay: it turns off CONFIG_MT_ENG_BUILD, which gives
# every process all capabilities (and so AT_SECURE on every exec, dropping LD_PRELOAD).
OVL=""
[ "$V" = user ] && OVL=mediatek/config/common/autoconfig/kconfig/USER
mkdir -p $O/obj/CUSTGEN/config/autoconfig
python mediatek/build/tools/config/merge-kconfig.py mediatek/config/mt6572/autoconfig/kconfig/platform \
  mediatek/config/common/autoconfig/kconfig/AEE $OVL mediatek/config/$1/autoconfig/kconfig/project \
  > $O/obj/CUSTGEN/config/autoconfig/kconfig
./makeMtk -o=-j2,TARGET_BUILD_VARIANT=$V $1 r k 2>&1 | tail -12
ls -l $O/kernel_$1.bin 2>/dev/null
