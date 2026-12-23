# Install, update and recover Abner

Use the Windows x64 portable ZIP. Keep the original ZIP, its matching `.zip.sha256` file, [Abner-Setup.ps1](../../tools/Abner-Setup.ps1) and a known working previous release together. Download only from a trusted source. A matching checksum detects changed bytes. It cannot establish who published a package.

## Install or update

Close every copy of the game. In Windows PowerShell 5.1 or later, open the folder holding the package and script. Substitute the filename of the release you have.

```powershell
.\Abner-Setup.ps1 Install -Package .\Abner-v3.7.0-Windows-x64.zip
```

Run the same command with a newer ZIP to update. Save the **Snapshot** ID printed by setup. Start `%LOCALAPPDATA%\Programs\Abner\Abner.exe` in File Explorer. Setup runs offline as your Windows user. It changes no machine settings and does not start the game. It checks the SHA-256 sidecar, ZIP entries, x64 executable and version labels. It copies and verifies a recovery point before replacing game files. An update leaves live player data in place.

If your computer blocks scripts, leave its security settings intact. With the game closed, copy `%LOCALAPPDATA%\Abner` somewhere safe, compare `Get-FileHash -Algorithm SHA256 -LiteralPath .\Abner-v3.7.0-Windows-x64.zip` with the trusted release checksum, and use **Extract All** in a new folder. Keep the previous folder for rollback. Run the extracted executable. Portable and managed copies share the same player files.

## Recover a battle

Press **F9** while paused for three manual slots and three rotating autosaves per profile. Select a manual slot to save. Confirm replacing another battle by choosing its slot again. At the title screen, **F9** opens saved games. Resume chooses the newest readable unfinished battle. If the latest save is damaged, open another slot. Completing a battle retires older copies of that match.

The game reads checkpoint formats 3 through 17, subject to validation and the active profile's campaign state. The original single checkpoint occupies manual slot one. Older records can lack early combat totals. Keep the compatible profile and release together when going back. New command data, including active allied orders, uses format 12. Format 13 also preserves the deployment profile snapshot, short-lived scouting reports and separate player production counts. Format 14 adds the per-side unit preferences learned before deployment. Format 15 stores Rare Earths, pooled mining progress and purchased research when present. Older saves start with no Rare Earths or research. Format 16 adds waiting construction projects and the replacement engineer order when needed. Format 17 stores active battalions, terrain changes and diplomacy. Back up the entire Abner folder to include battalion plans, battle films and custom operations. Use the matching build for films and operations. Patrols and sentry posts use the existing waypoint format. Careers with personal team production use version 11. Do not assume an older version can load newer saves or playback records.

## Restore a backup

Run **Backup** before trying another build or making manual changes. **List** verifies saved files and shows available IDs, game versions and whether a player folder existed.

```powershell
.\Abner-Setup.ps1 Backup
.\Abner-Setup.ps1 List
```

Pick one ID from **List** and replace the example below. Choose **Restore** to replace the entire player folder while keeping the installed version.

```powershell
.\Abner-Setup.ps1 Restore -Snapshot 20261220-103000-a1b2c3d4
```

For a failed update, choose **Rollback** with the pre-update ID to recover the previous game and its matching player files together.

```powershell
.\Abner-Setup.ps1 Rollback -Snapshot 20261220-103000-a1b2c3d4
```

Both operations make another verified backup first. Save its ID to undo the change. A snapshot marked **Data only** contains no managed game. A snapshot showing **Data = False** restores the original absence of a player folder. If setup was interrupted, keep the staging folders and use **List** to find the last complete recovery point. When no valid point exists, extract the previous portable package and recover the matching player folder from a separate backup.

| Location under `%LOCALAPPDATA%` | Contents |
| --- | --- |
| `Programs\Abner` | Managed executable, PLAY.txt and RELEASE.txt. Keep other files elsewhere. |
| `Abner` | Profiles, career, templates, preferences, local battles, Fronts records and any exported diagnostic files. |
| `Abner-History` | Verified copies of the files in both folders, organized by local timestamp and unique suffix. |

Setup expects ordinary files in each game and player folder. It rejects nested folders and links. Recovery points stay local until you remove them. Keep an additional private copy on another drive for disk failure. Never send the history or player folder as a diagnostic report.

## Release verification

From the source tree, run the checks with the previous known working package and the actual candidate. Each ZIP needs its sidecar.

```powershell
.\tools\test_setup.ps1 -Previous .\out\Abner-v3.6.0-Windows-x64.zip -Current .\out\Abner-v3.7.0-Windows-x64.zip
```

The test uses a unique temporary player folder, synthetic profiles and checkpoint bytes. It covers installation, update, backup, restore, undo, rollback, a simulated interrupted switch, a missing player folder and damaged input. It never starts the executable.

Before distribution, repeat these checks on a separate clean Windows x64 machine with a standard user and no developer tools.

1. Record Windows build, GPU, display size and scaling. Verify the published digest, signing status and asset approvals. Keep a copy of the prior package.
2. Install the prior version. Start offline, change a preference, save a template and make a checkpoint. Exit, back up and note the ID.
3. Install the candidate and start it outside the build tree. Confirm the version, profile, ranks, campaign stars, preferences, template and old battle. Save into two slots and wait for rotating autosaves. Reload after quitting.
4. On a disposable profile, exercise a failed save, corrupt the newest checkpoint and resume an older one. Check windowed, high-DPI and ultrawide layouts, including pointer actions at each edge.
5. Roll back to the pre-update ID and confirm the previous executable and battle. Restore the candidate with the ID from the rollback. Record the package hashes, results and any error messages.

An isolated local test cannot establish fresh-machine compatibility, publisher trust or distribution approval. Track those results separately in the release record.
