# Pulse
A standalone MIT-licensed practice console for Geometry Dash on Windows. Press **Tab** to open or close the compact, six-column popup. Select a dropdown to reveal its controls. Search PULSE opens the dropdowns while searching and highlights matches. Pulse uses Geode and the game's installed fonts and panel texture. The repository contains original feature and UI code. It ships no game assets, Discord client, telemetry, updater or standalone network client; optional song downloads use the game's own download functionality. See [about.md](about.md) for the development disclosure.

## Build and install
1. Check the Steam game version. This release targets **Windows x64, Geometry Dash 2.2091, Geode 6.0.0**. Updated game executables require matching bindings and a new build.
2. Install current Visual Studio 2022 (MSVC 19.44 or newer) with Desktop development with C++, the Windows SDK and CMake 3.25 or newer. Install Geode CLI 4 or newer and the matching Geode loader for your game. SDK setup reference: https://docs.geode-sdk.org/getting-started/geode-cli
3. Extract Pulse. Open an x64 Developer PowerShell in the folder containing mod.json. Fetch the SDK and set its path for this shell:
   ```powershell
   git clone --recursive --branch v6.0.0 https://github.com/geode-sdk/geode.git ../geode-6.0.0
   $env:GEODE_SDK = (Resolve-Path ../geode-6.0.0).Path
   cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DGEODE_DONT_INSTALL_MODS=ON
   cmake --build build --config Release
   Get-ChildItem build -Recurse -Filter *.geode
   ```
4. Close Geometry Dash. Copy the resulting pulse.practicekit.geode into the game's geode/mods directory. Start the game and press Tab. To uninstall, close the game and remove that package.
5. Alternatively, the included Windows Actions workflow builds on push or manual dispatch when this project is the repository root. It requires network access for build dependencies. Download the Pulse-Windows artifact after a successful job.

## First run
Open **Tab → Noclip & hitboxes** for live hitboxes, hitboxes on death, the hitbox trail, individual colors, and wave effects. Death snapshots last until the next reset. Collision outlines flash when noclip prevents a death. The flash-time slider controls those contact marks. Under **Practice**, enable **Practice music sync** once to use the level's own song in practice across sessions. **Auto-download songs** fetches available tracks when opening a level.

The gameplay slider scales simulation time from 25–200%. Music tempo stays at its original rate. The Automation section cycles the optional noclip shortcut through unbound, F6, F7 and F8. The HUD shows the run counter, prevented deaths and clean-update percentage. Show HUD controls the Pulse labels. Enable Jumps or Replay state to show those values during a run. Each metric has its own switch and six screen anchors. Labels sharing an anchor stack automatically. Fresh installs start with the HUD hidden. Previous settings are respected.

### Discord on Windows
In Discord desktop, open User Settings → Keybinds and assign **F10** to **Toggle Deafen**. Remove conflicting F10 bindings. Begin undeafened and enable Auto-deafen in Pulse. Select the percentage under Automation. The mod sends one Windows F10 press/release when a classic level reaches the threshold. A normal death, restart, exit or completion sends the matching toggle if restoration is enabled. Prevented deaths continue the same attempt. Disabling auto-restore leaves Discord in its new state and disarms Pulse; manually undeafen before enabling it again.

Windows input delivery cannot read Discord's voice state or confirm that Discord accepted the shortcut. A manual toggle mid-run, starting deafened, a conflicting global shortcut or a blocked keystroke can invert the result. This integration needs no account token or additional mod. Automatic progress triggers are disabled in platformer levels.

### Run statistics and save protection
A contact starts when a player/object pair appears in a lethal callback and was absent in the previous update. Multiple callbacks for sustained overlap count once. A clear update separates two hits on the same obstacle. Dual players have distinct identities. Accuracy is the percentage of sampled noclip updates with no lethal callback, rounded for display. It depends on update cadence. First and last percentages refer to contact starts. Out-of-bounds deaths lacking an obstacle and the game's integrity sentinel pass through. Snapshots show axis-aligned bounds; a rotated spike's rectangle can exceed its lethal shape.

**Auto safe mode** comes on by default and latches protection for noclip, nonstandard speed, and live hitbox overlays until leaving the level. **Manual safe mode** protects a level even without an assist. StartPos switching and replay playback also latch protection. Pulse enables the game's test mode and intercepts level percentage and completion writes for the active level. The native completion panel adds gold Deaths and Accuracy rows for noclip runs. Select either row to view continuous collision intervals in order. Ranges show classic percentages or platformer times. The optional cheat dot tracks the current attempt. It turns red if the attempt uses noclip, a speed other than 1.0x, live hitboxes, a visible hitbox trail, or replay playback. Using a StartPos by itself keeps the dot green. Save protection can remain active across attempts until you leave the level. This does not roll back counters or writes from other mods.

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

Replay, FPS control, hitbox trails, hotkey capture, search and themes are implemented in later previews below. Trajectory prediction, backups and presets remain outside the documented feature set.

## 0.2 tool desk
The compact Tab menu has Level, HUD, Replay, Settings, Keys, Visuals and Bypass pages. Effects can independently suppress camera shake, death effects, spawn effects and spider dash effects. HUD studio exposes attempts, noclip deaths, accuracy, progress, measured FPS, jump-input CPS, attempt and session wall time, a local clock and the longest run this session with its start and end percentages. Timers include time spent paused. Session best resets on level exit. Position and visibility settings persist per label. The game’s own progress and attempt UI retain their native controls.

