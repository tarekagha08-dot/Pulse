# Pulse
A standalone MIT-licensed practice console for Geometry Dash on Windows. Press **Tab** to open or close it. Pulse uses Geode and the game's installed fonts and panel texture. The repository contains original feature and UI code. It ships no game assets, Discord client, telemetry, updater or network client.

## Build and install
1. Check the Steam game version. This release targets **Windows x64, Geometry Dash 2.2081, Geode 5.11.2**. Updated game executables require matching bindings and a new build.
2. Install Visual Studio 2022 with Desktop development with C++, the Windows SDK and CMake. Install the Geode CLI and the matching Geode loader for your game. SDK setup reference: https://docs.geode-sdk.org/getting-started/geode-cli
3. Extract Pulse. Open an x64 Developer PowerShell in the folder containing mod.json. Fetch the SDK and set its path for this shell:
   ```powershell
   git clone --recursive --branch v5.11.2 https://github.com/geode-sdk/geode.git ../geode-5.11.2
   $env:GEODE_SDK = (Resolve-Path ../geode-5.11.2).Path
   cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DGEODE_DONT_INSTALL_MODS=ON
   cmake --build build --config Release
   Get-ChildItem build -Recurse -Filter *.geode
   ```
4. Close Geometry Dash. Copy the resulting pulse.practicekit.geode into the game's geode/mods directory. Start the game and press Tab. To uninstall, close the game and remove that package.
5. Alternatively, the included Windows Actions workflow builds on push or manual dispatch when this project is the repository root. It requires network access for build dependencies. Download the Pulse-Windows artifact after a successful job.

## First run
All gameplay assistance and Discord control default to off. **Noclip → Prevent deaths** starts an assisted session. **Collision outlines** highlights the player in cyan and the latest obstacle in coral. The Visuals slider controls the snapshot lifetime. The live option requests the game's debug geometry. Actual-death outlines are independently selectable. Practice tools use existing StartPos objects, sorted left to right, then return to the beginning. The music button invokes the native practice music control during practice. Its behavior depends on game settings and unlocks.

The gameplay slider scales simulation time from 25–200%. Music tempo stays at its original rate. The settings page cycles the optional noclip shortcut through unbound, F6, F7 and F8. The HUD shows the run counter, prevented deaths and clean-update percentage. In Tab → HUD studio, Show HUD controls all Pulse labels, including ASSISTED. Each metric has its own switch and six screen anchors. Labels sharing an anchor stack automatically. Fresh installs start with the HUD hidden. Previous settings are respected.

### Discord on Windows
In Discord desktop, open User Settings → Keybinds and assign **F10** to **Toggle Deafen**. Remove conflicting F10 bindings. Begin undeafened and enable Auto-deafen in Pulse. Select the percentage on the Discord page. The mod sends one Windows F10 press/release when a classic level reaches the threshold. A normal death, restart, exit or completion sends the matching toggle if restoration is enabled. Prevented deaths continue the same attempt. Disabling auto-restore leaves Discord in its new state and disarms Pulse; manually undeafen before enabling it again.

Windows input delivery cannot read Discord's voice state or confirm that Discord accepted the shortcut. A manual toggle mid-run, starting deafened, a conflicting global shortcut or a blocked keystroke can invert the result. This integration needs no account token or additional mod. Automatic progress triggers are disabled in platformer levels.

### Run statistics and save protection
A contact starts when a player/object pair appears in a lethal callback and was absent in the previous update. Multiple callbacks for sustained overlap count once. A clear update separates two hits on the same obstacle. Dual players have distinct identities. Accuracy is the percentage of sampled noclip updates with no lethal callback, rounded for display. It depends on update cadence. First and last percentages refer to contact starts. Out-of-bounds deaths lacking an obstacle and the game's integrity sentinel pass through. Snapshots show axis-aligned bounds; a rotated spike's rectangle can exceed its lethal shape.

Using noclip, nonstandard simulation speed or the StartPos switcher latches protection **until leaving the level**. Pulse sets test mode, intercepts percentage saving for that level, and replaces native completion with an Exit/Retry panel. This prevents an off-before-finish toggle from clearing the guard. The guard targets percent and completion paths. It is not a transactional rollback of coins, quests, attempts or writes by other mods. Use a disposable local level/save to verify behavior before relying on protection.

