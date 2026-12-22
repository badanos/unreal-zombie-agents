# Recording walkthrough

Use a fresh checkout or save your existing edits first. Record a 16:9 game view. Keep the Output Log and the code editor nearby. Start with two CSV rows, a five-second wave delay and nearest targeting.

## 1. One rule for every enemy

Show the green Walker and yellow Runner. Find `AZombie::Hit` in [Survival.cpp](Source/Arena/Survival.cpp). Ask where a shared damage rule would go if the game grew to fifty enemy types. Keep the double-damage example hypothetical.

Build a temporary copy of the [agent instructions](AGENTS.md) as you go. Add **Shared rules** and **Project format** first.

## 2. Content and configuration

1. Stop Play. Add the Tank row from the [README](README.md). Press Play. All three variants should appear immediately. Add **Enemy definitions** to the instructions.
2. Stay near the center. After the last kill, show the countdown. Stop Play.
3. Under **Edit → Project Settings → Game → Zombie Waves**, change **Delay Between Waves** from 5 to 1. Start again and compare the countdown. Restore 5 before the next take.
4. Add **Configuration**. Show how the shared list in `UActiveEnemies` serves both targeting and wave completion. Add **Active enemies**.

## 3. Event-driven health

Filter the Output Log for `Health changed`. Start at 100 HP and allow contact. Each change produces one message. Move away to show that the messages stop. Restart with **R**. The bar initializes before the first hit.

Show `ASurvivor::Hurt` and `ASurvivalHUD::HandleHealthChanged`. The HUD draws each frame using the stored value. The delegate supplies updates. Add **Events**.

## 4. Live Coding on Windows

1. Keep the Tank row. Enable **Live Coding** under **Editor Preferences → General → Live Coding**. Let the first run finish compiling shaders.
2. Stand still. The first shot hits the nearby Walker. Start another round and pause with the editor toolbar before the first shot, about 1.5 seconds after play starts.
3. In `ASurvivor::ChooseTarget`, replace only the comparison below. Keep the range check and the empty-target guard.

   Original comparison

   ```cpp
   GetDistanceTo(Enemy) < GetDistanceTo(Best)
   ```

   New comparison

   ```cpp
   Enemy->Health > Best->Health
   ```

4. Save and press **Ctrl+Alt+F11**. Wait for a successful patch. Resume. The first shot now hits the red Tank. Watch the labels as its health falls. With equal health, the first eligible enemy in the list wins.
5. Move to the right edge to put the Tank outside the 1,050 cm range. A closer enemy in range can still be selected. Add **Iteration**.

[Live Coding documentation](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-live-coding-to-recompile-unreal-engine-applications-at-runtime)

## Reset for the next take

Restore the original comparison and compile again. Stop Play, remove only the Tank row and set the delay to 5. Press Play to confirm two enemies. If Live Coding is unavailable, close the editor, build Development Editor and reopen the project.
