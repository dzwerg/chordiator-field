CHORDIATOR FIELD v2.7 (pack version 18)
OP-1 Field OS 1.7.3 / open-field level 5

BUILD (from open-field repository, Windows PowerShell)
  Expand-Archive "$HOME\Downloads\CHORDIATOR-FIELD-v2.7-GREEN-NOTES.zip" -DestinationPath . -Force
  powershell -ExecutionPolicy Bypass -File .\chordiator-field\build.ps1 -OpenField .
The script copies only its own files to examples/chordiator, builds a card,
builds a pack, and checks it, including a division-helper check. The output
is out/chordiator-<date>-<time>.pack. Existing MIDI-MON / ANALOGBEAST files
and base.pack are not modified.

INSTALL / USE
Install the generated pack with the open-field installer, restart if needed,
choose chordiator from the synth sequencer list and switch the sequencer on.
Use any sounding synth engine. This pack has no audio synthesis of its own.
Notes are also sent via the OP-1's configured MIDI output (flags=0).
Blue: chord type (54, same definitions as MIDI-MON v0.10).
Yellow (second knob): play mode (41 in CHORD / 42 in ARP). SHIFT+yellow is unused.
White: note value (OFF, normal, triplet T, dotted D). OFF is before 1/1.
Red (fourth knob): press to open SETTINGS; normal turn on main page selects one of 18 voicings. SHIFT+red turn right: HOLD ON, turn left: HOLD OFF.
SHIFT+blue right: ARP; left: CHORD. SHIFT+white is unused. Gate is in SETTINGS.
Settings are kept in RAM until restart (no preset or storage menus).
HOLD latches the last selected root when all keys are released; physically held
keys retain last-note priority. It repeats timed riffs or sustains OFF chords.
Turn SHIFT+red left to stop after the current riff (OFF releases next tick),
unless a physical key remains held. Stopping the sequencer clears the latch;
HOLD remains armed and needs a new key after restarting.
Tap: play one complete cycle. Hold: repeat. Release: finish current cycle.
New root: never interrupts a timed cycle. At its end, the latest still-held
key wins; releasing it falls back to the previous held key. If no key is
held, the newest unconsumed tap plays once. There is no FIFO: multiple
taps between boundaries coalesce and a held key takes priority.
OFF: sustained block chord using the selected voicing, irrespective of play mode, BPM and gate.
Latest held key changes the chord on the next tick; release restores the
previous held key or stops. A tap entirely between ticks may not sound
in OFF mode. Enter OFF after the running timed cycle ends; leave OFF on
the next tick, restarting a timed cycle if a key is held.

VOICING (global across all 30 modes, including OFF)
ORIGINAL: original chord intervals; picking keeps its original bass/upper voicing.
4 VOICES: C3 G3 C4 E4 (C4 trigger, C major).
5 VOICES: C3 E3 G3 C4 E4.
6 VOICES: C3 G3 C4 E4 G4 C5.
ROOTLESS: E4 G4 (C4 trigger, C major).
ROOTLESS 4: E3 G3 E4 G4.
ROOTLESS 5: E3 G3 E4 G4 E5.
ROOTLESS 6: E3 G3 E4 G4 E5 G5.
The four original rootless modes remove every occurrence of the trigger pitch class, regardless
of octave, while preserving all other chord members. Picking uses the resulting
rootless voice list. Extended rootless chords retain all non-root tones even
if the target voice count is smaller. A rootless power chord has only its fifth
as a pitch class. The full name of every voicing is shown right-aligned on the note row,
using the currently playing voicing (or selected voicing while idle). The note
text is shortened at whole-note boundaries when needed to prevent overlap.
Other triads use their own chord intervals (including sus/dim/aug).
For non-triads duplicate chord tones in other octaves as needed. The selected
voice count is a minimum, so extended chords with more distinct notes are
never reduced. This is a spread chord voicing, not a physical guitar fret solver.
All pitches are sorted before play-mode ordering; picking patterns operate on
this same voice list. Changing voicing during a timed riff waits for its end.
In OFF, a voicing change updates the held chord on the next tick. Internal
synth polyphony remains limited; an external instrument may play more voices.
The right side of the note row shows the active voicing (or selected voicing while idle); the footer shows gate and hold.
Footer y=208 fits the documented 224-pixel canvas.

