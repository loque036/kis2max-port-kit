#!/system/bin/sh
# zram swap for the 512 MB of RAM. ZTE's KitKat used MediaTek's tiny_mkswap/tiny_swapon, which
# Nougat does not have; toybox's mkswap/swapon do the same. zram0 stays at size 0 unless a size is
# written, but MediaTek's kernel then uses its own 384 MB whatever the value (as on stock KitKat).
echo $((256*1024*1024)) > /sys/block/zram0/disksize
/system/bin/mkswap /dev/block/zram0
/system/bin/swapon /dev/block/zram0
