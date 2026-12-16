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
