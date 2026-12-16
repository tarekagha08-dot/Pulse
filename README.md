# Pulse
Your new favorite free MegaHack alternative! Pulse provides features similar to that of MegaHack, that other alternatives might not have already implemented. This is a work in progress, with many new changes coming soon. Feel free to give feedback or even new ideas by contacting me on discord @number1syrian!

<img width="1876" alt="Pulse ingame menu" src="https://github.com/user-attachments/assets/645f0d56-9dac-487e-a7e0-02f0b3d84f7f" />

# Version
Pulse currently targets the newest version of Geometry Dash! And it is also currently compatible with geodes newest version. 

## First run
**Noclip** Many features including noclip are very useful for quality of life and just general enjoyment in the game, I would recommend trying out noclip to learn levels if you have never used it before. **Speedhack** Changes the games speed through latching and it slows the game down and speeds it up. 

The gameplay slider scales simulation time from 25–200%. Music tempo stays at its original rate. The Automation section cycles the optional noclip shortcut through unbound, F6, F7 and F8. The HUD shows the run counter, prevented deaths and clean-update percentage. Show HUD controls the Pulse labels. Enable Jumps or Replay state to show those values during a run. Each metric has its own switch and six screen anchors. Labels sharing an anchor stack automatically. Fresh installs start with the HUD hidden. Previous settings are respected.

### Discord on Windows
Pulse also offers an Auto-Deafen feature where you can set the percentage at which the mod will trigger your deafen through a set key bind with the Discord app or site. This, however, currently cannot read whether or not you are already deafened, so manual toggles could change how the feature works for you. 

### Run statistics and save protection
A contact starts when a player/object pair appears in a lethal callback and was absent in the previous update. Multiple callbacks for sustained overlap count once. A clear update separates two hits on the same obstacle. Dual players have distinct identities. Accuracy is the percentage of sampled noclip updates with no lethal callback, rounded for display. It depends on update cadence. First and last percentages refer to contact starts. Out-of-bounds deaths lacking an obstacle and the game's integrity sentinel pass through. Snapshots show axis-aligned bounds; a rotated spike's rectangle can exceed its lethal shape.

**Auto safe mode** comes on by default and latches protection for noclip, nonstandard speed, and live hitbox overlays until leaving the level. **Manual safe mode** protects a level even without an assist. StartPos switching and replay playback also latch protection. Pulse enables the game's test mode and intercepts level percentage and completion writes for the active level. The native completion panel adds gold Deaths and Accuracy rows for noclip runs. Select either row to view continuous collision intervals in order. Ranges show classic percentages or platformer times. The optional cheat dot tracks the current attempt. It turns red if the attempt uses noclip, a speed other than 1.0x, live hitboxes, a visible hitbox trail, or replay playback. Using a StartPos by itself keeps the dot green. Save protection can remain active across attempts until you leave the level. This does not roll back counters or writes from other mods.

## Additional Features

- Customizable HUD statistics
- Replay recording and playback
- Custom keybinds
- Screenshot capture
- Three customizable color schemes
- Adjustable interface size
- Pause menu confirmation prompts
- Cosmetic and visual customization
  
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

## Planned Features
- Trajectory prediction
- Custom settings presets
- Level backups
- Further interface customization
- Community-requested features

## Disclaimer

Pulse is intended for practice, accessibility,
and quality-of-life improvements. Please use
gameplay assists responsibly.

## License

Pulse is free and open source under the MIT License.

## Development

I designed this mod and directed its development.
AI tools were used to help write the C++
implementation, since C++ isn't my primary
language (I mostly work in Python).
I tested the mod in-game and reviewed the code
I shipped.
