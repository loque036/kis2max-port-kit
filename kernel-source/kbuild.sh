#!/bin/bash
# usage: kbuild.sh <project>   (inside container, tree at /k)
cd /k
export PATH=/k/prebuilts/gcc/linux-x86/arm/arm-linux-androideabi-4.7/bin:$PATH
export TARGET_PRODUCT=$1
chmod +x makeMtk mk 2>/dev/null
O=out/target/product/$1
# ptgen first: the scatter file it writes is needed by a rule that runs in parallel with it
[ -f $O/MT6572_Android_scatter.txt ] || ./makeMtk $1 ptgen > /dev/null 2>&1
./makeMtk -o=-j2 $1 n k > /dev/null 2>&1
# The merged kernel config goes missing after custgen; write it and rebuild the kernel only.
mkdir -p $O/obj/CUSTGEN/config/autoconfig
python mediatek/build/tools/config/merge-kconfig.py mediatek/config/mt6572/autoconfig/kconfig/platform \
  mediatek/config/common/autoconfig/kconfig/AEE mediatek/config/$1/autoconfig/kconfig/project \
  > $O/obj/CUSTGEN/config/autoconfig/kconfig
./makeMtk -o=-j2 $1 r k 2>&1 | tail -12
ls -l $O/kernel_$1.bin 2>/dev/null