ADDITIONAL VOICINGS (examples for Cmaj7, trigger C4)
CLOSE: C4 E4 G4 B4 (fold all chord degrees into one octave).
OPEN: C4 G4 E5 B5 (raise alternating chord members an octave).
DROP 2: G3 C4 E4 B4; DROP 3: E3 C4 G4 B4.
INV 1: E4 G4 B4 C5; INV 2: G4 B4 C5 E5; INV 3: B4 C5 E5 G5.
OCTAVE BASS: C3 C4 E4 G4 B4.
SHELL: C4 E4 B4; ROOTLESS SHELL: E4 B4.
Shell intentionally omits the fifth and extensions, retaining core chord
members; chords lacking these degrees use an available chord tone.
Inversions wrap to the available chord-member count. Drop 3 does nothing
for two-note chords; drop 2 lowers the second-highest voice.

SETTINGS MENU
Click RED (press and release without turning): opens text menu.
Turn RED: select row; click RED: edit; turn RED: change value.
Click RED in edit view: BACK. Select EXIT at bottom and click: main page.
Five rows are visible at once, with a vertical scrollbar at right.
TEMPO (AUTO / 20-300 BPM) is first, GATE (1-100%) second.
Then SWING, HUMANIZE, STRUM DELAY, OCTAVE RANGE, ACCENT, VELOCITY, EXIT.
SWING: 0–50% delay of alternate grid steps (default 0, not for individual
strum notes). HUMANIZE: 0–100%, small bounded timing and velocity variation.
STRUM DELAY: 1–50 ms (default 12), subject to host tick and note-value limits.
OCTAVE RANGE: 1–4, adds higher octave copies to sequential modes; not block
chord, strums or bass/chord accompaniment. OCTAVE UP/DOWN use at least 2.
ACCENT: 0–100%, increases first step velocity by up to 27 MIDI units.
VELOCITY: INPUT (0) uses trigger velocity; 1–127 sets fixed base velocity.
Accent/humanize affect timed modes, not sustained OFF. OFF uses base velocity.
Settings in RAM; no external clock sync or file writes.
Up to 28 unique pitches and 64 steps per riff. Long note lists are abbreviated
on the main page; internal six-voice limit still applies.

PLAY MODES
CHORD, UP, DOWN, UP/DOWN, DOWN/UP, UP/DOWN 2, DOWN/UP 2,
RANDOM, SHUFFLE, OUTSIDE IN, INSIDE OUT, STRUM UP, STRUM DOWN,
ROLL UP, ROLL DOWN, ALTERNATE, PICK ASC, PICK DESC,
TRAVIS, CLASSICAL, ALT BASS, PINCH, PICK RANDOM,
STRUM ALT (alternate ascending/descending each riff), BASS + CHORD,
WALTZ (bass, upper chord, upper chord), POLKA (bass, upper chord, fifth or
available alternate bass, upper chord), TREMOLO (repeat each note twice),
OCTAVE UP, OCTAVE DOWN. Bass accompaniment uses the lowest chosen voice
and never reintroduces an omitted root in rootless modes.
AS PLAYED is available only in ARP, using press order.
UP/DOWN and DOWN/UP play both endpoints in a one-shot riff; repeating
the same root, type and mode skips the already-played start endpoint.
The 2 variants intentionally double both endpoints during repeats.
A changed root starts a complete new riff. Picking uses a
lower root and fifth plus upper chord tones. At MIDI range boundaries
the entire voicing is shifted by octaves; larger chords get additional picking steps.
Strum spacing: adjustable 1–50 ms (default 12 ms), shortened at fast rates, raised
to one tick when needed and the interval permits. Strum notes share a
release; roll notes overlap through the last step. Pinch starts bass and
highest note together. SHUFFLE and PICK RANDOM use permutations per cycle;
RANDOM permits repeats. Rate is per step, except CHORD and STRUM where it
sets the cycle length. A new mode/type/tempo/rate/gate/voicing and extended settings apply next cycle.

TIMING / LIMITS
No independent MIDI clock synchronization or phase quantization to DAW grid.
TEMPO in SETTINGS: AUTO (default), then 20-300 BPM. AUTO uses the
OP-1 tick period directly, manual BPM uses an independent setpoint.
Tempo changes apply at the next riff boundary. Time is accumulated from the
Level-5 Op1fTick.us field (nominal microseconds per pulse, 96 PPQN);
op1f_ms is no longer used. This is not a MIDI clock sync feature. The
actual resolution and nominal-to-real-time accuracy depend on the host
clock and callbacks continuing. At host 120 BPM the tick is about 5.2 ms.
Very fast rates/strums may still be grouped; no sample-accurate guarantee.
Manual BPM matching does not guarantee phase lock to a DAW.
The internal synth still has its original six-voice limit; larger generated
chords may steal voices internally. MIDI output uses the documented helper,
not a raw MIDI override. Use normal MIDI routing and avoid external echoes.
Switching sequencer/instrument off ends outstanding notes; no global hooks.

