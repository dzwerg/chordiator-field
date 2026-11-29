![CHORDIATOR FIELD](assets/banner.png)

# CHORDIATOR FIELD v1.0

Chord, arpeggio and strumming sequencer for the Teenage Engineering OP-1 Field using [open-field](https://github.com/LaP0573/open-field). Based on development version 2.7 GREEN NOTES. Firmware profile: OP-1 Field 1.7.3. Pack name `chordiator`, internal version 19, level 5.

## Features

- CHORD and ARP sources, 54 chord types, 18 voicings.
- 42 play modes (41 in CHORD mode), including 14 full-chord strum patterns, picking, bass/chord accompaniment and octave patterns.
- 19 rhythmic note values, plus OFF (sustained block chord).
- ONCE / REPEAT playback, HOLD latch, last-held-key priority, automatic or manual tempo, gate, swing, humanize, strum delay, octave range, accent and velocity.
- Piano-roll view with at least five lanes, green note blocks, pitch names where space permits, and a playhead.
- Uses the selected synth engine for sound; no independent audio synthesis. External MIDI notes use the host's configured MIDI output.

## Controls

| Encoder | Turn | SHIFT + turn |
|---|---|---|
| Blue | Chord type | left CHORD, right ARP |
| Yellow | Play mode | — |
| White | Note value / OFF | — |
| Red | Voicing | left HOLD OFF, right HOLD ON |

Press red to open SETTINGS; turn to navigate or edit; press to select or go back. Select EXIT to leave. PLAYBACK: ONCE plays one complete timed riff per fresh key-down; REPEAT continues while held or latched. New key-downs during a riff are handled at the boundary, with multiple pending taps coalesced. OFF remains a sustained block chord, independent of PLAYBACK. Settings are RAM-only. Strumming arrows indicate low-to-high / high-to-low pitch order; each arrow is a full stroke.

## Build and install

Requires open-field, Python and the compatible Blackfin toolchain configured for `profiles/op1f-1.7.3.json`.

From the open-field directory, with this repository cloned inside it:

```powershell
powershell -ExecutionPolicy Bypass -File .\chordiator-field\build.ps1 -OpenField .
```

Adjust the script path to match the clone location. The script copies its source/recipe to `examples/chordiator`, generates the card, runs `build3` and checks `out/chordiator-v1.0.pack`. Install the checked pack with the open-field installer, select `chordiator` in the synth sequencer list and activate it. Choose a sounding synth engine. The test header under `tests/` is not used in the target build.

## Host tests

```sh
g++ -std=c++11 -O2 -Wall -Werror -Wno-unused-variable -Itests tests/test.cpp -o test
./test
```

The host regression suite covers playback, modes, voicings, strum timing, note boundaries, hold, and GUI layout. Source release preparation passed host tests; these tests use SDK doubles, not the Blackfin toolchain or hardware.
