---
id: T-059
title: Abner and Empires browser multiplayer
status: local preview
milestone: Browser preview 0.1.0
type: feature
risk: high
schema: false
blueprint: [1, 2, 3, 4, 6, 8, 10]
labels: []
---

## Goal

Let people on separate devices play both games together from a browser.

## Plan

Checked guide 2026.11.2 and the current author policy at C:/Users/antho/Abner on nocode. No D:/ scope or closer overrides. Keep the MSVC C++17 builds, local-only saves and private server conventions from decisions 0020 through 0023. Run each game independently with its original simulation, one authoritative host, per-seat views and touch-friendly browser clients.

## Acceptance

- Create a room and invite players with a link or code. Keep player credentials private. Handle reconnects.
- Abner commanders issue orders in real time. Empires players see separate nations, take turns and receive updated campaign state.
- Test independent clients, authorization and disconnection. Keep the desktop and Android distributions separate and document LAN scope.
- Let ground, air and naval units follow one mobile leader without consuming its existing orders or accidentally boarding transports.

## Outcome

[Browser preview 0.1.0 and desktop 3.7.1](../features/browser-rooms.md) use the same native escort behavior. See the [test record](../validation/browser-rooms.md) for two and four player tests and outstanding device checks. This work stays on the local machine.