VERIFICATION
Host-side C++ simulation using a minimal SDK stub, not target firmware:
- D-major pattern examples incl. strum and picking
- tap and held repeat, release and note-off cleanup
- riff boundary switching, three-key fallback, released tap behavior
- sustained OFF without retrigger, OFF/rate transitions and stop cleanup
- all 8 x 54 x 30 x 128 = 1658880 voicing/chord/mode/root combinations for range,
  sorted unique MIDI pitches, preservation of every required chord pitch class (excluding root in rootless modes) and step validity
- additional 18 x 54 x 30 x 5 x 4 = 583200 boundary/range combinations
  with roots 0, 1, 60, 126, 127 and octave range 1–4
- all 10 new voicing examples, 7 new play modes and menu navigation
- explicit 4/5/6 voice C-major examples, OFF, changed voicing at riff boundaries,
  ping-pong reset on voicing change and shifted encoder assignments
- all 19 note values and BPM 20..300 for interval arithmetic
- four ping-pong patterns across repeated cycles and root changes
- tick-based timing and strum/roll overlap with multiple simulated host tempos
Blackfin build, card generation and actual device behavior NOT tested for v2.0 here.
The actual SDK is taken from your installed open-field repository.
Optional test on a desktop with g++ from the extracted chordiator-field dir:
  g++ -std=c++11 -O2 -Wall -Werror -Wno-unused-variable -Itests tests/test.cpp -o test_chordiator
  ./test_chordiator

V1.8 CHORD / ARP (historical control mapping superseded by v2.0)
SHIFT+BLUE right selects ARP; left selects CHORD. The normal blue encoder
selects chord type only in CHORD. SHIFT+WHITE changes GATE (1-100).
All 30 legacy play modes work in both modes. AS PLAYED is mode 31, ARP only.
ARP uses unique actual input pitches in key-down order, up to 28. No chord
library notes are inserted. The chord library is used only to infer a root
from an exact pitch-class match for root-relative voicings; if no match, the
lowest note is the reference. Ambiguous matches prefer a root at the bass,
then the first matching pitch class above it. Voicings can double existing
pitch classes in octaves, reorder them, or intentionally omit classes.
ROOTLESS removes every instance of the inferred root. A root-only input
is silent with ROOTLESS. SHELL on arbitrary sets omits fifth-like intervals
where possible; it cannot invent a third or seventh. ARP voice-count modes
add octave copies to the played pitches instead of applying chord templates.
AS PLAYED preserves exact press order for ORIGINAL (then octave additions);
with transformed voicings the output is ordered by source pitch classes.
Pitches outside 0-127 are avoided; octave copies beyond the range are skipped.
The 28-pitch / 64-step bounds apply in both modes.
Timed riffs use a snapshot of held notes at each cycle boundary. Release
updates the next cycle, not the current cycle. With HOLD and no keys held,
ARP repeats the most recent full pressed set. A short tap can trigger a full
cycle. Like CHORD, multiple taps before a boundary coalesce; there is no FIFO.
OFF is a sustained voiced block of the current held/latched set in ARP too.
Mode switches take effect at the next timed cycle boundary or next OFF tick.
ARP is displayed in the chord/type fields; all 18 voicing names appear in
the right side of the note row in either mode, which is cleared each frame.
The existing layout and other settings are retained.
Host tests: existing regression suite plus 7 input sets x 18 voicings x 31
modes x 4 ranges (15,624 combinations), including MIDI boundary notes,
AS PLAYED press order, HOLD, OFF, mode switching, gate mapping, voicing labels.

V1.9 AUTO TEMPO (historical menu placement superseded by v2.0)
TEMPO is removed from the main page and regular red turns. RED press opens
SETTINGS; TEMPO is before EXIT. Turn from AUTO to 20, up to 300 BPM;
turn left from 20 to AUTO. AUTO shows the rounded last received OP-1 BPM
in its edit page only. It uses Op1fTick.us directly (96 PPQN), retaining
fractional tempo resolution rather than rounding to whole BPM for playback.
No new MIDI clock handler; tempo changes apply at riff boundaries.
NOTE VALUE OFF ignores tempo. SHIFT+RED HOLD and all other controls remain.

V2.0 MENU / CONTROLS
Red turn = VOICING; SHIFT+red = HOLD. Red click = SETTINGS.
SHIFT+yellow and SHIFT+white have no action. TEMPO and GATE are menu-only.
Main graphic otherwise unchanged. Menu viewport is five rows with a fixed
scroll thumb, no up/down arrow buttons. Back preserves selection and scroll.
Host tests: all nine entries accessible in both scroll directions; five labels
rendered per frame, thumb positions checked, tempo/gate limits, gate duration
calculation, new encoder mapping and previous playback regression suite pass.

