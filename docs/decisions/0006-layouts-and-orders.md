# 0006 | Saved layouts and builder queues

This extends [0005](0005-frontier-and-sculta.md) for large construction orders. The player wants the same standard rollout across matches, including 50 reactors when the available metal will only pay for one.

## Planning and payment

Three local slots store ordered building types and offsets. Repeated groups and hand-placed sites use the same format. The grid generator takes footprint size into account and reverses each successive row to shorten the engineer's route. Copying omits HQs and extractors. Deposits determine extractor positions.

Each layout holds 100 sites. Engineers and mobile HQs have 128 order slots so they can accept a large layout alongside existing work. Other mobile units keep their 24-step limit. Each producer still has a separate 30-job queue.

The player opts into nearby placement at stamp time. It keeps clear sites and searches up to six build cells from each obstruction. If any site cannot be placed, the game rejects the entire stamp. The preview and final placement use the same checks. The saved offsets stay intact.

An unpaid order reserves its footprint. The builder pays when in reach with enough metal and replaces that order with the active site. Existing cancellation rules handle paid work. Dropping the remaining orders immediately releases their unpaid sites.

## Local compatibility

The new air and land flagships require an additional production slot. The reader accepts earlier five-column mixes and initializes the sixth count to zero. The writer validates all slots and replaces the previous file only after flushing its temporary sibling. Client checks run without writing to the player's library.

The local [field manual](../features/skirmish.md) covers batch dispatch, construction, tiers, transport limits, score reporting and the flagship roster.
