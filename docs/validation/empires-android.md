# Empires 1.19.0 Android preview validation

Local build on Windows x64, 2026-12-27. See the [build and test guide](../../empires/android/README.md) for commands. No Play submission or account changes.

## Passed

- Windows campaign tests with 1,200 worlds, mixed formations, 40 military projects, wrapped maps and save recovery. The Windows Empires quick build compiled. The Android bridge host tests exercised hidden starts, city and research queues, movement, AI turns, save reload, attack confirmation, rejected field results, victory transfer and war.
- Android SDK 36, NDK 28.2.13676358, JDK 17, Gradle 8.13 and AGP 8.13.2. Debug lint reported no issues. Assembled preview, test APK and release bundle. Verified preview with apksigner and zipalign at 16 KiB. Bundletool 1.18.1 validated the unsigned AAB. Both packages contained the expected packed mesh data and ARM64 and x86-64 libraries. All ELF LOAD segments used 16 KiB alignment.
- Installed the preview on a dedicated Android 15 API 35 x86-64 emulator with WHPX, software graphics and a 1080 × 2200 screen. The on-device MapSmoke instrumentation returned PASS for map and field. It dispatches a two-pointer gesture, checks the anchor, pans, resets the atlas, sends forces to A and advances a real sortie to resolution with reinforcements and a fresh restart.
- Manual emulator pass covered portrait and landscape, new world, queues, mixed-tile orders, troop movement into forest, Atlas, end turn, force-stop, update install and Continue. Turn two retained the order, territory, resource totals and construction progress.
- Played a 3D drill through five waves, using post orders, map, focus, automatic command, 4× speed and rotation. The field closed with a 586–59 score. The separate campaign fixture from the host test offered a declaration warning and 75% auto-resolve odds. Field command completed 414–59, transferred hex 255, granted a rank and restored ownership after force-stop and Continue. A desktop trait hint discovered during this run was replaced. Reran the adapter tests, Android lint, packaging, on-device instrumentation and package checks after that change.

## Outstanding

Test on real ARM64 hardware and a range of phone sizes, including sustained GPU load and Android lifecycle interruptions. The live field is transient. Vanguard shares the enlarged Bison mesh. Existing desktop model initializer and indentation warnings and Gradle deprecation notices remain. There is no signed Play release, store listing, user enrollment or production approval.
