## MPC DJ v1.3.8 · Crossfader test

This private ARM64 build protects A13 releases when MIDI traffic is heavy.
It combines consecutive Scratch Capture fader values at the same sample offset,
gives cut releases priority when the input queue fills, and reserves space
for a touchscreen cut release in the outgoing MIDI queue.

Manual fader animation is limited to 60 updates per second. Gate transitions
still update immediately. The live control interval and gain ramp are 16 audio frames.

If a cut is stuck, tap the plugin's STOP button, release A13 and start the
deck again. STOP clears held cuts, including physical holds, so press A13
again if you want a new cut. The current manual fader position is preserved.

Test on a copy of your project. Try alternating D14–D16, holding and releasing
A13 and sliding the fader during sequencer playback. Confirm the cap returns
to the selected position and sound resumes after each release. Use a loaded
sample and a cue with audio after it. This build has no hardware verification.
