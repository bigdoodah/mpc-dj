## Pad Perform setup for Banks A–D

1. Select the MPC DJ track and open **Pad Perform** on the MPC. Set **Type** to **Chromatic**, **Root** to **C**, **Octave** to **0** and **Banks** to **Continuous**. If the Scale field is visible, leave it on Major. Chromatic is the Type setting.
2. Stop playback. In MPC DJ open **PAD MAP**, tap **AUTO MAP A–D**, then press physical **A01** once. If A01 reads 24, the banks span 24–39, 40–55, 56–71 and 72–87.
3. Tap **CHECK PADS** and verify D14, D15 and D16. With A01 at 24, they should read 85, 86 and 87. Tap **CANCEL / EXIT CHECK** to resume playing.
4. Tap **SAVE DEFAULT** for new instances and save your project separately. Existing MIDI clips keep their original notes. Try a project copy before remapping.

## Record the touchscreen

All 55 scratch presets now send MIDI, including repeated taps. Open MPC DJ once, then enable **Track** for **SC1000 Touch MIDI / Scratch Capture** in **Preferences → MIDI/Sync**. Select that input on the armed plugin track, keep channel 16 intact and turn **Monitor** and **Timing Correct** off. Use sequencer **REC** or **OVERDUB**. Automation Write can stay off.

In List Edit, look for **CC118** for screen presets and **CC119** for A13 press and release. Physical pads still record notes. Screen presets work before mapping physical pads.

## Other changes

- Banks A–D are grouped together. Pad Map includes individual edits, duplicate detection and saved defaults.
- Fader cut-in moved to M7G → Controls. Manual mapping and external controllers are under Pad Map.
- Install the ARM64 ZIP with its matching skin. Back up VST/samples first. See Install_and_Use.md for installation and rollback.

Verified with a Linux software host and simulated MIDI. Physical MPC validation is pending.
