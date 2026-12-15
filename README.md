# Jinalox Island | Cape Lantern

Early Windows UE 5.9 **source prototype**. This is a single-player blockout; Unreal compilation, runtime and graphics have not yet been verified. The five FBX assets under Art are original recovered Blender exports, staged for art integration. They are not currently placed. The game generates placeholder scenery at BeginPlay in the engine Entry level. In the editor press Play to see it.

## Windows

Download Code > Download ZIP, extract to a short path, and close any running editor instance for this project. Install Unreal Engine 5.9 and Visual Studio with Game development with C++, MSVC and Windows SDK. Run Start-Island.bat. It builds JinaloxIslandEditor and launches the game via the installed editor. Set UE59_ROOT for a custom engine folder or enter it when prompted. First startup can require shader compilation. If there is a build error, retain the first error and the UnrealBuildTool log. No standalone executable is included.

## Play

- Mouse look, WASD movement, Shift run, right mouse zoom, Space hop, B switch between walking and skateboard momentum, left Ctrl brake, R return to Harbor, P toggle HUD.
- E stamps the passport at four orange gates. Follow the coastal circuit.
- Press T at Harbor to start a lap. Follow the HUD through twelve checkpoints in order. Best lap and stamps last for the current session.

The prototype uses a bounded walking surface with analytic elevation. The first-person skateboard mode changes acceleration, coasting and speed. The board mesh, collision with scenery, interiors, NPCs, trick animations, multiplayer, persistence and polished lighting remain future work. The design direction is a lush coastal island, a promenade with cafés at dusk, a lighthouse, twin falls, and a natural stone window in the mountain.

## Verification

Run g++ -std=c++17 Tests/IslandRulesTest.cpp -o rules-test and run the resulting binary to check the engine-independent game rules. This does not compile Unreal code. Check the engine target on Windows separately.
