# MPC DJ 1.3.9 · ARM64

## Platter and crossfader reliability

- Faster live controls use a 16-audio-frame interval. Manual fader animation is limited to 60 updates per second. Cut transitions still update immediately.
- Under heavy MIDI traffic, the plugin prioritizes platter lifts and cut releases. Scratch Capture reserves space for both releases, including the final flick and fader data. Extreme overload can still drop intermediate messages.
- If a grab or cut gets stuck, release A13 and tap **STOP** inside MPC DJ. Start the deck again. Existing recordings with a missing lift may need a fresh pass or an edit restoring CC108 to zero.

Back up **VST/samples** and install the complete **MPC-DJ-1.3.9-mpc-aarch64.zip** with its matching skin. Test on a project copy.

## Pad Perform setup for Banks A–D

1. Select the MPC DJ track and open **Pad Perform** on the MPC. Set **Type** to **Chromatic**, **Root** to **C**, **Octave** to **0** and **Banks** to **Continuous**. If the Scale field is visible, leave it on Major. Chromatic is the Type setting.
2. Stop playback. In MPC DJ open **PAD MAP**, tap **AUTO MAP A–D**, then press physical **A01** once. If A01 reads 24, the banks span 24–39, 40–55, 56–71 and 72–87.
3. Tap **CHECK PADS** and verify D14, D15 and D16. With A01 at 24, they should read 85, 86 and 87. Tap **CANCEL / EXIT CHECK** to resume playing.
4. Tap **SAVE DEFAULT** for new instances and save your project separately. Existing MIDI clips keep their original notes. Try a project copy before remapping.

## Record the touchscreen

All 55 scratch presets now send MIDI, including repeated taps. Open MPC DJ once, then enable **Track** for **SC1000 Touch MIDI / Scratch Capture** in **Preferences → MIDI/Sync**. Select that input on the armed plugin track, keep channel 16 intact and turn **Monitor** and **Timing Correct** off. Use sequencer **REC** or **OVERDUB**. Automation Write can stay off.

In List Edit, look for **CC118** for screen presets and **CC119** for A13 press and release. Physical pads still record notes. Screen presets work before mapping physical pads.

## Verification

The software tests covered 10,000 simulated grabs across 44.1 and 48 kHz and 2,000 full MIDI output queues with both release orders. No stuck releases or fully silent strokes occurred in the revised grab test. Physical MPC testing is still pending.

## Install on the Key 37 Gen 2 or Live III

1. Close MPC DJ. Back up the entire old plugin folder, including VST/samples.
   Move it outside VST2 Plugins and any other scan locations.
2. Copy the folder named VinylG2 - VST - MPC DJ from portable into VST2 Plugins
   on your storage device. Copy your previous VST/samples contents, including
   hidden profiles, into the new VST/samples folder. Use the bundled skin and
   binary together. Keep just one copy in scan locations.
3. Rescan or restart. Open MPC DJ and check for PAD MAP. To roll back, restore
   your previous folder and project backup. Older builds ignore the new CCs.

## Record screen presses first

No pad mapping is required for touchscreen recording. Open MPC DJ, load a sample,
and choose a cue with sound after it. Open Preferences > MIDI/Sync and enable
Track for SC1000 Touch MIDI / Scratch Capture. On the armed MPC DJ instrument
track choose that port as MIDI input, All channels, Monitor Off and Timing
Correct off. Keep channel 16 intact on playback. Leave Automation Write off.

Start the MPC sequencer with REC + PLAY START or OVERDUB. On screen, tap A01,
B01 twice, C01, then D16. Allow time for each to play. During D16 hold A13
briefly and release before stopping the sequencer. Rewind to before the first
cue. In List Edit, expect CC114 for A01, four CC118 events and two CC119
events. If you also tap STOP CUTS, expect another CC118. Use the same sample,
cue positions and plugin tempo for playback. The latest tap restarts the deck.
The messages trigger routines, so keep them as discrete events without thinning,
smoothing or drawing ramps. Check both cut edges if playback sounds muted.
A screen preset appears as MIDI CC data. Physical pad hits remain MIDI notes.
If hits double, check that the return port is not monitored back into the plugin.

