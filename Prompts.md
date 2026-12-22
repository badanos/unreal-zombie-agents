# Prompts from the tutorial

## 1. What happens when two zombies become fifty?

Find where enemies take damage. Show me which parts they share and which parts vary before you change anything.

## 2. Add a zombie by editing one row

Read Zombies.csv when I press Play. Validate the rows and report any errors by row. Spawn at least one of each defined type in wave one. Use the same zombie code for every row.

## 3. Add a zombie by editing one row

Add a large, slow, red Tank with 500 health and high contact damage. Change only Zombies.csv.

## 4. Developer Settings control the pause between waves

Use Developer Settings to expose the delay between waves in Project Settings. Have the wave controller read it when a round starts.

## 5. A World Subsystem tracks the living zombies

Keep one list of active zombies in a World Subsystem. Register each zombie when it spawns. Remove it when it dies or leaves the world. Let the weapon and wave controller use that list.

## 6. Delegates let the health bar listen

Show current health when the bar appears. Subscribe to a health-changed delegate. Log each change once for the demo. Disconnect when the bar goes away. Skip Tick for the health bar.

## 7. Live Coding changes the target while we play

In the existing targeting function, choose the zombie with the highest current health in range. Keep the change in the .cpp file. Preserve the existing range check.
