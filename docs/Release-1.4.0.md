# MPC DJ 1.4.0 • ARM64 release

- Bank E adds 16 A-Trak-inspired routines, including Orbit to Chirp and Tear to Crab Flare.
- Bank F adds 16 DJ Qbert-inspired routines, including Boomerang Flow and Scratch Drummer.
- All 87 presets support touchscreen MIDI and physical pad triggering. E and F send channel 16 CC85 on the touchscreen. The 16-frame control interval remains in place.
- Scratch Take has been retired. MPC sequencer recording is still supported.

Back up your plug-in folder and projects first. Use v1.3.9 to export any Scratch Takes you want to keep. This version removes Take recording, playback, pad assignments and WAV export. It reads older project settings but drops embedded Takes on save. Keep the originals and use Save As. Review old trigger notes before remapping.

Use your own sound with at least 0.3 seconds after the selected cue. The new E and F pages play directly from the touchscreen. Both use the plug-in’s Pattern BPM. Set it to match the project. Try 85 BPM to match the preview. These original single-deck studies are inspired by A-Trak and DJ Qbert. Neither artist supplied or endorsed them.

For all six physical banks, select Chromatic, C, octave 0 and Continuous in Pad Perform. Tap PAD MAP → AUTO MAP A–F and hit A01. Aim for MIDI note 24. If A01 is above 32, lower the octave. Use CHECK PADS to verify E01 at 88 and F16 at 119 when starting at 24. Cancel Check to play. See Install_and_Use.md for details. This release has not been verified on a physical MPC.
