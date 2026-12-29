# Abner Empires for Android

This is the 1.19.0 offline preview of Empires. One player can face up to three computer opponents or play with a computer ally. Android 8.0 or newer, a 64-bit ARM or x86 processor and OpenGL ES 2 are required.

## Try the preview

Copy the file ending in `-preview.apk` from `out/Abner-Empires-v1.19.0-Android` to the phone. Open it in Files, approve the install for that source if prompted, then turn that source permission off again. Keep the app installed to retain its campaign. The preview has its own app ID and local development signature. An update over the preview requires that same signature.

- **New campaign** lets you cycle the world size, climate, opponents and difficulty. Starting over replaces the single local save after confirmation. Continue returns to the last completed order. The preview has no account, online play, backup, cross-device sync or Windows save import.
- **The map** supports dragging, pinch zoom, double taps and Atlas. Tap a tile, then Orders. A second single tap on an already selected tile also opens its actions. Pick City, Forces or Civilians on mixed tiles. To move, choose the order and tap the destination. Cancel exits targeting.
- **Build, Train and Research** show available choices first and explain locked ones. Build and Train share five places in each city's queue. Research has a separate queue. Tap a queued item to remove it. Cities can automate workers.
- **Menu** opens diplomacy, policy, victory progress, the journal and the field guide. Exploration reveals other nations. End turn lets the computer players act.
- **An assault on defended land** offers automatic resolution or 3D field command after walls are breached. The odds shown are for automatic resolution. Playing the field commits the result when you return after the battle. A withdrawal or a process restart before commitment leaves the previous campaign intact. There is no mid-battle save.

## Field command

Try **3D battle drill** at the title screen. Blue is yours. Ground troops capture A, B and C. Each scoring post adds one point per second. Destroy the enemy HQ or lead at four minutes. The defender holds a tie. Five waves deploy over three minutes. The drill is independent of the saved campaign.

- Tap a blue unit to select it. With one selected, tap it again to select its type. All and Idle select groups. Tap a letter to contest a post, the ground to move or an identified enemy to attack.
- Drag and pinch to look around. Map fits the battlefield and Focus centers your selection. Double-tap to switch between the field and a close view.
- Use Repair to regroup at the depot, Stop to halt orders or Auto to let the field commander direct your army. A manual command takes control again. Switch between 1×, 2× and 4×. Backgrounding the app pauses a live fight.

## Build and test

The Gradle project lives in this folder. Use JDK 17, Gradle 8.13 (wrapper included), Android SDK platform 36, Build Tools 36.0.0, NDK 28.2.13676358, CMake 3.22.1 and Python 3. Set JAVA_HOME and ANDROID_HOME. The mesh packer uses the Python standard library. Pass `-Ppython=python3` to Gradle if needed.

From the repository root on Windows run the following.

```powershell
.\empires\android\test-host.cmd
.\empires\android\gradlew.bat -p empires/android :app:lintDebug :app:assembleDebugAndroidTest
.\empires\android\package.ps1
```

The host adapter check uses MSVC. On the original build PC the packaging script can also discover the isolated toolchain in `%LOCALAPPDATA%\AbnerAndroid` when ANDROID_HOME is unset. The script verifies the preview signature and ZIP alignment before copying both packages and SHA-256 sums into the versioned output directory.

On a dedicated test emulator with adb on PATH, run the following. Use the correct emulator serial when more than one device is present.

```powershell
adb -e install -r empires/android/app/build/outputs/apk/debug/app-debug.apk
adb -e install -r empires/android/app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
adb -e shell am instrument -w org.abner.empires.preview.test/org.abner.empires.MapSmoke
```

Expect `map=PASS` and `field=PASS`. See the [validation record](../../docs/validation/empires-android.md).

## Before Play internal testing

The APK is debug-signed as `org.abner.empires.preview`. The unsigned AAB uses the proposed Play ID `org.abner.empires` with version code 1. Confirm the permanent ID before first upload. The two apps have separate saves. Uninstalling the preview removes its local data.

The account owner must [register and verify a Play developer account](https://support.google.com/googleplay/android-developer/answer/6112435). Use a privately held upload key and Android Studio's signed app bundle workflow, enroll the app in Play App Signing, and configure [internal testing](https://support.google.com/googleplay/android-developer/answer/9845334). Keep key material and credentials outside the repository. Send the opt-in link only after the owner approves the tester list and release. Future uploads must increase the version code. Check [closed testing requirements for personal accounts](https://support.google.com/googleplay/android-developer/answer/14151465) before requesting production access.
