# Empires 1.15.0 validation

26 December 2026. Local Windows x64 candidate for [T-054](../tasks/T-054-empires-city-access.md). See [city production and trade support](../features/empires.md#city-production-and-trade-support) for the player rules. All checks used isolated campaigns.

## City production

- `empires\build.cmd test` passed the rules suite covering 1,200 generated worlds. The production tests checked minimum populations, research, prior local tiers and the exemption for disaster protection. A town with a Market unlocked a Bank through a paved farm linked to its capital. Removing the road locked new orders while preserving a queued Bank across save and reload.
- The same town received two credits, two science and one culture from suppliers. National income, research and turn settlement included the yields. Tests covered a road combined with two working ports, duplicate suppliers, raids, damaged suppliers, reciprocal capital trade, embargoes, war and treaty expiry. Foreign trade could neither lend a Garrison nor relay another capital's borrowed services.

## Combat and campaigns

- For both player seats the same two infantry gained one attack when leaving home and one defense on owned ground. Switching to neutral camps removed each bonus independently. Tests covered terrain, fortification, graduates, generals and undefended tiles. A successful defense at rank three preserved rank and traits.
- All 432 standard computer campaigns finished. Each of the six paths won on Classic, Large and Vast, with no round-limit results. `rivals.exe --globe` completed three Grand and three Epic campaigns in 60 to 77 rounds. The larger maps have a small sample. These runs test completion and do not establish equal win rates.
- `check.exe --roster-saves` passed 832 save round trips across 15 simulated campaigns and eight archive and autosave fixtures from versions 1.7, 1.12, 1.13 and 1.14. This update keeps save format 11.

## Windows package

- Ran `empires\build.cmd` and rebuilt the campaign client with `empires\build.cmd quick` after UI changes. The native client passed 200 checks. Inspected the rendered building filters, service suppliers, inland shipyard locks, relic inspector, highland unit stats, battle council and completed training.
- Ran `empires\package.ps1` and `empires\package.ps1 -Check`. Compared both Windows binaries and PLAY.txt to the packaged folder and ZIP. Verified the version labels and checksum.
- Extracted the ZIP into a fresh folder. `Empires.exe --verify` passed all 200 checks with a report matching the development build. `empires\battle\verify.ps1` passed all six maps, extreme odds, withdrawal and invalid mission orders using the extracted Theater executable.

SHA-256 for `Abner-Empires-v1.15.0-Windows-x64.zip` is `25e9a9bed847b63ec231f743dcd740639a3b00e38803744778eaf90738390e9f`.