## 0.3 Windows preview
The primary menu drops from the top with clear gaps. Tab or a second assigned keyboard key closes it. Pulse settings include three color schemes, page-local search highlighting, optional search focus, interface scale, transition time and manual safe mode. Labels retains independent visibility and placement. Noclip accuracy now weights updates by gameplay time. Contact outlines refresh while the callback continues, with a configurable hold after contact ends.

Replay records jump and directional button transitions for both players on the simulation clock. Record/Play restart the current level. Save/Load use the named .pulse file under the mod save directory's replays folder. Use the same level and simulation settings for playback. Playback invokes assisted-session protection. This preview does not offer frame correction, deterministic randomness, JSON/GDR interchange or ruleset certification.

The screenshot review is a feature roadmap. Downloads of this version include only the controls present in its menu. General keybind assignment, draggable panels, full screenshot/display tooling, the full editor and cosmetic catalogue and other remaining categories continue as future work.

Screenshot capture is in the Screenshot section. It renders the game scene with the Pulse overlay temporarily hidden. Choose PNG file, Windows clipboard bitmap, or both. Open capture folder reveals saved images. Replay includes open-folder, clear and delete controls. Toggle editor UI applies only to the currently open editor.

Bindings supports keyboard capture and reassignment for nine toggles. Choose a key and then a feature. The same section lists assigned keycodes and permits removal. Editor shortcuts are disabled by default. The five pause-menu confirmation prompts are independent and off by default.

## StartPos and settings
With StartPos Switcher enabled, Q and E cycle between the beginning and the level's existing StartPos objects. The bottom-center buttons do the same. Switching clears practice checkpoints, restarts music at the selected spawn, and engages assisted save protection. In classic levels, Smart StartPos infers game mode, speed, size, mirror, gravity, and dual state from portals to the left of the marker. Platformer levels use their authored StartPos settings. Nonlinear routes, teleports, and trigger history require setting the marker manually.

Noclip also catches local death callbacks with no obstacle argument and direct player-death callbacks. When a death lacks obstacle geometry, only the player outline is drawable. Native integrity failsafes still run. In-game regression steps: hit a spike, the side of a solid block, and a low-ceiling squeeze; confirm the attempt continues and the saved best remains unchanged. Then test Q/E and the arrows on an editor copy with size, speed and mode portals before multiple start positions.

See [dropdown research](DROPDOWNS.md) for the verified option labels and grouping.


## Bypass

**FPS bypass** applies a 60–360 render FPS target and temporarily disables VSync. **One-attempt completion** grants normal completion to a clean practice run that starts at the beginning and reaches the end without loading a checkpoint. Practice music, automatic song downloads and Speedhack each have controls in the popup.


## Display options

**Noclip & hitboxes → Layout mode** hides decorative objects, level glow, particles, and shaders during play. Gameplay objects retain their normal collision and trigger behavior. Layout mode counts as an assist for the cheat indicator and Auto Safe Mode.

- **Noclip & hitboxes → Noclip tint** flashes on a prevented death. Open its settings for color, opacity and flash duration.
- The **Hitbox colors** section contains the hitbox color settings. Solid and custom wave trails can be combined. Disable wave pulse to use a constant wave width.
- **HUD → Accurate percentage** formats the game's classic level progress with 0–6 decimal places.

**Speedhack** takes a multiplier from 0.1x to 10x and changes the speed of gameplay and menus. **Sync audio to speed** also applies the multiplier to game audio, including menu music. **Display & speed → Game transition speed** accepts 25–400%, with 100% as the default. **Interface → Interface scale** accepts 50–140%. Select Apply to save either entry. **Vertical sync** controls the native VSync setting.

### Access and editor overrides

The Bypass access controls cover The Challenge, the Keymaster room, main demon levels, the Treasure Room, icons, shops and vaults. Reopen the relevant game screen after changing an access toggle. Pulse overrides access checks at runtime. The game still handles currency, purchases, and rewards.

The editor slider override lets standard sliders move beyond their visible track. The text-length override raises native editor text input limits to 8,192 characters. The Music section accepts a downloaded song ID for the menu or practice music. Enter 0 to restore that slot's default. Practice Music Sync takes precedence while enabled.

The hitbox trail samples inner and outer player outlines at collision checks. **Noclip & hitboxes → Trail samples** accepts a whole number from 4 to 480 per player. Select Apply to save. **Noclip & hitboxes → Highlight click frames** marks jump presses, and **Hitbox colors → Click highlight color** sets their color.

Under **Noclip & hitboxes**, enable **Hitboxes on death** to use **Death object only** and **Show during noclip**. The first shows the player and the obstacle involved. The second uses the collision flash duration for prevented deaths. **Effects → No portal circle** suppresses the activation circle during play.

## Practice and cosmetics

In **Practice**, enter a **Respawn delay (seconds)** from 0 to 10 and select **Apply**. Clear the field and apply to restore the game's default. **Infinite practice checkpoints** keeps older checkpoints past the game's usual limit for the current practice session. You can still remove checkpoints with the normal controls.

Screen and camera, player, and effect controls share the third column. **Hide pause menu** hides the panel while the game stays paused. Press Escape to resume or use Tab to turn the option off. **No camera** blocks scripted camera triggers while keeping normal camera follow. **No camera zoom** targets scripted zoom separately. Restart the attempt to clear camera settings that were applied before enabling those options.
