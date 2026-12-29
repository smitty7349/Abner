# Empires 1.18.0 local validation

Windows x64 on December 27, 2026. Scope covers [uncharted campaigns and first contact](../tasks/T-057-empires-contact.md).

## Starts and encounters

- The native rules suite passed the existing 1,200 generated worlds. The additional 240 starting scenarios used 48 seeds on each of five sizes, regenerated each world for repeatability, and covered all climates, independent and paired play. Each seat reached all four quadrants across the sample. All occupied capitals had six land neighbors, grain, iron and nearby ocean access. Opposing capitals and adjacent territory began uncharted.
- Tests covered pre-contact diplomacy, hidden route targets, reciprocal contact, a single greeting, survey expiry, concealment of submerged ships, third-party war reports, race warnings and trade charts restricted to allies who know the trading partner.
- Format 14 stores original sites and mutual contact records. The loader rejected invalid sites, asymmetric introductions, self and ally flags and intelligence about unknown nations. The save tests passed 909 round trips across 15 uncharted AI campaigns and 14 older autosave and archive fixtures from 1.7 and 1.12 through 1.17. Older games retain their preexisting relationships.

## Campaign simulations

Ran the normal AI suite and the additional wrapping maps with uncharted starts. All 438 campaigns finished. Each of the five paths won on each of the three bounded sizes. The six wrapping runs test completion and playability. They are too small a sample to establish balance.

| Size | Games | Shortest | Longest | Mean rounds |
| --- | ---: | ---: | ---: | ---: |
| Classic | 144 | 28 | 120 | 56.34 |
| Large | 144 | 25 | 120 | 58.32 |
| Vast | 144 | 30 | 120 | 65.27 |
| Grand | 3 | 51 | 69 | 61.00 |
| Epic | 3 | 52 | 71 | 60.67 |

## Local package

Built the native client and Theater with MSVC. Checked screenshots of campaign setup, the first encounter, partial relations and standings before contact. The local client passed 224 interface checks. The package script checked both executable versions, player guide and archive contents. SHA-256 for `Abner-Empires-v1.18.0-Windows-x64.zip` is `92dc044c4e3c69dcb1212a20cad1fb11ddb5257e970e7b188156127140fd93ae`.

After extraction to a fresh folder, the packaged client passed all 224 checks with a byte-identical report. The packaged Theater passed all six tactical maps, extreme odds, withdrawal and invalid input. No Android release was built or uploaded.
