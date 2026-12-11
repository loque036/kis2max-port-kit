# Kernel from source (work in progress)

The ROM still ships ZTE's prebuilt stock kernel (`../kernel`). This folder holds the work toward a
kernel built from source, needed for Android 8.1 Go.

- **Donor tree:** [Intelinsidecom/kernel_ckt72_w_kk-mt6572](https://github.com/Intelinsidecom/kernel_ckt72_w_kk-mt6572)
  (GPL-2.0; Linux 3.4.67, MT6572 KitKat, Doro Liberto 820 Mini), commit `ee6267f0`.
- **Patch:** `0001-v815w-ZTE-Kis-II-Max-kernel-project.patch` adds a `v815w` project (copied from the
  donor's `ckt72_w_kk`) with the Kis II Max hardware, all read from the stock kernel and the
  running phone:
  - panel `ili9806e_wvga_dsi_vdo_v815w_txd` (timings and command tables from the stock driver);
  - pin setup from the phone's live GPIO table; hand-made DCT headers (`MTK_DRVGEN_SUPPORT=no`);
  - FT5206 touch on I2C 1 with the Back/Home/Menu key zones, VGP1 power;
  - STK3x1x light/proximity on EINT 4 with the stock levels; KXTJ2-1009 accelerometer, direction 3.
- **Patch:** `0002-v815w-the-six-stock-camera-sensors.patch` (apply after 0001) adds the six camera
  sensors the stock kernel has (GC2145 MIPI, GC0329, GC2035 MIPI, AT2250, OV2685 MIPI, SP0A19) and
  ZTE's camera power code. Both come from the ZTE MT6572 project `ztenj72_we_72_kk` in
  [cerg2010cerg2010/android_kernel_highscreen_ZeraF](https://github.com/cerg2010cerg2010/android_kernel_highscreen_ZeraF)
  (GPL, commit `e2d9fbd`). The stock camera HAL picks a driver by its place in the kernel's sensor
  list, so the list keeps the stock IDs, names and order. Pins match the stock kernel: 87/88 main,
  89/90 front, GPIO58 camera LDO enable.
- **Patch 0003:** the display. The donor runs the display engine in "decouple" mode (the
  composer writes each frame to memory, the display DMA reads it back); the stock Kis kernel
  feeds the panel straight from the composer. `MTK_LCA_RAM_OPTIMIZE=yes` (MediaTek's low-RAM
  setting) turns decouple off, and in direct link the display DMA now leaves the frame height
  at 0 with FIFO_CON 0x01000010, as the stock kernel does. Found by comparing the display
  registers of both kernels. Without it the panel never got a frame and the display hang
  detector crashed the kernel after about 45 s, which looked like a boot stuck on the logo.
- **Patch 0004:** kernel version 3.4.67, as stock (the donor added an `EXTRAVERSION` tag).
- **Patch 0005:** the Wi-Fi hotspot no longer crashes when a Wi-Fi 6 device joins. Those devices
  send information element 255; the driver's table has an entry for it with no handler and
  called it anyway (the stock kernel has the same bug; ROM builds patch the stock kernel with
  `tools/patch-stock-kernel.py`). Builds; not tested on this kernel yet.
- **Build:** `kbuild.sh v815w` inside the `rom-build:kis2max` container, tree mounted at `/k`.
  It builds the **user** variant, as ZTE did: MediaTek's `USER` config overlay turns off
  `CONFIG_MT_ENG_BUILD`. An eng kernel gives every process all capabilities, so every program
  start is marked secure (`AT_SECURE`) and Android drops `LD_PRELOAD`: the MediaTek shims
  never load and the camera and media services crash. It also sets a neutral build user/host.

| Part | State |
|---|---|
| Builds | yes (user variant) |
| Boots | yes, to Android in about 2 minutes (tested 2026-12-11 with build 25) |
| Display | works: 60 fps, no frame-sync errors |
| Wi-Fi | connects |
| Accelerometer, light, proximity | listed and reporting |
| Camera | back camera works (preview and photos), same picture as the stock kernel |
| Modem | boots (baseband version reported); calls untested, no SIM in the test phone |
| GPS, Bluetooth, FM | devices present; untested |
| Audio | HAL loads; sound untested |
| Touch, keys | input devices present; untested (needs someone at the phone) |
| Deep sleep, battery life | untested |
| Other panels (ILI9806E AZET, HX8379A TXD/JT) | not added |
| adb serial | changes to the chip's own ID instead of `0123456789ABCDEF` |

The ROM still ships the stock kernel until this one is tested at the phone.
