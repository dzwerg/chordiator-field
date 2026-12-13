# CHORDIATOR FIELD v1.2

Chord, arpeggio and strumming sequencer for the Teenage Engineering OP-1 Field using [open-field](https://github.com/LaP0573/open-field). Based on the public v1.0 release; adds jazz patterns, time signatures and independent strum note gates. Firmware profile: OP-1 Field 1.7.3. Pack name `chordiator`, internal version 21, level 5.

## Features

- CHORD and ARP sources, 54 chord types, 18 voicings.
- 51 play modes (50 in CHORD mode), including 14 full-chord strum patterns, picking, bass/chord accompaniment and octave patterns.
- 19 rhythmic note values, plus OFF (sustained block chord).
- ONCE / REPEAT playback, HOLD latch, last-held-key priority, automatic or manual tempo, gate, swing, humanize, strum delay, octave range, accent and velocity.
- Piano-roll view with at least five lanes, green note blocks, pitch names where space permits, and a playhead.
- Uses the selected synth engine for sound; no independent audio synthesis. External MIDI notes use the host's configured MIDI output.

## Controls

| Encoder | Turn | SHIFT + turn |
|---|---|---|
| Blue | Chord type | left CHORD, right ARP |
| Yellow | Play mode | Multi strum pause (5 ms per step) |
| White | Note value / OFF | Time signature |
| Red | Voicing | left HOLD OFF, right HOLD ON |

Press red to open SETTINGS; turn to navigate or edit; press to select or go back. Select EXIT to leave. PLAYBACK: ONCE plays one complete timed riff per fresh key-down; REPEAT continues while held or latched. New key-downs during a riff are handled at the boundary, with multiple pending taps coalesced. OFF remains a sustained block chord, independent of PLAYBACK. Settings are RAM-only. Strumming arrows indicate low-to-high / high-to-low pitch order; each arrow is a full stroke.

## New in v1.1

- Time signatures: FREE (default), 2/4, 3/4, 4/4, 5/4, 6/4, 7/4, 2/8, 3/8, 5/8, 6/8, 7/8, 9/8, 11/8, 12/8. Select in SETTINGS or hold SHIFT and turn white. The white footer shows the time signature whenever SHIFT is held, and the unchanged note value otherwise.
- Existing timed modes other than STRUM play their complete riff, then wait until the next whole bar boundary in a selected time signature. FREE retains the natural riff duration (with the new strum timing). This is local meter timing, not absolute synchronization to the tape or song position. OFF remains a sustained block chord, irrespective of meter.
- The nine JAZZ modes play one bar per riff: JAZZ SWING, JAZZ COMP, JAZZ WALK, JAZZ WALTZ, JAZZ BEBOP, JAZZ BOSSA, JAZZ LATIN, JAZZ BROKEN, JAZZ RANDOM. In FREE, these use 4/4 internally (JAZZ WALTZ uses 3/4). An explicit meter overrides that choice. They work with CHORD or ARP and retain the selected note-value grid, voicing, tempo, gate, humanize, accent, velocity and ONCE/REPEAT. These are pattern-based, chord-tone accompaniments, not a full jazz improvisation engine. SWING and BEBOP use a default 33% swing when SWING is set to zero; use 1/8 for swung eighth notes. WALK uses chord tones in the bass register, not generated chromatic passing tones. Compound 6/8, 9/8 and 12/8 use dotted-quarter main beats for beat-oriented patterns.
- All 14 STRUM patterns use RING behavior. Each note starts and receives its own Note OFF after the selected gate from its actual attack. A repeated pitch is released before retriggering. The audible decay still depends on the selected synth's envelope. STRUM DELAY is retained even when a sweep needs more time than the note-value grid; timing is limited to the host sequencer tick resolution.
- MULTI STRUM PAUSE: 0–200 ms in 5 ms increments (default 30 ms), available in SETTINGS and via SHIFT + yellow. Minimum gap between the last attack of a stroke and the first attack of the next, including same-direction strokes and loop transitions. It only extends the rhythmic interval when needed. Single-stroke modes do not use this pause. A long strum can extend the riff; the full riff is never truncated to force a bar fit. Piano-roll bars show individual note ends and nominal retrigger boundaries; explicit time signatures mark interior bar boundaries during playback.
- Settings remain RAM-only. No firmware patch entries or new SDK dependencies.

## Build and install

Requires open-field, Python and the compatible Blackfin toolchain configured for `profiles/op1f-1.7.3.json`.

From the open-field directory, with this repository cloned inside it:

```powershell
powershell -ExecutionPolicy Bypass -File .\chordiator-field\build.ps1 -OpenField .
```

Adjust the script path to match the clone location. The script copies its source/recipe to `examples/chordiator`, generates the card, runs `build3` and checks `out/chordiator-v1.2.pack`. Install the checked pack with the open-field installer, select `chordiator` in the synth sequencer list and activate it. Choose a sounding synth engine. The test header under `tests/` is not used in the target build.

## Host tests

```sh
g++ -std=c++11 -O2 -Wall -Werror -Wno-unused-variable -Itests tests/test.cpp -o test
./test
```

The host regression suite covers playback, modes, voicings, strum timing, note boundaries, hold, and GUI layout. The v1.1 host tests pass, including 28,785 mode/meter/rate/source combinations, individual Note OFF timing, pause and SHIFT display. These tests use SDK doubles, not the Blackfin toolchain or hardware; v1.1 still needs a target build and device validation.

## v1.2 STRUM timing fix
Each full stroke occupies one note-value interval, extended only when sweep duration plus the minimum hand pause requires it. No STRUM bar padding or gate-tail padding. Note expiry remains independent of riff boundaries. Meter is not an absolute tape clock; roll bar guides remain local to the displayed riff. Host regression suite passed, including a continuous five-stroke pattern at 300 BPM, 4/4, quarter notes, with twelve consecutive attacks 200 ms apart. Target compilation and hardware validation remain pending.