## Assign the physical pads

1. On the MPC DJ track set Pad Perform to Chromatic, root C, octave 0, Banks
   Continuous. This setting is made on the MPC. Keep the layout unchanged.
2. Stop playback. Open PAD MAP, tap AUTO MAP A–D and hit physical A01 once.
   A starting note from 0 to 64 fits. A01 = 24 gives A 24–39, B 40–55,
   C 56–71 and D 72–87. Active takes and separately learned cuts are protected.
3. Tap CHECK PADS. Play A01, B01, C01 and D14–D16 and check the displayed
   assignments. This is a silent mode. Press CANCEL / EXIT CHECK when finished.
   Auto Map assumes a consecutive range. If two pads actually send the same
   note, adjust Pad Perform first. Check that physical notes reach this track.
4. To change one assignment, select its bank on PAD MAP, tap EDIT beside the
   destination and press a free physical note. If the note is in use, the
   display names its owner. Use CANCEL to leave learn mode without a change.
5. SAVE DEFAULT writes all 64 assignments to VST/samples/.mpc-dj-pads-v1 for
   new instances. Save the project separately for project recall. Existing
   project maps take precedence. Earlier recorded notes are not transposed.
6. Use MANUAL under PAD MAP for custom 16-note banks. Select LEARN A, B, C or D
   and press the 16 pads in order from bottom left to top right. DJ MIDI is
   for external controllers. Fader cut-in is now under M7G > CONTROLS.

## MIDI reference

Channel 16 CC118 sends a single command per press. Subtract 64 if the value
is 64 or greater. This alternating offset keeps repeated taps distinct.
1 stops cuts, 2–5 trigger A09–A12, 6 triggers B01, 7–9 trigger A14–A16,
10–24 trigger B02–B16, 25–40 trigger C01–C16, 41–56 trigger D01–D16.
57/58 hold and release Cue, 59 sets Cue, 60 resets pitch, 61–63 change RPM.
CC119 is A13 down (127) and up (0). The eight Hot Cues, transport and platter
still use their previous channels and CC numbers. Scratch Capture covers
performance controls. Import, mapping, TAKE REC and file management stay local.
The sequencer's record button is separate from the plugin's TAKE REC.

## Deck notes

On M7G, trigger Transform or a Bank D routine with the physical pads. The fader cap follows the programmed cuts and A13. Drag it during a preset to change the open position. Reversed fader mode also reverses the closing direction. A preset without cuts leaves the cap at your chosen position. The display uses a read-only parameter at index 247, separate from the manual fader and recorded MIDI. The host screen may skip very short cuts. Use the complete new skin and plugin together.

The 64 touchscreen pads now measure 294 × 90. Main deck cue targets measure 105 × 42, and the transport buttons sit below the platter. Scratch Capture sends deck PLAY and STOP on channel 16 as CC 109 values 126 and 1. The plugin also reports a Motor automation edit. For a first test, use sequencer REC with automation write off. Record PLAY, STOP, PLAY, STOP without touching the platter. Rewind and check CC 109 in List Edit.

MPC DJ checks for live controls every 16 frames or sooner while rendering and recovers early motion after the host confirms a platter touch. Live platter and crossfader ramps are 16 frames. At 48 kHz each interval is 0.333 ms. The host buffer and physical touchscreen add their own delays.

A touchscreen scratch instrument for standalone 64-bit MPCs, with a
velocity-controlled platter, a performance crossfader, eight Hot Cues, and
Scratch Takes with stereo 24-bit WAV export. Bring your own audio.

