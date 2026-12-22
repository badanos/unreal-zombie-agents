# Working on the zombie survival game

## Shared rules

Before adding a feature, find the system that owns the rule. Reuse it and explain how to check the result.

## Project format

Use native C++ for this game. Keep agent-edited content in text files where practical. Avoid adding Blueprints.

## Enemy definitions

Keep enemy types in Zombies.csv. Load it at play start. Include every valid type in the first wave.

## Configuration

Expose system-wide tuning values in Developer Settings. Keep each value in one place.

## Active enemies

Use the World Subsystem’s active enemy list for targeting and wave completion. Keep those decisions in their own systems.

## Events

Initialize the display, then update it on events. Use Tick when the behavior needs continuous updates.

## Iteration

Prefer a focused implementation change when practical. Flag changes that need a full rebuild.
