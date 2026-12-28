# MPC DJ 2.0.1

Scratch your own samples, record a performance as MIDI and turn a phrase into a reusable gesture or a stereo WAV. MPC DJ runs as a standalone MPC instrument on Gen 2 hardware. The upgrade and project playback have been tested on MPC Key 37 G2 and MPC Live III.

[Download MPC DJ 2.0.1 for Gen 2](https://github.com/bigdoodah/mpc-dj/releases/download/v2.0.1/MPC-DJ-2.0.1-mpc-aarch64.zip) · [Release notes](docs/Release-2.0.1.md) · [Build from source](BUILD.md)

![Deck with the scratch platter, eight hot cues and crossfader](preview.png)

## Build 2034

The selected WAV or MP3 stays highlighted in red in both Import views. Tap a file, then choose **Audition** to listen or **Load to Platter** to use it. Deck, FX, Cue Edit and Samples use a 288-column overview with an independent playhead. Scratch on the platter.

Use Settings to assign the pitch wheel to Pitch Fader or Pitch Nudge and set the touch strip to Hold or Snap Open. Cue and pad assignments take priority if the strip overlaps them. See the [setup and recording guide](INSTALL.txt).

## Install on MPC OS 3.10.1 or later

1. Back up the plug-in, your projects and any linked audio. Include the hidden files in **VST/samples**.
2. If upgrading, move the old **VinylG2 - VST - MPC DJ** folder outside the scan locations. Unzip the download and copy that entire folder from **portable** into **VST2 Plugins** at the root of the same drive.
3. Restore your **VST/samples** contents, including kits and hidden settings. Keep your custom controller and touch settings. Leave source audio at its saved location.
4. Restart with External Plugin Support enabled. Add **MPC DJ** to an instrument track. Install only one regular copy across mounted drives.

**Project recall** uses the same instrument ID as 1.5.0. Open a regular 1.5.0 project directly and save a copy before changing it. A project saved with 2.0 settings may require 2.0 to reopen. A project still pointing to the separate Beta instrument requires that instrument or an already converted copy. Moving the XPJ alone does not move its ProjectData folder or external audio.

## Make a first cut

1. Open **Samples → Import**. Choose a WAV or MP3 and tap **Load to Platter**. Try **Internal → Storage** or **User Data** on the Key 37 G2, or **NVMe** on the Live III. The player uses the first 45 seconds of each source. Supply your own audio.
2. On **Deck**, move the record to a phrase. Tap **Arm** and hit **A01**. Find another phrase and repeat on **A02**. Load a different file and set **A03**. A01 and A02 still recall the first file. The single platter plays one source at a time.
3. Press the MPC's **Play** button. Move the platter with one hand and cut with the crossfader. With **Slip** enabled, the record returns to the position it would have reached while you were scratching. **BPM Sync** follows host tempo for timing. It leaves the audio at its original length.
4. Use **Deck → FX** for Echo Out, Low Pass, High Pass, Vinyl Brake, Backspin, Beat Repeat or Vinyl Wear. Use **FX Off** to clear the effect.

## Five tabs

| Tab | What to try |
| --- | --- |
| Deck | Scratch, juggle cues, ride the crossfader or switch between 33⅓ and 45 RPM. |
| Scratch | Use banks A–F. Choose 16 favorites from the 87 factory patterns and four user gestures. |
| Samples | Adjust start and end, gain, pitch, reverse, attack, release, scratch depth, return, color and name per cue. Save a kit to carry audio and settings to another MPC. |
| Studio | Capture 1, 2, 4 or 8 bars, preview the pass, store a scratch, build a 16-step routine or export a stereo 24-bit WAV. |
| Settings | Adjust momentum, touch sensitivity and crossfader response. Set up hardware pads, MIDI controllers, transport, grid and swing. |

The Studio capture buffer is temporary. Export before closing the project. Numbered cuts and saved kits appear under **VST/samples**. Copy a full kit folder when moving to another device. Regular project saves remember linked source paths.

## Record a platter entrance

**Settings → Follow MPC Play** defaults to on. Leave it on to start and stop with the sequence. For a delayed entrance, turn it off for that instance and stop the platter. Start recording on the MPC, wait one bar, then tap the deck's **Play** button. Tap **Stop** at the end of the phrase.

Enable **Track** for **SC1000 Touch MIDI / Scratch Capture** in the MPC MIDI settings. Select that input on the armed track with all channels enabled. For this MIDI route, turn Monitor, Timing Correct and Automation Write off. Use REC or OVERDUB. Keep channel 16 intact. In List Edit, CC109 value 126 starts the deck and value 1 stops it. The main transport itself does not write duplicate deck events.

If the main buttons do not start the platter, check the clock readout under **Settings → Preferences**. Host transport or MIDI transport must reach the instrument for automatic playback. Use the deck controls when neither signal is available.

## Physical pads

For a fresh mapping, set Pad Perform to **Chromatic**, root **C**, octave **0** and **Continuous** banks. Open **Settings → Pad mapping**, select **Auto Map A–F**, then press A01. Check A01 = 24, B01 = 40 and F16 = 119. A01–A08 are the eight cues and A13 is the held cut. Keep an existing map that already works.

## MIDI reference

[Download the MIDI implementation chart (PDF, 7 pages)](https://github.com/bigdoodah/mpc-dj/releases/download/v2.0.1/MPC-DJ-2.0.1-MIDI-Implementation-Chart.pdf) for all 96 pad assignments, channel 16 capture messages, direct MIDI controls and MIDI Learn settings on MPC Key 37 G2 and Live III.

Channel 16 CC118 sends a single command per press. Subtract 64 if the value
is 64 or greater. This alternating offset keeps repeated taps distinct.
1 stops cuts, 2–5 trigger A09–A12, 6 triggers B01, 7–9 trigger A14–A16,
10–24 trigger B02–B16, 25–40 trigger C01–C16, 41–56 trigger D01–D16.
57/58 hold and release Cue, 59 sets Cue, 60 resets pitch, 61–63 change RPM.

CC85 uses the same alternating offset on channel 16. Values 1–16 select E01–E16 and 17–32 select F01–F16 after removing the offset. CC119 controls A13. On the physical pads, use sequencer REC or OVERDUB and record notes. No Automation Write is needed for this MIDI route.

## Map a MIDI controller

For the digital DJ hardware presets, see the [controller preset guide](docs/controller-presets/MPC-DJ-Controller-Preset-Guide.md).

1. Enable the controller as a **Track** input in the MPC's MIDI settings,
   then route it to the MPC DJ instrument track. For live mapping and playing,
   make sure the track is monitoring the controller. Set the controller to a
   channel from **1–15** and choose an otherwise unused input address.
2. Open **Settings → MIDI controllers** on the plugin screen. Pick a profile and a control, tap
   **LEARN**, then move the knob or press the button. The page shows the
   assigned channel, CC, note, or pitch bend. **CLEAR** removes the selected
   assignment. **CANCEL** exits Learn without changing it.
3. For **Jog**, set **FORMAT** to match the controller. Try both directions,
   then adjust **SENSITIVITY** and **NORMAL / REVERSE**. If the controller
   sends a touch note or CC, assign **Touch** separately.
4. Tap **SAVE PROFILE** and check for **Profile saved**. Use one of four
   slots for each setup. The plugin opens on slot 1. Saved profiles are
   stored on the device separately from the project. To back them up, copy the hidden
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

See [BUILD.md](BUILD.md) for tests and [the packaging guide](docs/BUILD-CATALOG.md) for the OpenMPC release.

- The SC1000 Lab audio voice is adapted from rasteri/SC1000, itself based on
  Mark Hills's xwax, and is licensed GPL-2.0-only. This combined plugin is
  distributed under GPL-2.0-only. The original notices and text are under
  `native/sc1000`. Independent MPC-origin files retain their MIT notices.
  The source includes code, artwork generators, skin files, and test fixtures.
- The bundled FFmpeg executable is built without network protocols, under
  LGPL-2.1 or later. Its matching source and build information are included.
