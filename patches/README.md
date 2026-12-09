# Source patches

Patches on top of the LineageOS cm-14.1 + TestMT6572 tree, by project path. Apply with
`device/zte/v815w/tools/apply-patches.sh` from the top of the tree after `repo sync`.

- `system/bt/0001`: the TestMT6572 bt fork (2018) predates LineageOS's April 2024 HID fix, which gave
  `bt_interface_t.init` an `is_atv` argument in `hardware/libhardware` and the Bluetooth app. The fork
  now takes the argument and ignores it. The HID connection check from that fix is not ported yet.
