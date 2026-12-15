# Cape Lantern on Windows

This is a UE 5.9 C++ project for one player. The launcher builds the editor target locally and uses it to play. The repository contains the harbor mesh data. Blender and Python are optional art tools.

## First launch

1. Install Unreal Engine 5.9 and Visual Studio with **Game development with C++**, an MSVC toolset compatible with the installed engine and a Windows SDK.
2. From this repository on GitHub, choose **Code → Download ZIP** and extract the entire archive to a fresh, short local path. Open the folder containing both `Start-Island.bat` and `JinaloxIsland.uproject`. Keep local edits in a separate folder or use your existing Git checkout.
3. Close any editor already using this project. In the project folder's Explorer address bar, type `cmd` and press Enter. Run the following commands one at a time. Stop if a command fails.

```bat
Start-Island.bat check
Start-Island.bat smoke
Start-Island.bat
```

For a custom engine install, run this first in the same Command Prompt, adjusting the path to the folder containing `Engine`.

```bat
set "UE59_ROOT=D:\Epic Games\UE_5.9"
```

| Command | Expected result |
| --- | --- |
| `check` | Confirms the launcher can find the engine build script and editor, project files and all five .jih files. No compilation. |
| `smoke` | Builds the Win64 Development editor target, starts the game without graphics and exits. Success requires a zero process exit code and an `ISLAND_SMOKE_PASS` marker in a fresh log. |
| Default, or double-click | Builds if needed and opens a 1600 × 900 game window with a log. Leave time for the first shader compilation. Click the game to capture the mouse. Use Alt+F4 to close. |

The startup marker checks local pawn control at Harbor, a finite position, the base material, five decoded meshes, sixteen placements including the lighthouse, three quest lanterns, the deck, sea sections and seven boat components. It cannot verify appearance, keyboard input or frame rate. When using the editor directly, the Entry map is empty until you press **Play**.

## First playable checks

- **Harbor** — Look left for awnings and right for seven moored boats. Press **P** for an unobstructed view. Watch the tide, striped sails and glints for a few seconds. Check for missing colors, flickering edges and ships clipping through land. Toggle **P** again.
- **Exploration** — Press **Q** at spawn. Walk through the brass-studded alley, then use **B** to skate. Look down for the deck. Check that Ctrl slows you and Space hops. The lanterns should change from blue to gold with **Q**.
- **Wind Arch** — Light the summit lantern and press **F**. The start waits for a fresh **W** press. Riding straight should miss five gates and add ten seconds. Retry with **F** and use A/D to carve. Verify **R** returns to Harbor with your best time and quest intact.
- **Progress** — Finish all three lanterns, return to Nell and press **Q**. Check the badge. Stamp the passport with **E**, start the coastal lap with **T** and cross the twelve gates in order. Quitting clears session progress.

## If something goes wrong

| Symptom | What to check |
| --- | --- |
| Missing file or incorrect engine path | Re-extract the entire ZIP. Set UE59_ROOT to the actual installation folder. Confirm `Engine\Build\BatchFiles\Build.bat` exists beneath it. |
| Build stops | Keep the first error and the UnrealBuildTool log path printed in the console. If the message names a missing toolset or SDK, add that component in Visual Studio Installer. Close the editor before rebuilding. |
| Smoke fails | Open the exact `Saved\Logs\IslandSmoke-*.log` path printed by the launcher. Search for `Cape Lantern scene`, `Harbor asset missing or invalid`, `ISLAND_SMOKE` and the first error. A missing marker means startup was unconfirmed. |
| Empty view or boxes instead of shops | Check the game log under `Saved\Logs`. Confirm the project loads its own DefaultEngine.ini and the five files under `Content\HarborData`. Use Play when viewing the Entry map in the editor. |
| Smoke passes but the game window fails | Keep the regular game log, GPU and driver details. The graphical path uses DX12 and SM6. The headless check skips this path. |
