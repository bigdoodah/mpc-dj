# MPC DJ v1.5.0 · Eight cues across multiple samples

Use the same eight hot cues for any combination of samples and start points. No extra pad bank is required. The platter plays one source at a time.

## Try it

1. Leave **CUE FILES ON**. Load a vocal with **IMPORT → Load to Platter**. Find a phrase, tap **ARM**, then press **A01**. Move to a second phrase and use **ARM** and **A02**.
2. Load a drum break. Set **A03** the same way. A01 and A02 still recall the vocal.
3. Press A01, find another phrase, then use **ARM** and **A04**. You can use the touchscreen or physical pads. Reassigning a pad changes only that pad.

To assign a whole file directly, select it in IMPORT, tap IMPORT again for **CUE FILES**, and tap **ASSIGN** beside the pad. Wait for the filename. **CLEAR** removes that link and returns the pad to its regular marker on the current main record. **TOGGLE CUE FILES** temporarily switches to the original markers. The asterisk indicates a linked file.

## Physical pads A–F

On the MPC DJ track, open Pad Perform. Choose **Chromatic** as Type, **C** as Root, **0** as Octave and **Continuous** for Banks. Leave Scale on Major if shown. Stop playback. In MPC DJ, select **PAD MAP → AUTO MAP A–F**, press **A01** and aim for note **24**. Use CHECK PADS to verify B01 = 40 and F16 = 119. Exit Check to play. Existing working maps need no changes.

## Installation and project safety

Download **MPC-DJ-1.5.0-mpc-aarch64.zip** for standalone MPC. Back up your projects and plug-in folder. For manual installation, move the old folder outside the scan locations and copy the entire **VinylG2 - VST - MPC DJ** folder from **portable** into **VST2 Plugins**. Restore your VST/samples contents including hidden settings. Restart or rescan. The official 1.5.0 release retains the C2 build identifier.

Save a project copy after the filenames appear. Linked cues save file paths and positions. Keep the audio in place and copy linked files separately when moving devices. Pack Bank covers the main record slots only. Export any legacy Scratch Takes in 1.3.9 before saving in this version.

On the Key 37 G2, try **IMPORT → INTERNAL → Storage** or **User Data**. On Live III, try **NVMe**. The browser shows folder and audio counts.

## Performance features from 1.4.0

- Bank E adds 16 A-Trak-inspired routines, including Orbit to Chirp and Tear to Crab Flare.
- Bank F adds 16 DJ Qbert-inspired routines, including Boomerang Flow and Scratch Drummer.
- All 87 presets support touchscreen MIDI and physical pad triggering. E and F send channel 16 CC85 on the touchscreen. The 16-frame control interval remains in place.
- Scratch Take has been retired. MPC sequencer recording is still supported.

Back up your plug-in folder and projects first. Use v1.3.9 to export any Scratch Takes you want to keep. This version removes Take recording, playback, pad assignments and WAV export. It reads older project settings but drops embedded Takes on save. Keep the originals and use Save As. Review old trigger notes before remapping.

Use your own sound with at least 0.3 seconds after the selected cue. The new E and F pages play directly from the touchscreen. Both use the plug-in’s Pattern BPM. Set it to match the project. Try 85 BPM to match the preview. These original single-deck studies are inspired by A-Trak and DJ Qbert. Neither artist supplied or endorsed them.

For all six physical banks, select Chromatic, C, octave 0 and Continuous in Pad Perform. Tap PAD MAP → AUTO MAP A–F and hit A01. Aim for MIDI note 24. If A01 is above 32, lower the octave. Use CHECK PADS to verify E01 at 88 and F16 at 119 when starting at 24. Cancel Check to play. See Install_and_Use.md for details.

## Install on the Key 37 Gen 2 or Live III

1. Close MPC DJ. Back up the entire old plugin folder, including VST/samples.
   Move it outside VST2 Plugins and any other scan locations.
2. Copy the folder named VinylG2 - VST - MPC DJ from portable into VST2 Plugins
   on your storage device. Copy your previous VST/samples contents, including
   hidden profiles, into the new VST/samples folder. Use the bundled skin and
   binary together. Keep just one copy in scan locations.
3. Rescan or restart. Open MPC DJ and check for PAD MAP. To roll back, restore
   your previous folder and project backup. Older builds ignore the new CCs.

## Pad Perform setup for Banks A–F

1. Select the MPC DJ track and open **Pad Perform** on the MPC. Set **Type** to **Chromatic**, **Root** to **C**, **Octave** to **0** and **Banks** to **Continuous**. If the Scale field is visible, leave it on Major. Chromatic is the Type setting.
2. Stop playback. In MPC DJ open **PAD MAP**, tap **AUTO MAP A–F**, then press physical **A01** once. If A01 reads 24, the banks span 24–39, 40–55, 56–71, 72–87, 88–103 and 104–119.
3. Tap **CHECK PADS** and verify D14, D15 and D16. With A01 at 24, they should read 85, 86 and 87. Tap **CANCEL / EXIT CHECK** to resume playing.
4. Tap **SAVE DEFAULT** for new instances and save your project separately. Existing MIDI clips keep their original notes. Try a project copy before remapping.

