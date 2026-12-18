# MPC DJ 2.0.0 source

The separate Gen 2 download contains the installable plug-in in portable. This archive contains the source for MPC DJ 2.0.0 and the original skin assets used as inputs. The instrument uses the same VST2 ID as MPC DJ 1.5.0 (0x566e5254). Its version 11 state includes all five-tab settings. Do not overwrite an installed release folder with individual binaries.

## Rebuild on Linux

The build used Python 3, Zig 0.13.0, Node 24, sharp 0.35.6 and Roboto / DejaVu Sans. Run from the directory containing this file. Install sharp with npm install --no-save sharp@0.35.6. Put Zig on PATH or set ZIG to the compiler's full path.

```sh
python3 native/five_params.py
node skin.cjs
bash build_sc1000.sh
bash build32.sh
node verify-ui.cjs
```

The parameter generator preserves the first 357 parameters and writes the complete 568-parameter specification. The ARM64 build generates the C table and targets glibc 2.17. The optional ARM32 library is for the second manifest entry and only supports the WAV path. This package targets the two ARM64 units.

For the complete installer, see [the catalog build instructions](docs/BUILD-CATALOG.md). To reproduce the install folder, use a clean copy of the Gen 2 ZIP's portable folder. Replace the two libraries in VST with their matching outputs from native/build/sc1000. Replace Plugin Skins with the contents of art. Keep the regular MPC DJ metadata, VST configuration and licenses. The supplied FFmpeg binary is unchanged from MPC DJ 1.5.0. See third_party/ffmpeg for its source and configuration. To rebuild that helper, extract the supplied tar.xz, then run bash build_ffmpeg_arm64.sh with the absolute path to the extracted source directory. Use the resulting ffmpeg in VST/bin and preserve the executable bit.

## Tests

Run bash check.sh for the build and legacy regression suites. Run bash test5.sh for the new native VST2 checks and bash test-transport.sh for simulated MIDI capture with the host transport running. These require Linux, GCC, kernel audio headers and a writable temporary directory. Run bash test5.sh arm and bash test-transport.sh arm for AArch64 checks under QEMU. Set QEMU to qemu-aarch64 and SYSROOT to the matching AArch64 glibc runtime directory. Tests generate synthetic fixtures. The UI test uses simulated display values and writes diagnostic previews to ../ui-preview. No device-specific calibration or private samples are included.

## Licensing

GPL-2.0-only for the combined plug-in. See LICENSE, LICENSE-MIT, native/sc1000/COPYING and the FFmpeg license and source notices. Older support scripts and tests in native and tests describe the original release. Use the commands above for the five-tab build.

## Upgrading a saved project

After building ARM64, run `bash tests/test_150_upgrade.sh /path/to/1.5.0/VST/vinyl_scratch_g2_sc1000_raw-arm64.so` with QEMU and SYSROOT configured as above. This test saves states with the original instrument in a temporary folder. It then loads the new library at the same path, checks both state layouts and compares cue positions, pad assignments and transport playback. Supply your own copy of the older binary.

Run `python3 tests/check_identity.py "/path/to/portable/VinylG2 - VST - MPC DJ"` on the staged instrument to check its three descriptors, binary path, saved data location and automation layout.
