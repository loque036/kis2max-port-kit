# Source patches

Patches on top of the LineageOS cm-14.1 + TestMT6572 tree, by project path. Apply with
`device/zte/v815w/tools/apply-patches.sh` from the top of the tree after `repo sync`.

- `system/bt/0001`: skips the vendor BLE offload features query at controller start-up and reports
  none. This is the only MediaTek change in the TestMT6572 bt fork ("Fix bluetooth", a79814bf). The
  fork itself is 180 commits behind LineageOS (security fixes up to 2024, including the HID backport
  whose API change broke the build), so system/bt stays LineageOS and carries this one hunk.
