#!/system/bin/sh
# zram swap for the 512 MB of RAM. ZTE's KitKat used MediaTek's tiny_mkswap/tiny_swapon, which
# Nougat does not have; toybox's mkswap/swapon do the same. The stock kernel sizes zram0 itself
# (384 MB, as on KitKat), so there is no disksize to write here.
/system/bin/mkswap /dev/block/zram0
/system/bin/swapon /dev/block/zram0