Use MPC OS 3.10.1 or later with External Plugin Support enabled for the
documented no-root installation. This is a Gen2 release, not a desktop VST.
The plugin can read local touchscreen events and open an ALSA MIDI output for
sequencing. It stores bank metadata and user-created exports on device storage.
The plugin itself does not change firmware or restart the MPC.

v1.3.9 keeps VST2 ID `VnRT`, the original 248 parameter indexes, Scratch
Capture MIDI, and reads older projects. Save a separate project copy for v1.3.9. DJ MIDI Learn is optional. This is an
independently maintained plugin, not an Akai or inMusic product.

## Banks C and D

In BANK A, open the BANK C or BANK D subpage. Load your own sound and
select a cue in Bank A. Tap a preset to play once from that position. Tap again
to restart. STOP CUTS returns to manual control. A13 cuts audio while held.
Lengths use the plugin tempo. A sample with at least 0.3 seconds of sound after
the cue gives the full motion room to play.

Both new banks start in TOUCH ONLY to leave your working A and B setup intact.
For physical pads, open PAD MAP > MANUAL, choose LEARN C and press C01 through C16 in order. Repeat with
LEARN D and D01 through D16. Save a project copy. Each pad needs a unique note.
If a note is in use, the prompt stays on that pad. CANCEL keeps the previous map.
MIDI OFF clears that bank's physical map and leaves the screen pads available.
Use PAD MAP for automatic assignment. Mapped pads take precedence over overlapping keyboard sample
shortcuts and may move the alternate hot cue notes shown on the deck. A recorded
take on an overlapping MIDI note has priority. If the MPC does not send 16 distinct
notes in a bank, use the screen pads or adjust the pad note range before learning.
Check older projects on a copy before saving. Keep the working 1.2.1 folder backed up.

| Pad | Bank C | Beats | Bank D | Beats |
|---|---|---|---|---|
| 01 | Double Punch | 1 | Autobahn Relay | 4 |
| 02 | Pullback Tear | 1 | Triplet Orbit | 4 |
| 03 | Swing Chirps | 1 | Scribble Switch | 4 |
| 04 | Split Return | 1 | Crab Counter | 4 |
| 05 | Crab Return | 1 | Five Over Four | 4 |
| 06 | Triplet Rise | 1 | Stutter Weave | 4 |
| 07 | Swing Orbit | 1 | Flare Cascade | 4 |
| 08 | Stutter Flare | 1 | Reverse Ladder | 4 |
| 09 | Chirp Mirror | 2 | Speed Break | 4 |
| 10 | Reverse Crab | 2 | Orbit Exchange | 4 |
| 11 | Scribble Drag | 2 | Drag to Sprint | 4 |
| 12 | Stop Time | 2 | Cross Rhythm | 4 |
| 13 | Swing Doubles | 2 | Cut Conversation | 8 |
| 14 | Flare Ladder | 2 | Double Time | 8 |
| 15 | Reverse Drag | 2 | Backspin Relay | 8 |
| 16 | Stab Finish | 2 | Grand Finale | 8 |

## Bank B
Select a cue in Bank A, then switch to physical Bank B or the BANK B subpage of BANK A.
B01–B13 last one beat at the plugin tempo. B14–B16 last two. Tap again to restart.
The lower row starts at B01. The upper row ends at B16.

| Pad | Preset | Pad | Preset |
|---|---|---|---|
| B01 | Flare | B09 | Chirp Flare |
| B02 | Reverse Stab | B10 | Delayed Flare |
| B03 | Two-Click Flare | B11 | Double Tear |
| B04 | Orbit | B12 | Crab Orbit |
| B05 | Boomerang | B13 | Triplet Chop |
| B06 | Scribble | B14 | Autobahn Mix |
| B07 | Three-Click Flare | B15 | Chirp Orbit |
| B08 | Double Chirp | B16 | Stab Tear Flare |

