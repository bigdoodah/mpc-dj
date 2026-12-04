# MPC DJ controller preset guide

Choose the preset that matches your **controller model**, **MPC DJ version**, and the **left or right** deck you want to use. Each MPC DJ instance controls one scratch deck. You do not need to use MIDI Learn for the controls listed here.

## 1. Choose the right preset

| Controller | Preset folder | Stop button |
| --- | --- | --- |
| Numark DJ2GO2 (original) | `v1.1.0` or `v1.1.1` | SYNC |
| Numark DJ2GO2 Touch | `v1.1.0` or `v1.1.1` | SYNC |
| Numark Mixtrack Pro FX or Platinum FX | `v1.1.0` or `v1.1.1` | SYNC |
| Pioneer DJ DDJ-FLX4, DDJ-400, or DDJ-SB3 | `both-versions` | SHIFT + PLAY |
| Hercules DJControl Inpulse 300 (original) or 500 | `both-versions` | SYNC |

**Numark crossfader:** On v1.1.0, use the selected deck's **LEVEL/GAIN knob** as the crossfader. Avoid moving the physical crossfader on those four Numark controllers in v1.1.0, since its MIDI message can adjust pitch. If you want to use the physical crossfader, install the optional **v1.1.1 Controller Test** build and choose the matching `v1.1.1` preset. The original DJ2GO2 infers jog release from motion. Use the separate Touch preset for the DJ2GO2 Touch.

## 2. Apply it without losing a saved mapping

1. Unzip the preset pack. Open the version folder, your model folder, and either `left` or `right`. The file you need is named `dj-controller.conf`.
2. On the drive where MPC DJ is installed, open its **VST** folder. This is the folder containing `vinyl_scratch_g2_sc1000_raw-arm64.so`. Back up any existing `dj-controller.conf` or saved profile before replacing it.
3. If you have **never saved Profile 1** on this installation, copy the preset into **VST** as `dj-controller.conf`. Restart or reload MPC DJ. This file is only a fallback when Profile 1 has no saved mapping.
4. To **keep Profile 1** or keep multiple presets ready, use an empty slot instead. Copy the preset into **VST/samples** and rename the copy `.mpc-dj-controller-2.conf`, `.mpc-dj-controller-3.conf`, or `.mpc-dj-controller-4.conf`. Reload the plugin and select that slot on **DJ MIDI**. Check for existing files first. The leading dot may make those files hidden.

You can tweak jog sensitivity or reverse its direction on **DJ MIDI**. Use **SAVE PROFILE** to keep your changes in that slot. To switch between controllers, save their mappings in separate slots and choose the appropriate slot before playing.

## 3. Route the controller to the plugin

1. Plug the controller into the MPC by USB. Under **Preferences → MIDI/Sync**, enable **Track** for that controller's input port. The plugin cannot enable this MPC preference for you.
2. On the MPC DJ instrument track, select the controller as **MIDI Input**, leave the input channel on **All**, and enable input monitoring for live play. The jog, pads, and fader can use different MIDI channels.
3. Use the selected deck's Play and Cue buttons, and choose **CUES** or **HOT CUE** on the controller for Pads 1–4. For touch-sensitive models, scratch on the top of the jog. On controllers with separate top and rim messages, these presets map the top. On Pioneer models, use the vinyl/scratch mode if needed. Use decks 1/2 on the DDJ-SB3 and Mixtrack Platinum FX.
4. If nothing moves, check that the controller appears as an input port and that you selected the right deck side and profile. If buttons work but the jog doesn't, use **MIDI Learn** on the jog to check what your controller is actually sending. Unmapped controls may still trigger older MPC DJ bindings, so avoid unused controls until you've checked them.

Live controller input is separate from the optional **SC1000 Touch MIDI / Scratch Capture** return. Avoid monitoring the capture return back into the plugin while playing.

## Optional v1.1.1 Controller Test installer

The ARM64 standalone test build is only needed for the physical crossfader on the four Numark models above. Follow the installer ZIP's `INSTALL.md`. Back up the existing plugin folder, including **VST/samples**, and keep only one MPC DJ installation in the plugin search path. The two builds use the same VST2 ID. Source code is supplied separately from the installer ZIP.

The presets and test build passed bench tests. Physical controllers and MPC hardware have not been tested with this release. These are MIDI control mappings, not audio-interface settings, LED mappings, or official controller presets.

See `MIDI-Assignments.csv` in the preset pack for the exact channel and message for each control. See `MIDI-References.txt` for mapping sources.
