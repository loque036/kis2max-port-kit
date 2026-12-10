#!/system/bin/sh
# zram swap for the 512 MB of RAM. ZTE's KitKat used MediaTek's tiny_mkswap/tiny_swapon, which
# Nougat does not have; toybox's mkswap/swapon do the same. 256 MB of compressed swap (stock used
# 384 MB) is the usual size for a 512 MB phone and costs the two A7 cores less compression work.
echo $((256*1024*1024)) > /sys/block/zram0/disksize
/system/bin/mkswap /dev/block/zram0
/system/bin/swapon /dev/block/zram0
