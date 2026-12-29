# Browser rooms and group Follow

Local verification on Windows x64, 2026-12-28. Browser preview 0.1.0, Windows Abner 3.7.1 + fc21e05e.

## Repeatable checks

- Run `web\build.cmd` for both MSVC engines and the Sculta roster. Run `node web/test.mjs` against the result. Both passed, including two simultaneous rooms, seat isolation, readiness, owner checks, stale orders, computer turn handoff, private views, paused clock, trained units, Follow, loop rejection and Stop. All browser JavaScript and server modules passed `node --check`.
- Run `empires\android\test-host.cmd` for the shared campaign adapter. Map sizes, hidden starts, menus, queues, orders, AI, saves and confirmations passed.
- Windows native client verification, scenarios and LAN cooperation tests passed. Shift+F kept the leader selected. A tank followed a transport without boarding. Native browser tests covered multiple engineers, airborne escorts, retasking, detaching, invalid targets, all twelve battlefields and two complete simulated matches.
- `build.cmd` recorded 3.7.1. `python tools/package.py --side-by-side --check` verified the native archive. The original running 3.7.0 executable remained in place. The local Play Abner library now selects 3.7.1.
- `.\web\package.ps1` built the browser host. The final packaging pass reran its network checks with the compiled engines. Compared all 19 archived files with the staged package and verified the SHA-256 sidecar. Confirmed that Stop.cmd terminated only the matching host.

## Browser exercises

Isolated headless Chrome profiles ran on one machine, including desktop and phone-sized viewports. A host at the loopback address invited three guests through the Wi-Fi IPv4 address. Guests joined by URL and by code. Four separate nations passed a complete round on an Epic world. All four commanders on Starfall trained an engineer and received independent controls. Closing each room returned everyone to the lobby.

A two-player match exercised the city queue and end-turn controls. Reload kept the active seat. A second test advanced two human seats through 240 end-turn orders, checked the draw at the 120-round limit, returned to the lobby and verified a new campaign. A guest in a live Abner match closed its tab and resumed from a fresh tab in the same browser profile. Shift-click trained a batch. Selecting the first three idle engineers and choosing one with F created two followers. Find leader selected it for movement.

## Outstanding checks

No independent phone or second physical machine was available. A Wi-Fi router with client isolation or a host firewall could still block guests. No firewall settings were changed. The preview has no external hosting, durable browser campaign saves or native-client cross-play. No WAN, eight-room load or sustained multi-device performance claim is made.