V2.1 GUI
Main page only: blue type before a new trigger, rooted chord and white notes
after trigger; ARP in blue. Note display holds after release. Changing type
or CHORD/ARP resets the display until another key is pressed. Red SHIFT
arrow indicates HOLD (dim/bright). Green play triangle only for timed repeats.
Bottom row: yellow play mode, red voicing dynamically positioned, white rate
right-aligned. Live pattern shows actual sequencer steps and playhead; idle
shows an illustrative preview, not a random draw or a new generated riff.
Long note lists are truncated on a whole-note boundary to fit the row.
All playback code and the v2.0 settings menu are preserved.
Host tests: g++ -std=c++11 -O2 -Wall -Werror -Wno-unused-variable -Itests tests/test.cpp -o test && ./test
Blackfin target build and real screen appearance still require device verification.

V2.2 GUI FIX
Bottom row y=188 instead of 218; separator y=180; pattern y=58..170.
Main UI foreground stays within y=204 (conservative safe region from
user photo; actual firmware clipping still requires device confirmation).
Top right: green PLAY triangle when playback active, directly left of
SHIFT arrow plus HOLD text. Both HOLD components dim red / bright red.
Notes are truncated before the reserved top-right controls.
No changes to playback, encoder mapping or SETTINGS.

V2.3 STRUM PATTERNS
14 STRUM patterns total (11 new; old STRUM ALT becomes a full UD cycle).
U = low-to-high pitches, D = high-to-low pitches, as in previous STRUM modes.
U, D, UD, DU, UUD, UDD, DDU, DUU, UUDD, DDUU, UUDUD, DDUDU, UUDDD, DUDD.
New patterns are at the end of the yellow encoder list; AS PLAYED is skipped
in CHORD mode. The bottom row shows STRUM plus hand-drawn yellow arrows
(no dependency on Unicode glyphs). Voicing and note value retain their colours.
Each stroke occupies one selected note-value interval; strings are staggered
using STRUM DELAY, limited by interval length and actual tick resolution.
All notes in each stroke have a common scheduled end, limited to the next
stroke. Swing/humanize shift whole strokes within their slots. HOLD and
last-note priority apply to the entire pattern, not each individual stroke.
OFF is still a sustained block chord, ignoring the play mode. As with the
old strum modes, OCTAVE RANGE does not expand the strum voicing.
Capacity raised from 64 to 140 events to accommodate 5 x 28 notes.
Host C++ tests cover all 14 patterns, shared note-off, timing, chord
priority, OFF, 28-note ARP, encoder selection and arrow/text layout bounds;
previous regression suite also passes. Blackfin compilation and device
test still outstanding.

V2.5 PLAYBACK (replaces v2.4; based on v2.3)
SETTINGS > PLAYBACK, turn red left ONCE / right REPEAT (default).
White encoder retains OFF and all 19 note values; no ONCE RATE.
ONCE: one complete timed riff per fresh key-down, even if held or HOLD is
armed. Latest pending key-down starts its full riff at the next boundary;
multiple taps before that boundary coalesce as before (no FIFO). In ONCE
ARP uses the note set captured at the latest key-down. Releasing a key
does not trigger another riff. REPEAT retains all v2.3 behavior.
OFF remains sustained block chord, with the original HOLD behavior,
independent of PLAYBACK. Switching to ONCE completes a running riff;
REPEAT can resume from a held key. No new persistence, UI footer unchanged.
Host simulation verifies settings, all timed modes, both sources, two rates,
HOLD on/off, new taps, full endpoints, OFF and mode transitions.

V2.6 PIANO ROLL
All modes and voicings share at least five visible note guides. One to five
notes use the same 22-pixel lane spacing and 17-pixel note height. The
occupied lanes are centered vertically, with darker unused guides. From
six notes upward, lane spacing and note height scale to the note count
(up to 28). Even note counts are centered between the two middle lanes;
the spare guide for fewer than five even notes lies below the active group.
Playhead height, main labels, playback, encoders and settings are unchanged.

V2.7 GREEN NOTES
All piano-roll bars are dark green; currently sounding time spans are
bright green. Each real note bar displays its pitch and octave in dark
text, centered inside the bar. Normal-size labels are preferred, smaller
labels used when needed; labels are omitted if they cannot fit. Synthetic
idle preview has no note names. Five-lane minimum, pitch order, geometry,
playhead and playback behavior remain unchanged.
