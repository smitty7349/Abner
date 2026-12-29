---
id: T-048
title: Empires founding crews, border agreements and regional supply
status: local candidate
milestone: Empires 1.6.0
type: feature
risk: high
schema: true
blueprint: [3, 8]
labels: []
---

## Goal

Explain actual terrain effects. Give a newly founded city a useful workforce and a strong starting garrison in the current era. Support peaceful cross-border travel and city specialization. Make the cost of responding to an attack clear.

## Scope

Apply the same minimum to starting capitals and settler-built cities for every seat. Use only unlocked troops. Keep existing escorts, orders and local workers. Show the expected roster and site advantages while planning. Preserve terrain movement, scouting and combat bonuses. Add trade with two-way passage, road support, Bank and Factory construction, and separate reserve and cost labels.

## Acceptance

Founding provides at least two workers and three troops. Preserve existing units and respect formation limits. Loading and conquest grant no free troops. Exercise worker budgets, production, AI expansion, held and exploring units, settlement, real controls and prior saves. Check that aid conserves yields, negotiations need consent and both yield commands keep the defender's treasury and ore.

## Plan

Read BUILD-GUIDE 2026.11.2 and the active GitHub author policy in C:/Users/antho/Abner. Continue on nocode. ADR 0022 defines an offline C++17 Windows build with local saves and independent Theater. Add reciprocal open borders with trade, AI proposals and counteroffers, explicit declarations of war, Banks and Factories. Verify transit without occupation, cancellation and expiry. Save these additions in isolated v7 slots and import v1 through v6. Check intercity support and replay an attack with 485 credits and 506 ore. Run isolated checks, package 1.6.0 alongside 1.5 and verify the extracted copy.

## Outcome

Empires 1.6.0 adds founding previews and era-aware starting crews, negotiable two-way transit, explicit war declarations, research buildings and automatic aid over domestic roads. The incoming attack panel labels reserves separately from free and paid actions. See the [validation record](../validation/city-starts.md).
