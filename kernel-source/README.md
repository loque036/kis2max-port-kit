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
- **Build:** `kbuild.sh v815w` inside the `rom-build:kis2max` container, tree mounted at `/k`.

| Part | State |
|---|---|
| Builds | yes |
| Boots | not tested yet |
| Other panels (ILI9806E AZET, HX8379A TXD/JT) | not added |
| Cameras (GC2035, GC2145, OV2685, AT2250, SP0A19, GC0329) | not added; sources exist in public MediaTek trees |
