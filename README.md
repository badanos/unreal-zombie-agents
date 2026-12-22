# Working with coding agents in Unreal Engine

Survive waves of zombies in a small top-down arena. Use this example to practice giving a coding agent specific instructions, even if you are new to Unreal or C++.

## Run the project

The example uses **Unreal Engine 5.8**. We tested the Development Editor build on Windows with UE 5.8.4. This repository contains the source project. You need the engine and a C++ compiler.

1. Install Unreal Engine 5.8 and Visual Studio 2022 with **Game development with C++**, MSVC v143 and a Windows SDK.
2. Clone this repository or extract the GitHub ZIP into a short local path. Keep `Zombies.csv` beside `Arena.uproject`.
3. Right-click `Arena.uproject` and select **Generate Visual Studio project files**. On Windows 11, check **Show more options**.
4. Open the generated solution. Select **Development Editor** and **Win64**, then build **Arena**.
5. Open `Arena.uproject`. The editor starts on an empty engine map. Wait for shaders to finish and press **Play**. The game creates the arena at runtime.

Click inside the viewport. Move the cyan player with **WASD**. Your weapon fires at the nearest enemy within range. Avoid contact. **R** restarts the game. **Esc** stops Play.

## Add a Tank without compiling

Stop Play. Append this row to [Zombies.csv](Zombies.csv) and save it.

```csv
Tank,500,65,25,1.5,Red
```

Press Play again. Wave one now contains a Walker, Runner and Tank. Each subsequent wave adds one more enemy. Remove the Tank row to return to the starting configuration.

Use unique names, positive numbers and one of `Green`, `Yellow`, `Red` or `Purple`. Speed is in centimetres per second. The game reports invalid rows on screen and in the Output Log. Restart Play after saving edits.

## Explore the examples

- [Recording walkthrough](Recording.md) gives the expected results and reset steps.
- [Prompts](Prompts.md) contains the requests used to build and modify the example.
- [AGENTS.md](AGENTS.md) collects the reusable project instructions.
- [Survival.h](Source/Arena/Survival.h) declares the settings, enemy list, player, zombies, wave controller and HUD.
- [Survival.cpp](Source/Arena/Survival.cpp) implements them. Start with `ASurvivor::ChooseTarget` for a small change.

This single-player example uses native C++ and engine primitives. It reads the CSV directly at play start. It has no Blueprint setup or manual Data Table import.
