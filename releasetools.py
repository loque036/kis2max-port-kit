# Copyright (C) 2026 The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
"""Kis II Max (MT6572) OTA extensions.

The 8.1 updater writes boot.img to the MediaTek dumchar node /dev/bootimg with
package_extract_file(), which fails on this phone ("I/O error", then fsync
EINVAL) while the script still reports success, leaving the old kernel. Write it
again with dd, which handles the char device.
"""


def FullOTA_InstallEnd(info):
  info.script.Print("Writing boot image with dd...")
  info.script.AppendExtra('package_extract_file("boot.img", "/tmp/boot.img");')
  info.script.AppendExtra(
      'assert(run_program("/sbin/dd", "if=/tmp/boot.img", "of=/dev/bootimg", "bs=4096") == 0);')
  info.script.AppendExtra('delete("/tmp/boot.img");')
