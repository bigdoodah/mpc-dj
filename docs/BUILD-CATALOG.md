# Build the Gen 2 release

Use the Linux toolchain in [BUILD.md](../BUILD.md) and a checkout of [open-mpc/mpc-vst-plugins at 894363d](https://github.com/open-mpc/mpc-vst-plugins/tree/894363d7444d8db11e89e0607e9863e7f7e2715c). The packaging script takes the path to that repository and the offline ARM64 decoder from the matching release.

Run from a clean checkout of MPC DJ. Ensure Zig is on PATH or set ZIG to the executable's absolute path.

```sh
npm install --no-save sharp@0.35.6
bash build_catalog_release.sh /path/to/mpc-vst-plugins /path/to/VST/bin/ffmpeg
```

The decoder hash is checked against the version documented in third_party/ffmpeg. Its source is bundled there for independent builds. Compiler paths can affect hashes. For local development, build the libraries and skin separately as described in BUILD.md.

The script builds the ARM64 instrument and its ARM32 companion, renders the five-tab skin, and runs OpenMPC's release packager. It preserves the two library entries in plugin.json, includes the FFmpeg notices and verifies the instrument identity before validating the installer. The release target is ARM64 only.

The OpenMPC checker reports the same two runtime capabilities as 1.5.0. The instrument opens libasound.so.2 for MIDI and starts the separate offline FFmpeg executable for compressed audio. See native/scratch_midi.c and native/decode_ffmpeg.h.

The installer is written under dist. The release also includes a separate source ZIP made with git archive from the tagged commit. It includes the skin generator and its inputs, the plug-in code, the test suite and the corresponding FFmpeg sources.
