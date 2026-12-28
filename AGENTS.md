# MPC DJ — protected development baseline

Owner direction: the product name is MPC DJ. Keep the previously named Battle Edition metallic design as the default
for all five tabs and preserve all validated 2.0.1 improvements in future
updates. Build 2012 includes the Precision Waveform Display and Deck waveform
scratch gesture. Do not remove, silently replace, or remap any of these
features. The user must approve any deliberate incompatible change.

- Preserve the original VST instrument ID, project-state format, MIDI channel
  16 capture protocol and every existing parameter index. Append new
  parameters only; do not reuse indices. Original 573 parameter definitions,
  read-only precision peak outputs 573–3400, and gesture inputs 3401–3402
  are protected. The independent pitch, fader, pitch-wheel, strip Hold/Snap
  Open, interpolation, collision-aware auto range and all eight cues must
  continue working. Keep SC1000 momentum, hand-speed tracking, platter and
  waveform scratching sharing the same recorded scratch gesture information.
- Keep real signed PCM peak extrema in the 531-column Deck and 883-column
  Samples displays. Do not replace them with illustrative waveforms,
  normalization, averaging, or audio-callback analysis. The Samples view
  remains edit-only with its IN/OUT markers. Preserve Deck relative
  waveform dragging, non-seeking tap, reset-on-lift, source handoff and
  existing scratch capture. Keep the metallic artwork and exact skin
  bindings; no unrelated redesign when adding functionality.
- Before updating this baseline, run check_battle_baseline.py plus all
  regression suites listed in BUILD.md. Build both ARM targets and review
  generated skin geometry and behavior. Preserve a previous working build.
  Document all hardware limitations and test results accurately.
- Release hold: work on feature/battle-edition. Do not merge to main, tag,
  publish a GitHub Release, change an official catalog/download, or otherwise
  release Build 2012 or later until Alain explicitly confirms testing on BOTH
  MPC Key 37 G2 and MPC Live III and authorizes the official release.
  Software validation is not a substitute for physical tests.

See WAVEFORM-SCRATCH-TEST.txt and PRECISION-WAVEFORM-TEST.txt for test details.
