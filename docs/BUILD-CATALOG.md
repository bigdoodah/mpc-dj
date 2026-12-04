# Reproducing the Open MPC release

Build the instrument with Zig 0.15.2 using `build_sc1000.sh` and build the
offline decoder from the matching archive under `third_party/ffmpeg` with
`build_ffmpeg_arm64.sh`. The decoder is a separate process, licensed as
described in the shipped notices, and uses file and pipe input only.
The release uses the Open MPC release packager at commit
`55be98fc5b0e0faf294e459e51290e2adfa2880f`. See
`build_catalog_release.sh` for the exact invocation. The checked-in skin
assets are the release inputs, so they do not need to be regenerated.

For the release regression, save the original v1.0.0 source ZIP from the
GitHub release, then run `./tests/run_release.sh /path/to/MPC-DJ-1.0.0-source.zip`.
This uses GCC, Python, Pillow, system FFmpeg, and a test-only ALSA stand-in.
It checks forward and backward project recall by running both plugin
versions as native Linux host builds. It does not run the ARM64 plugin on an MPC.
