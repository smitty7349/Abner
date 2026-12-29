# 0007 | Local opening profiles

Keep three named slots in a versioned profiles.txt file beside the existing local [template library](0006-layouts-and-orders.md). Each holds economy goals, preferences, a chosen sequence and at most five examples. They are preferences for people sharing the same Windows account. There is no authentication or remote storage.

Record early human construction starts and completed engineer training as kinds. Keep only a bounded in-memory list until a player chooses to save or enables learning. Skip automated openings and guided practice. For multiple examples choose the recorded sequence with the smallest sum of edit distances to the others. Prefer the most recent on a tie. This keeps a real ordering and lets repeated preferences outweigh an exception.

Recalculate locations from the current map. Reuse construction checks, ordinary production queues, costs and power reservations. An opening can ask an idle engineer to work but cannot replace a manual order. Stopping prevents new assignments. Jobs already issued follow existing stop and cancellation rules.

Treat three paid HQ trainees, four extractors and four reactors as editable starting values. A profile can reference the first occupied custom layout slot, a particular slot or no layout. Keep the existing layout library shared and hand off the full footprint at most once per match. When a saved layout is available, it replaces the learned base portion starting with the first non-economy building. Otherwise replay the learned order in full. With a target opening and an empty layout slot, finish the economy and tell the player how to save a base.
