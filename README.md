# FretChord

Play guitar chords in two moves: hold the root, hit the chord type. FretChord takes MIDI in and sends guitar voicings as MIDI out.

- Website and downloads: https://sebdafonk.github.io/Fretchord
- `downloads/`: VST3 (Windows 64-bit), JSFX for Reaper, manuals in English and French
- `source/`: source code of both versions
- `LICENSES-third-party.txt`: licences of the components used (VST 3 SDK, ysfx, WDL, Adafruit font)

## Licence

FretChord is released under the GNU General Public License v3.0, see `LICENSE`. Third-party components keep their own licences.

## Test build: Novation SL MK3 and the MAPPING menu

`downloads/FretChord-VST3-Windows-mapping.zip` and `downloads/FretChord-JSFX-mapping.zip`: FretChord can be played from a Novation SL MK3 (SL MkIII), and shows on its LEDs and screens what is chosen. **Not tried on the device.** A right-click on an empty part of the window opens **MAPPING**: AKAI Fire, AKAI FIRE HELP, SL MK3, SL MK3 HELP.

![SL MK3 HELP](source/images/sl-help.png)

- **VST3:** choose **CONTROLLER > SL MK3**, then press **InControl** on the SL. The plugin opens the InControl port itself: leave that port disabled in your host. The keys of the SL come through the host, as any keyboard.
- **JSFX (Reaper):** give the track both SL inputs, send the plugin's feedback MIDI bus (2 by default) to the InControl output of the SL, choose **SL MK3**, press **InControl**.

The VST3 of this test build is compiled from `source/` (not the patched binary of 1.4). It passes Steinberg's validator (47 of 47).

## Test build: new Akai Fire colours

`downloads/FretChord-VST3-Windows-fire-colours.zip` and `downloads/FretChord-JSFX-fire-colours.zip`: same as version 1.4, with new colours on the pads of the Akai Fire (one per family, sharps darker, white = chosen or on). The published files are unchanged. Not tried on the device.

![Before and after](source/images/fire-colours.png)

In these test builds, a right-click on an empty part of the window gives **AKAI FIRE HELP**: every control of the Fire and what it does.

![AKAI FIRE HELP](source/images/fire-help.png)
