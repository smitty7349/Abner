# Play Abner shortcuts

In File Explorer, pin `out\Play Abner` to Quick access. The top shortcut starts the current release. **Previous versions** runs earlier builds. **Version folders** opens each release beside its player guides.

After recording and packaging a side-by-side build, run this optional command from the project root in Windows PowerShell.

```powershell
.\tools\Update-PlayAbner.ps1
```

The helper checks each `out\Abner-vX.Y.Z\Abner.exe` product label and matches the current build against `version.json`. It moves the old launcher into **Previous versions** and verifies every shortcut. A conflicting shortcut stops the update before any changes. Rename the conflicting shortcut if you want to keep it, then run the command again.

Only shortcuts move. Close the game before switching versions. All builds share the same local profiles. [Back up your saves](recovery.md) before opening an older build, and use the matching build for saved operations and films.
