# Jinalox Island | Cape Lantern

Single-player Windows UE 5.9 **source prototype**. The game generates the island at BeginPlay in the engine Entry level. Press Play in the editor to see it. The harbor uses five recovered Blender assets, a curved shopping street, a lantern-lined seawall and seven individually animated sailboats on a tidal shelf. The rest of the island is largely a blockout. Unreal compilation, graphics and performance await Windows verification.

![Blender inspection lineup of the baked harbor assets](Docs/HarborReview.jpg)

*Blender asset review. This uses the same baked geometry and colors as the game on a separate set with test lighting. The lighthouse is moved beside the shops for comparison. In game it stands past the Beacon gate.*

## Windows

[Windows launch and troubleshooting guide](Docs/Windows.md) · Requires UE 5.9 and a compatible Visual Studio C++ toolchain. Extract the entire project first. Run `Start-Island.bat check` to check paths, `Start-Island.bat smoke` for a headless startup test, then double-click `Start-Island.bat` to play.

![Striped sailboats in the Cape Lantern anchorage](Docs/FleetReview.jpg)

*Blender geometry review using the C++ water and boat meshes at time zero. The scene uses separate inspection lighting and omits the surrounding buildings and terrain. This is not an Unreal screenshot.*

## Play

- Mouse look, WASD movement, Shift run, right mouse zoom, Space hop, B switch between walking and skateboard momentum, left Ctrl brake, R return to Harbor, P toggle HUD.
- E stamps the passport at four orange gates. Follow the coastal circuit.
- Press T at Harbor to start a lap. Follow the HUD through twelve checkpoints in order. Best lap and stamps last for the current session.

### Lantern Trail

At the starting arch, look for Nell, the gull in a navy cap perched on a coral postbox. Press **Q** to take her request. Follow the brass studs between the shops, then use the HUD bearing and distance to find the closest unlit lantern. Turn until the bearing reads **Ahead**. Away from the alley the bearing points directly at the destination, so steer around obstacles.

- Visit **Wind Arch** on the summit, **Beacon Bluff** by the lighthouse and **Tide Garden** beyond the Cove gate in any order. Press **Q** within 4.5 metres of each post. Its blue lens turns gold.
- Press **R** to get back to Nell and **Q** to collect the Lamplighter badge after lighting all three. Returning preserves lanterns and records. Quitting clears them.
- Switch to the board with **B** and look down to see the deck. Slopes affect coasting. Hold left Ctrl to slow down on steep ground.

### Wind Arch downhill

Lighting Wind Arch unlocks **F** anywhere outside a timed coastal lap. Press it to line up for a 100 m downhill sprint toward Meadow. Release and press **W** to start. The camera follows the descent automatically. Hold **A** to carve left or **D** to carve right. Hold **left Ctrl** for a slower line.

Thread six flag pairs. Each clean gate builds speed up to a streak of three. Each miss resets the streak and adds two seconds to the displayed time. The gold flags mark the finish. Press **F** for an immediate retry or **R** to exit to Harbor. You can also keep skating after crossing the line.

Walking and first-person skating share an analytical terrain surface. Buildings, the seawall and lighthouse use approximate movement barriers. Other props can be walked through. Interiors, roaming characters, multiplayer and save files remain future work.

## Harbor asset pipeline

The committed files under `Content/HarborData` are ready for runtime loading. No manual FBX import is required. The project stages these files as UFS data. A missing or invalid mesh produces a warning and a simple fallback shape.

To regenerate after an art change, run these commands from the project root with Blender 4.3.2.

```sh
blender -b --python-exit-code 1 -P Tools/BakeHarbor.py
blender -b --python-exit-code 1 -P Tools/ReviewHarbor.py
```

The FBX files share a scene origin. Baking applies their object transforms, centers each building at the foot of its walls, maps Blender −Y to Unreal +X and preserves Z up. The runtime converts millimetres to centimetres. JIH1 stores indexed triangles, normals and one sRGB swatch per material section. See [the asset manifest](Art/Harbor.json) for pivots, bounds in metres, triangle counts and hashes. The houses stand 7.40–10.24 m tall and the clock tower reaches 23.12 m. The lighthouse includes rocks below its pivot.

## Verification

Run the engine-independent checks from the project root with a C++17 compiler.

```sh
g++ -std=c++17 Tests/IslandRulesTest.cpp -o rules-test && ./rules-test
g++ -std=c++17 Tests/LanternTrailTest.cpp -o trail-test && ./trail-test
g++ -std=c++17 Tests/HarborTest.cpp -o harbor-test && ./harbor-test
```

To test the coastline, boat motion bounds and face geometry, run the first two commands below. The final command optionally regenerates the Blender inspection image from the test export. Run from the repository root and keep the intermediate file outside Git.

```sh
g++ -std=c++17 Tests/CoastalArtTest.cpp -o coast-test
./coast-test sea.txt
blender -b --python-exit-code 1 -P Tools/ReviewFleet.py -- sea.txt
```

See [the Windows checklist](Docs/Windows.md#first-playable-checks) for input, gameplay and visual QA.
