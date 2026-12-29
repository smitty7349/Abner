# Field Command and lasting progression

Accepted for the local 3.0 candidate, 2026-12-20.

Keep the native Windows game, locally authored assets, offline solo simulation and separate LAN board. Full networked 3D seats remain outside this milestone. Prefer a high-performance Direct3D adapter on a hybrid system when one is available. Keep the default hardware and software fallbacks. Cache text layouts and terrain visibility independently of simulation.

The profile display can advance beyond level 50. Battlefield rank caps at 50, keeping the same maximum starting advantages and five branches of ten points. Player XP, badges and ribbon counts determine display rewards. Remove the old Prestige action. Migrate each completed Prestige once by restoring the minimum XP spent at level 50. Preserve old records and carry over unspent points. No new data goes to a server.

Keep three explicit saves and rotate three autosaves per profile. A battle keeps one identity across its copies. Retire that identity on completion and clear its copies only after a successful profile write. A missing or broken file should not hide healthy siblings. Older builds cannot interpret all new file versions. The [recovery procedure](../features/recovery.md) preserves a compatible game and profile snapshot for rollback.

Use [challenge codes](../features/challenges.md) for versioned starting conditions. Keep the journal sampled. A code includes neither player data nor an order log. Jump markers approximate the moment a score changed. A replay of every action would require new simulation guarantees.

The [release checks](../validation/field-command.md) distinguish a buildable candidate from a public launch. No account, storefront, paid certificate or hosted service is created by this change.