The default assumes C-major Notes continues from A16 to MIDI notes
52, 53, 55, 57, 59, 60, 62, 64, 65, 67, 69, 71, 72, 74, 76, 77.
These take priority over older keyboard shortcuts, including cue notes 60 and 62.
Check existing MIDI clips before saving. For another layout, learn Bank A first,
then choose PAD MAP > MANUAL > LEARN B and press B01 through B16 in order. Use different notes
for each bank. A duplicate keeps the same step active. CANCEL keeps the old map.
Save the project to retain the mapping. RESET B restores the C-major assumption.

## Install or roll back

1. Save your project and back up the full previous plugin folder, especially
   **VST/samples**. Close MPC DJ before replacing it.
2. Unzip the ARM64 install ZIP. Copy **portable/VinylG2 - VST - MPC DJ**
   into **VST2 Plugins** at the root of your USB drive or the MPC's user
   storage. Move the old MPC DJ folder outside all scan locations first,
   then copy your own files into the new **VST/samples** folder.
3. Enable **Preferences > Enhancements > External Plugin Support**.
   Rescan or restart, then choose **External Plugins > MPC DJ**.
   Try a copy of your project first.
4. To roll back, remove this version from the scan location and restore the v1.3.4
   folder or download the [v1.3.4 release](https://github.com/bigdoodah/mpc-dj/releases/tag/v1.3.4).
   Both versions use **VnRT**, so do not scan them side by side.

## Map a MIDI controller

For the digital DJ hardware presets, see the [controller preset guide](docs/controller-presets/MPC-DJ-Controller-Preset-Guide.md).

1. Enable the controller as a **Track** input in the MPC's MIDI settings,
   then route it to the MPC DJ instrument track. For live mapping and playing,
   make sure the track is monitoring the controller. Set the controller to a
   channel from **1–15** and choose an otherwise unused input address.
2. Open **DJ MIDI** on the plugin screen. Pick a profile and a control, tap
   **LEARN**, then move the knob or press the button. The page shows the
   assigned channel, CC, note, or pitch bend. **CLEAR** removes the selected
   assignment. **CANCEL** exits Learn without changing it.
3. For **Jog**, set **FORMAT** to match the controller. Try both directions,
   then adjust **SENSITIVITY** and **NORMAL / REVERSE**. If the controller
   sends a touch note or CC, assign **Touch** separately.
4. Tap **SAVE PROFILE** and check for **Profile saved**. Use one of four
   slots for each setup. The plugin opens on slot 1. Saved profiles are
   device-local, not part of a project. To back them up, copy the hidden
   `.mpc-dj-controller-*.conf` files from **VST/samples**.
   The included `VST/dj-controller.conf.example` shows the optional manual
   format. The original prototype file `VST/dj-controller.conf` is read
   as the fallback for slot 1 until you save slot 1 from the screen.

Supported jog input is 7-bit CC (absolute wrap, absolute linear, two's
complement, offset binary, or sign magnitude) and 14-bit absolute pitch bend.
Crossfaders accept CC or pitch bend. Touch, Play, Stop, main Cue, and Cue 1–8
accept Notes or CC gates. Note On with zero velocity is a release. Use values
64–127 to press and 0–63 to release a CC gate. Sensitivity and direction on this page apply to Jog. MIDI Learn learns the MIDI address, not the jog encoding.
A dedicated touch signal gives immediate braking and a true lift. Without
one, the first motion starts a grab and about 48 ms of inactivity infers the
lift. Both use the same signed SC1000 speed and momentum model. A quiet stop
or a single jump does not produce a flick.

The mapper consumes only assigned messages outside of Learn. Other messages
retain their original behavior, including Bank A and the existing CUT Learn.
Use a dedicated controller channel and avoid learning a message you already
use for Bank A on that channel. Channel 16 is reserved except that CC 8 may be explicitly assigned to Crossfader. Scratch Capture CC 102–117 is unchanged. There is no HID, SysEx, paired 14-bit CC/NRPN or automatic
device detection. Profiles in the companion preset pack are based on documented or published MIDI maps, and are not verified on physical controllers.

## Export a scratch take as WAV

1. Record a Scratch Take and press **END**. Reopen **BANKS → TAKES**.
2. Select **TAKE 1–4** and tap **EXPORT WAV**. The display shows the saved
   filename or tells you if the take or its original source sample is missing.
3. Find the stereo 24-bit WAV at **VST/samples/MPC DJ Exports** within the
   installed plugin folder. In MPC DJ use **IMPORT → Samples → MPC DJ Exports**.
   Install on a writable drive and keep the original sample in its take slot.

This exports the saved Scratch Take as heard in PREVIEW, including its cuts and
reverse moves. It does not bounce the MPC sequence, other tracks, or mixer FX.
Record or bounce those separately on the MPC.

## Record touchscreen controls as MIDI

1. In **Standalone Mode**, open MPC DJ once. In **Preferences >
   MIDI/Sync** enable **Track** for **SC1000 Touch MIDI / Scratch Capture**.
   The name may be displayed as just **SC1000 Touch MIDI**.
2. On the MPC DJ track, choose that port as **MIDI Input**. Use
   **All** input channels (or **16**). Keep MIDI channel 16 for playback if
   the track offers a channel override. Set the track's **Monitor** to **Off**
   before arming it, so the live scratch isn't echoed back to the plugin.
3. Turn off **Timing Correct (TC)**. Record with the MPC transport and use
   the MPC DJ touchscreen. When a controller is connected, mapped gestures
   and commands also feed Scratch Capture. For controller recording, the MPC
   must forward the original controller input live while recording the return
   port without monitoring channel 16 back into that track. If the track
   cannot separate these routes, capture a Scratch Take or use the documented
   touchscreen-only Scratch Capture route. Rewind to before the first grab to replay.
   Use the same loaded sample and slot. **Automation Write is not needed.**

The track records Play, Stop, main Cue, Hot Cues 1–4, sample start, signed
wheel speed, grab, lift/flick, and fader changes during the scratch. The
motion writes are rate-limited, so this isn't a sample-accurate audio
recording. The sequencer sees MIDI CC data rather than named automation
lanes. Preserve the whole set of paired CCs and both contact edges when
moving or copying an event group. Starting mid-gesture is not supported.

On channel 16, CC 102–103 = start, 104–105 = speed, 106–107 = flick,
108 = grab/lift, 109 = motor, 110 = fader and 113–117 = Cue and Hot Cues 1–4.
CC 109 values 0 and 127 remain scratch motor snapshots. Preserve the exact
values 126 for PLAY and 1 for STOP. Older CC 111/112 clips still replay.
Use v1.3.3 or later for new transport clips because earlier versions ignore standalone
CC 109 events. CC 90–93 carry Hot Cues 5–8. No VST MIDI-out routing, network, extra service,
or computer is needed. The port uses the standalone system's ALSA sequencer
and does not modify firmware. If the port cannot open, live scratching and
Scratch Takes still work, and the previous VST automation output remains
available. When the MIDI port opens, it takes over publication of new
scratch motion to avoid recording the same pass twice.

## Record a scratch take

1. Load your source sample. In **BANKS > TAKES**, choose one of four slots.
   Go back to **M7G** and tap **TAKE REC**. Press **PLAY** or grab the platter to start recording.
   **STOP** records the brake. Press **PLAY** again to resume in the same take.
   Tap **END** after the last motion or coast
   you want to keep. END saves over the selected take. Each take is up to
   about 12 seconds. Tapping END before PLAY or a grab preserves the previous take.
2. On **BANKS > TAKES**, tap **PREVIEW** to listen. Tap **LEARN PAD**, then
   press an unused MPC pad in Notes mode. You can also trigger the default
   MIDI notes **96–99**. Existing Bank A, cue and cut assignments keep
   priority. A conflicting note won't be learned.
3. Record that **one pad hit** into an MPC sequence. Automation Write is not
   needed. A Note On replays the entire take. The length of the note doesn't
   cut it off. The next hit restarts it. **END** or the deck's **STOP** cancels
   playback. The latest phrase takes priority if triggers overlap.

The take remembers where the sample started, how it moved, and the cuts.
It is a compact control trajectory, not a rendered WAV. Recording and
sequencing are separate: capture the phrase first, then place its trigger
on the grid. The project stores the take and its pad note. Keep the original
sample and its slot available. Switching source while recording ends that
take. Clip length is recorded in seconds rather than stretched to tempo.
There is no individual-move editor in this version. If you want a different
performance, record over that slot or use another one.

The **Scratch Start**, **Scratch Motor**, **Scratch Speed**, **Scratch Flick**,
**Scratch Cut**, and **Scratch Grab** automation lanes from v0.6.1 remain playable. New VST automation
is published only when the MIDI port is unavailable and no take is recording. If rolling back to v0.6.1, open a project copy
saved before adding any takes, as the older build cannot load the appended
take data.

## Streamlined controls

The **TEST** and **WAVE** pages are removed. Use **M7G** to scratch and
**IMPORT** to load samples. Cues and Scratch Takes are unchanged. **M7G > CONTROLS**
is the page for crossfader cut-in. Legacy MIDI and host
parameter IDs remain available for existing projects.

The VST only opens the local touchscreen read-only and never grabs or injects
input. The existing M7G XY control identifies the active deck and confirms that
a touch started on it. The native reader then follows one contact using kernel
timestamps and a signed angular path around the spindle. RAW motion follows the
screen's physical clockwise and counterclockwise direction. While held, the
record's playback rate follows the signed hand velocity, measured between
touch updates. The audio and artwork follow the same rate. Slowing or reversing
the finger changes playback speed, without a target-position catch-up. A
stationary held finger stays silent after the movement settles. An intentional
flick uses measured release speed and always-on friction. A tiny nudge
still moves the platter under the finger but cannot start a roll. The release
requires multiple agreeing samples and enough travel, and does not treat
coordinates reported on the lift itself as motion. On an ordinary release,
the platter parks with STOP active. With PLAY on it resumes at its set speed
without a pitch climb, using the existing gain ramp to avoid a click.
A slower lift during PLAY returns to the set speed instead of dragging
the record toward zero. A deliberate backspin still coasts backward and
hands back to PLAY as it nears zero, without a long near-silent transition.
If MPC reports a touchscreen lift but evdev misses the release, a short
grace period allows native UP to arrive before falling back to a clean
release without invented momentum. A held finger with no lift signal
remains grabbed. A second finger never takes over the platter.

**Hardware status** — The author reported improved response with v1.3.6 on an MPC Live III. The Key 37 G2 and individual controller combinations still need testing. No hardware latency measurement is available.
If the reader cannot claim an M7G gesture, host XY input still works and uses
the same held-speed model and always-on momentum. Neither reference project verifies this
plugin on a Key 37 G2.

If a connected reader stays **RAW READY** after several clear platter swipes,
the screen mapping may differ on that firmware. `VST/raw-touch.conf` defaults
to `rotate=90` (a portrait-panel assumption from the earlier Key 37).
For a landscape evdev panel, try `rotate=0`; 180 and 270 are also accepted.
`invert_host_y=-1` (the default) learns the host's Y direction from a recent
matching raw and host move. If the host fallback turns backward, set
`invert_host_y=1` for bottom-to-top or `0` for top-to-bottom. This setting
affects host alignment, not physical raw-touch clockwise/counterclockwise
rotation. Restart the MPC after changing the file. Set `enabled=0` to use host XY
only, or return to the unchanged stable plugin. Momentum remains on in either
input path.

Design references: **Pseudo X/Y pad for Akai MPC community plugins**, by L'Cronx
(https://github.com/sunskiefer/Pseudo-X-Y-pad), demonstrates an evdev reader in
a community plugin on Force. **mpc-addin-remote**, by Jacob Sabella
(https://github.com/jacob-sabella/mpc-addin-remote), describes touchscreen
discovery and panel orientation on the earlier MPC Key 37. This build does not
include either add-in, their overlay, remote server, or input injection.

## Play

- **IMPORT** > Samples, Internal, USB/SD, Recent, or Favorite. Select a local
  file, **Audition** if needed, and press **Load to Platter**. The deck starts
  stopped and empty. WAV (PCM or float), MP3, M4A, FLAC, and the audio track
  from MP4 all work with this one install. The limit is the first 45 seconds.
- On **M7G**, grab the grooves at any angle and rock that section back and
  forth. The initial touch does not jump the sample. The spindle has a small
  quiet zone to avoid a false half-turn when crossing the center. To try the
  release, flick backward over the grooves with PLAY on, then try a faster
  flick with PLAY off. Press STOP to cancel the active coast and brake normally.
- Default physical Bank A map is Notes, C major at C0 (Key 37 G2).
  A01–A08 select hot cues. A09–A12 play Baby, Forward, Chirp and Transform.
  Hold A13 to cut and release to resume. A14–A16 play Crab, Tear and Stab.
  Holding does not loop and lifting early does not cut off the scratch.
  Press again to restart immediately. CC20 triggers once on each rising
  edge. Learn CUT on a spare MIDI note. Use **PAD MAP > MANUAL** if Live III or your chosen
  Pad Perform layout sends different notes.
- The eight **CUE** pads trigger on touch or MIDI Note On. Press **ARM** and
  then a cue pad to store the current position. The default MIDI notes are
  **88, 61, 89, 63 and 92–95**, respectively. If a learned pad or CUT uses one of
  those notes, the affected cue gets a free note in the **88–127** range.
  The number under each pad shows its current assignment. Note Off never
  retriggers a cue. The dedicated CC15–18 cue shortcuts still work.
- MIDI **CC23** controls absolute platter angle. Map a wheel that sends
  absolute values, not relative jog increments. One turn is 0–127, with
  wraparound at the seam. Use **CC3** at 127 to grab and at 0 to let go.
  **CC1** remains the existing scratch-velocity control by default.
- MIDI **CC24** goes to a position in the loaded sample (0 = start,
  127 = end). Waveform scratching and scrubbing are no longer on the screen.
- FFmpeg is already in the plugin's `VST/bin` folder. It uses one decoder
  thread and one filter thread during compressed-file import or audition. Its
  job ends before the decoded PCM is used for playback. Scratching reads PCM
  directly. WAV uses the built-in reader. No separate install is necessary.
  See `third_party/ffmpeg` in the repository for the matching FFmpeg source;
  the MPC only needs the plugin folder.

## Build and source

- `ZIG=/path/to/zig ./build_sc1000.sh` builds an AArch64 Linux VST2 shared
  object targeting glibc 2.17 with Zig 0.15.2. `python3 native/make_skin_m7g.py`
  regenerates the native MPC skin (Pillow, NumPy, and DejaVu fonts). Run
  `python3 native/make_phrase_skin.py` to add the take controls, then run
  `python3 native/trim_performance_skin.py` and `python3 native/dj_ui.py` to produce the shipped page layout.
- The SC1000 Lab audio voice is adapted from rasteri/SC1000, itself based on
  Mark Hills's xwax, and is licensed GPL-2.0-only. This combined plugin is
  distributed under GPL-2.0-only. The original notices and text are under
  `native/sc1000`. Independent MPC-origin files retain their MIT notices.
  The source includes code, artwork generators, skin files, and test fixtures.
- The bundled FFmpeg executable is built without network protocols, under
  LGPL-2.1 or later. Its matching source and build information are included.