Auto Map changes the plug-in’s interpretation of MIDI notes. It cannot change the MPC’s Pad Perform settings. For custom maps, use MANUAL for A–D and LEARN on E and F. Play each bank in order from 01 to 16. Each pad needs a distinct note. Use EDIT for individual corrections. The older four-bank default still loads. SAVE DEFAULT requires all six banks and replaces that default.

## Original single-deck routines

The left bank in the table takes its phrasing from the combination types in [A-Trak’s scratch notation, figure 1](https://rennieharrisamericanstreetdancearchive.org/wp-content/uploads/2025/08/turntablature-felicia-miyakawa.pdf#page=5) and the use of [vocal loops and hot cues](https://www.youtube.com/watch?v=ePdOZUOKu7U). Compare E01, E04 and E05 on the same short vocal. Listen for an orbit and chirp, open-fader tears, then two pushes followed by three fader cuts on the return.

The right bank explores [Qbert’s boomerang lesson](https://www.youtube.com/watch?v=-Ne8BwqkCTc), [reverse resets](https://www.youtube.com/watch?v=cp-3vhazKJg) and [scratch drumming](https://web03125.microsites03.redbull.com/2019/01/qbert-interview/). Compare F01, F02 and F05 to hear the two triplets move closer together. Try F07 and F13 with a drum hit. These routines do not switch your fader direction. Neither bank requires a second deck. Both use the active cue and the latest press restarts the gesture.

| Pad | E · A-Trak inspired | Bars | F · DJ Qbert inspired | Bars |
|---|---|---|---|---|
| 01 | Orbit to Chirp | 1 | Aquaman Pauses | 1 |
| 02 | Two Click Bounce | 1 | Boomerang Flow | 1 |
| 03 | Crab Swing | 1 | Inverted Triplets | 1 |
| 04 | Double Tear | 1 | Reverse Reset | 1 |
| 05 | Tear to Crab Flare | 2 | Closing the Gaps | 2 |
| 06 | Circular Flare | 2 | Six Note Switch | 2 |
| 07 | Vocal Recut | 2 | Scratch Drummer | 2 |
| 08 | Delayed Double | 2 | Triplet Spiral | 2 |
| 09 | Orbit Conversation | 4 | Reverse Conversation | 4 |
| 10 | Pitch Cut Replay | 4 | Percussion Exchange | 4 |
| 11 | Backbeat Tears | 4 | Micro Bursts | 4 |
| 12 | Click Ladder | 4 | Three Against Four | 4 |
| 13 | Funk Recut | 8 | Drum Solo | 8 |
| 14 | Double Time Edit | 8 | Orbiting Triplets | 8 |
| 15 | Break Rebuild | 8 | Inversion Relay | 8 |
| 16 | Orbit Finale | 8 | Cosmic Dialogue | 8 |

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

## MIDI reference

Channel 16 CC118 sends a single command per press. Subtract 64 if the value
is 64 or greater. This alternating offset keeps repeated taps distinct.
1 stops cuts, 2–5 trigger A09–A12, 6 triggers B01, 7–9 trigger A14–A16,
10–24 trigger B02–B16, 25–40 trigger C01–C16, 41–56 trigger D01–D16.
57/58 hold and release Cue, 59 sets Cue, 60 resets pitch, 61–63 change RPM.

CC85 uses the same alternating offset on channel 16. Values 1–16 select E01–E16 and 17–32 select F01–F16 after removing the offset. CC119 controls A13. On the physical pads, use sequencer REC or OVERDUB and record notes. No Automation Write is needed for this MIDI route.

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

## Banks C and D

In BANK A, open the BANK C or BANK D subpage. Load your own sound and
select a cue in Bank A. Tap a preset to play once from that position. Tap again
to restart. STOP CUTS returns to manual control. A13 cuts audio while held.
Lengths use the plugin tempo. Leave at least 0.3 seconds of audio after the cue.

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


## Build and source

Run bash tests/run_cue_files.sh and bash tests/run_141.sh for the current regression suite. Use the checked-in skin directly. See docs/BUILD-CATALOG.md for ARM64 packaging.

- The SC1000 Lab audio voice is adapted from rasteri/SC1000, itself based on
  Mark Hills's xwax, and is licensed GPL-2.0-only. This combined plugin is
  distributed under GPL-2.0-only. The original notices and text are under
  `native/sc1000`. Independent MPC-origin files retain their MIT notices.
  The source includes code, artwork generators, skin files, and test fixtures.
- The bundled FFmpeg executable is built without network protocols, under
  LGPL-2.1 or later. Its matching source and build information are included.
