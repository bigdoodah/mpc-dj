MPC DJ v1.3.4 improves touchscreen response, enlarges the pads in Banks A–D and separates the transport buttons from the platter. The author confirmed operation on an MPC Live III.

### Recording
- **MPC sequencer** — In Preferences → MIDI/Sync, enable Track for **SC1000 Touch MIDI / Scratch Capture**. Select that input on the MPC DJ track, use All or channel 16 and set Monitor to Off. Leave Automation Write off for MIDI capture. Use REC or OVERDUB.
- **PLAY and STOP** now send channel 16 CC 109 values 126 and 1. Earlier CC 111/112 recordings still play back.
- **TAKE REC** starts with PLAY or a platter grab. STOP captures the brake, PLAY resumes within the same take and END saves it.

### Install
Download **MPC-DJ-1.3.4-mpc-aarch64.zip** for a Gen2 ARM64 standalone MPC running MPC OS 3.10.1 or later. Back up your project and plugin folder including VST/samples. Follow INSTALL.md and keep only one copy in scan locations.

This is the exact installer tested on the Live III. Its bundled documentation predates hardware confirmation. Key 37 G2 testing is still outstanding. The plugin uses local touchscreen input, ALSA MIDI and the bundled FFmpeg decoder. The source ZIP and SHA256SUMS are attached.