## Source map
| File | Responsibility |
| --- | --- |
| CMakeLists.txt / mod.json | Windows package and game/loader compatibility |
| src/UIManager.cpp | Tab dispatch, menu, navigation, slider and shortcut controls |
| src/Config.hpp | Typed defaults, persisted Geode values and range validation |
| src/PlayHooks.cpp | Attempt lifecycle, safe mode, simulation speed, HUD and results |
| src/RunStats.hpp | Independent contact de-duplication and accuracy calculation |
| src/HitboxSystem.hpp | Geometry snapshots using engine bounds |
| src/Practice.hpp | StartPos selection and guarded restart |
| src/AutoDeafen.hpp / .cpp | One threshold crossing per attempt and Windows shortcut delivery |
| tests/stats.cpp | Portable run-stat regression check |
| .github/workflows/windows.yml | Windows package build |

## Verification and remaining work
The portable C++ regression test passed on Linux. It covers duplicate callbacks, adjacent updates, simultaneous obstacles, re-entry, partial final samples and reset. Run with `g++ -std=c++20 tests/stats.cpp -o stats && ./stats`. The Windows workflow compiles and packages the mod. Steam runtime behavior, visual alignment and Discord delivery require in-game verification. Treat this as a source preview.

For Windows acceptance, first confirm a normal run saves progress. Repeat on a disposable level with noclip, hit a long obstacle, leave it, hit another, disable noclip just before finishing, then verify the results panel and unchanged best/rewards after relaunch. Repeat for speed and StartPos. Check both dual players, reset while an outline is visible, Tab while paused, exit during deafen, and re-enter with all assistance off. Compare normal music and practice synchronization after restart. Inspect alignment with both widescreen and narrow window sizes.

Replay/macro files, trajectory prediction, FPS control, trail rendering, arbitrary hotkey capture, menu search, alternate themes, backups and presets are deferred. No placeholder switches are shown for them.

## 0.2 tool desk
The Tab overlay groups run tools, visual effects and Discord settings into three simultaneous panels. Effects can independently suppress camera shake, death effects, spawn effects and spider dash effects. HUD studio exposes attempts, noclip deaths, accuracy, assisted status, progress, measured FPS, jump-input CPS, attempt and session wall time, coordinates, rendered frame count and session best. Timers include time spent paused. Session best resets on level exit. Position and visibility settings persist per label. The game’s own progress and attempt UI retain their native controls.

## 0.3 Windows preview
The primary menu drops from the top with clear gaps. Tab or a second assigned keyboard key closes it. Pulse settings include three color schemes, page-local search highlighting, optional search focus, interface scale, transition time and manual safe mode. Labels retains independent visibility and placement. Noclip accuracy now weights updates by gameplay time. Contact outlines refresh while the callback continues, with a configurable hold after contact ends.

Replay records jump and directional button transitions for both players on the simulation clock. Record/Play restart the current level. Save/Load use the named .pulse file under the mod save directory's replays folder. Use the same level and simulation settings for playback. Playback invokes assisted-session protection. This preview does not offer frame correction, deterministic randomness, JSON/GDR interchange or ruleset certification.

The screenshot review is a feature roadmap. Downloads of this version include only the controls present in its menu. General keybind assignment, draggable panels, full screenshot/display tooling, the full editor and cosmetic catalogue and other remaining categories continue as future work.

Screenshot capture is available on the Pulse page. It renders the game scene with the Pulse overlay temporarily hidden. Choose PNG file, Windows clipboard bitmap, or both. Open capture folder reveals saved images. Replay includes open-folder, clear and delete controls. Toggle editor UI applies only to the currently open editor.

Bindings supports keyboard capture and reassignment for nine toggles. Choose a key and then a feature. The same page lists assigned keycodes and permits removal. Editor shortcuts are disabled by default. The five pause-menu confirmation prompts are independent and off by default.

## 0.4 StartPos and settings
With StartPos Switcher enabled, Q and E cycle between the beginning and the level's existing StartPos objects. The lower-center arrow buttons do the same. Switching clears practice checkpoints and engages assisted save protection. Switcher settings live under the arrow beside its toggle. Smart StartPos infers the state from earlier portals in left-to-right order and can be enabled separately. It reads game mode, speed, size, mirror, gravity and dual state. It does not simulate nonlinear routes, teleporters, or trigger history.

Noclip also catches local death callbacks with no obstacle argument and direct player-death callbacks. When a death lacks obstacle geometry, only the player outline is drawable. Native integrity failsafes still run. In-game regression steps: hit a spike, the side of a solid block, and a low-ceiling squeeze; confirm the attempt continues and the saved best remains unchanged. Then test Q/E and the arrows on an editor copy with size, speed and mode portals before multiple start positions.

See [dropdown research](DROPDOWNS.md) for the verified option labels and grouping.
