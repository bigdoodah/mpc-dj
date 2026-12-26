# MPC DJ 2.0.1 source

The outer Gen 2 ZIP contains the installable plug-in in portable. This archive contains the source for MPC DJ 2.0.1 and the original skin assets used as inputs. The instrument uses the same VST2 ID as MPC DJ 1.5.0 (0x566e5254). Its version 11 state includes all five-tab settings. Do not overwrite an installed release folder with individual binaries.

## Rebuild on Linux

The build used Python 3, Zig 0.13.0, Node 24, sharp 0.35.6 and Roboto / DejaVu Sans. Run from the directory containing this file. Install sharp with npm install --no-save sharp@0.35.6. Put Zig on PATH or set ZIG to the compiler's full path.

```sh
python3 native/five_params.py
node skin.cjs
bash build_sc1000.sh
bash build32.sh
node verify-ui.cjs
```

The parameter generator preserves the first 568 positions from 2.0 and the pitch wheel selector at index 568. Strip mode, learn, cancel and status use indices 569–572 (573 parameters total). The per-project strip settings use five previously reserved bytes in the existing snapshot. The engine consumes only notes in the enabled range and channel during performance. The ARM64 build generates the C table and targets glibc 2.17. The optional ARM32 library is for the second manifest entry and only supports the WAV path. This package targets the two ARM64 units.

For the complete installer, see [the catalog build instructions](docs/BUILD-CATALOG.md). To reproduce the install folder, use a clean copy of the Gen 2 ZIP's portable folder. Replace the two libraries in VST with their matching outputs from native/build/sc1000. Replace Plugin Skins with the contents of art. Keep the regular MPC DJ metadata, VST configuration and licenses. The supplied FFmpeg binary is unchanged from MPC DJ 1.5.0. See third_party/ffmpeg for its source and configuration. To rebuild that helper, extract the supplied tar.xz, then run bash build_ffmpeg_arm64.sh with the absolute path to the extracted source directory. Use the resulting ffmpeg in VST/bin and preserve the executable bit.

## Touch strip interpolation

Build 2009 uses the audio clock for a finite linear transition in fader position, then applies the selected curve to the interpolated value. The Deck display reads the same position. Each change of direction starts where the previous slide reached. A real last Note Off starts the existing three-millisecond gap check in Snap Open. The final return goes directly to the open end with the normal 16-frame audio ramp. Hold stores the intended final position even during an unfinished glide. Incoming CC1, CC2, CC110, manual control and explicit fader automation cancel pending strip motion.

## Cue protection

The strip checks the entire interval on learn, activation, pad remapping, profile change and project restore. Cue and pad routing wins. The warning suggests a contiguous free interval in the current control map. The plug-in cannot distinguish two controllers that transmit identical note events or rewrite earlier sequences. The Battle Edition skin retains all five tabs and their control bindings.

## Tests

Run `bash tests/test_strip_cues.sh` for native cue and strip tests. After building the catalog ZIP, run `bash tests/test_strip_cues.sh arm`. An optional second argument gives the path to the previous build 2008 ARM64 library for the overlapping MIDI recall test.

Run bash check.sh for the build and legacy regression suites. Run bash test5.sh for the new native VST2 checks and bash test-transport.sh for simulated MIDI capture with the host transport running. These require Linux, GCC, kernel audio headers and a writable temporary directory. Run bash test5.sh arm and bash test-transport.sh arm for AArch64 checks under QEMU. Set QEMU to qemu-aarch64 and SYSROOT to the matching AArch64 glibc runtime directory. Tests generate synthetic fixtures. The UI test uses simulated display values and writes diagnostic previews to ../ui-preview. No device-specific calibration or private samples are included.

Run `bash test-fader.sh` for the independent touchscreen faders, pitch bend, mod wheel, wheel assignment and touch strip tests. After building the catalog ZIP in dist, run `bash test-fader.sh arm` to exercise the exact ARM64 library from that archive. Both use a simulated ALSA port and generated tones.

## Licensing

GPL-2.0-only for the combined plug-in. See LICENSE, LICENSE-MIT, native/sc1000/COPYING and the FFmpeg license and source notices. Older support scripts and tests in native and tests describe the original release. Use the commands above for the five-tab build.

## Upgrading a saved project

After building ARM64, run `bash tests/test_150_upgrade.sh /path/to/1.5.0/VST/vinyl_scratch_g2_sc1000_raw-arm64.so` with QEMU and SYSROOT configured as above. This test saves states with the original instrument in a temporary folder. It then loads the new library at the same path, checks both state layouts and compares cue positions, pad assignments and transport playback. Supply your own copy of the older binary.

Run `python3 tests/check_identity.py "/path/to/portable/VinylG2 - VST - MPC DJ"` on the staged instrument to check its three descriptors, binary path, saved data location and automation layout.

## Battle Edition test build 2010: automatic range hardening
The automatic note suggestion now reserves active and inactive external DJ
profile NOTE addresses (for the learned channel, or all channels before
learning). It also keeps the requested number of notes whenever a full range
is available. A shortened suggestion shows its actual number of notes; if
there is no interval of at least two notes, it reports no free note range.
No files, saved cue marks, pad mappings, project format, pitch mode defaults,
MIDI CC mappings, or scratch-capture addresses are changed. A valid
active-profile-only learned range continues to work, but displays "alt clash"
if an inactive profile overlaps; switching to that profile still safely
disables it. The plugin cannot change the Live III hardware's note range,
and does not infer physical MIDI sources from indistinguishable events.
Run `bash tests/test_strip_auto.sh` and optionally `bash tests/test_strip_auto.sh arm`
with ZIG, QEMU, and SYSROOT configured for aarch64.

## Skin Revision 2
Brushed metal extends to all 36 non-Deck/FX screen backgrounds. The generated TUI and Q-Link definitions are byte-for-byte identical to build 2010. No executable code changed.

## Battle Edition private test build 2012

The Build 2012 development baseline is the metallic Skin R2 plus exact signed
PCM extrema on Deck (531 columns) and Samples (883 columns), and an invisible
Deck-only relative horizontal scratch surface routed through the existing
SC1000 signed velocity, lift momentum and MIDI capture. Build 2011 is the
fallback. The 3401 preexisting descriptors are unchanged; two gesture inputs
are appended. The project schema and instrument ID are unchanged.

Run from repository root:

    python3 tests/check_battle_baseline.py
    bash tests/test_precision_wave.sh
    bash tests/test_wave_touch.sh
    bash tests/test_strip_auto.sh
    bash tests/test_strip_cues.sh
    bash test-fader.sh
    bash test-transport.sh
    bash test5.sh
    bash tests/run_cue_files.sh

Build ARM64 and ARM32 using build_sc1000.sh and build32.sh. Generate the skin
with node skin.cjs; run node verify-ui.cjs to validate all tab visibility modes,
then run python3 tests/check_battle_baseline.py --skin for the waveform binding
and gesture-overlay guard. See WAVEFORM-SCRATCH-TEST.txt for physical checks
and fallback. Do not merge, tag or release before both MPC devices have been
tested and the owner expressly authorizes release.
