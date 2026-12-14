MPC DJ v1.3.6 adds an animated crossfader and faster touchscreen processing. The author tested this build on an MPC Live III and reported improved response.

### Performance
- On M7G, the fader follows preset cuts and A13, then returns to your manual position. Reverse mode flips the closing direction. Presets without cuts leave the fader in place.
- Buttons and raw platter input are checked at least every 18 audio frames during rendering. Live platter and crossfader ramps also use 18 frames. At 48 kHz that interval is 0.375 ms. Total touch-to-sound latency depends on the MPC.
- The animation uses a separate readout to keep programmed cuts out of your manual fader automation. Very short cuts can fall between screen refreshes.

### Install
Download **MPC-DJ-1.3.6-mpc-aarch64.zip** for a Gen2 ARM64 standalone MPC running MPC OS 3.10.1 or later. Back up your projects and plugin folder, including VST/samples. Follow INSTALL.md and replace the entire plugin folder so the updated skin and engine stay together. Keep only one copy in scan locations.

For sequencer recording, enable Track for **SC1000 Touch MIDI / Scratch Capture** in Preferences → MIDI/Sync. Select that input on the MPC DJ track, use All or channel 16 and set Monitor to Off.

This is the exact installer tested on the Live III. The documentation inside it predates hardware feedback. The plugin uses local touch input, ALSA MIDI and bundled FFmpeg. Source and SHA256 checksums are attached.
