# Requirements

Writing rules: [`CLAUDE.md`](CLAUDE.md).

## Glossary

| Term | Meaning |
|---|---|
| Left, right | Sides as seen by the audience. |
| Score | Each team's points and fouls. |
| Command | A request issued by an input: point or foul for one team, undo, brightness, new match. |
| Ignore | Discard a press or a command, leaving the match unchanged. |
| Accepted | Said of a press or a command that no requirement ignores. |
| Action | An accepted point or foul command, together with the penalty point it gave. |
| History | The actions of the match, in order. |
| Match | The score and its history. |
| Animation | One entry of the animation table of the ANI section, played between the score screen before a point or a foul and the score screen after it. |
| Press | The time a button is held down, from the moment INP-001 registers it. |
| Expander | The I2C I/O expander the seven buttons are wired to; its pins and addresses are in `docs/HARDWARE.md`. |
| Detected | Said of the expander once it has answered on the I2C bus. |

## MAT — Match

Next ID: MAT-011

### MAT-001

When a point command is accepted for a team, the scoreboard shall add one point to that team.

- Verification: test `test_points_and_fouls`
- Status: Draft

### MAT-002

When a foul command is accepted for a team, the scoreboard shall add one foul to that team.

- Verification: test `test_points_and_fouls`
- Status: Draft

### MAT-003

When a team receives its third foul, the scoreboard shall set that team's fouls to 0.

- Verification: test `test_third_foul_gives_opponent_a_point_and_clears_fouls`
- Status: Draft

### MAT-004

While a team has fewer than 19 points, when the opposing team receives its third foul, the scoreboard shall add one point to that team.

- Verification: test `test_third_foul_gives_opponent_a_point_and_clears_fouls`
- Status: Draft

### MAT-005

While a team has 19 points, when a point command is received for that team, the scoreboard shall ignore it.

- Verification: test `test_points_are_capped_and_capped_points_are_not_recorded`
- Status: Draft
- Rationale: the display has room for one narrow tens digit.

### MAT-006

While a team has 19 points, when the opposing team receives its third foul, the scoreboard shall leave that team's points at 19.

- Verification: test `test_points_are_capped_and_capped_points_are_not_recorded`
- Status: Draft

### MAT-007

When an undo command is accepted, the scoreboard shall restore the match as it stood before its latest action.

- Verification: test `test_undo_walks_back_the_history`; test `test_undo_of_third_foul_reverts_foul_and_point_together`
- Status: Draft

### MAT-008

While the history is empty, when an undo command is received, the scoreboard shall ignore it.

- Verification: test `test_undo_walks_back_the_history`
- Status: Draft

### MAT-009

While the history holds 255 actions, when a point or foul command is received, the scoreboard shall ignore it.

- Verification: test `test_full_match_drops_actions`
- Status: Draft
- Rationale: bounds the stored match, far above a real one.

### MAT-010

When a new-match command is received, the scoreboard shall start a match with no points, no fouls and an empty history.

- Verification: test `test_new_match_clears_score_and_history`
- Status: Draft

## INP — Inputs

Next ID: INP-016

### INP-001

When a button's contact has stayed closed for 40 ms, the scoreboard shall register a press.

- Verification: test `test_point_fires_on_press_once`
- Status: Draft

### INP-002

If a button's contact closes for less than 25 ms, then the scoreboard shall register no press.

- Verification: test `test_bounce_shorter_than_debounce_is_filtered`
- Status: Draft

### INP-003

While a button is pressed, if its contact opens for less than 25 ms, then the scoreboard shall keep the same press going.

- Verification: test `test_bounce_during_press_is_filtered`
- Status: Draft

### INP-004

When a press on a point button is accepted, the scoreboard shall issue one point command for that button's team.

- Verification: test `test_point_fires_on_press_once`
- Status: Draft

### INP-005

When a press on a foul button is accepted, the scoreboard shall issue one foul command for that button's team.

- Verification: test `test_foul_buttons_issue_foul_commands`
- Status: Draft

### INP-006

When the undo button is pressed, the scoreboard shall issue one undo command.

- Verification: test `test_undo_fires_on_press_and_repeats_without_guard`
- Status: Draft

### INP-007

When the brightness button is pressed, the scoreboard shall issue one brightness command.

- Verification: test `test_brightness_fires_on_each_press`
- Status: Draft

### INP-008

When a press on the reset button has lasted 1.7 s, the scoreboard shall issue one new-match command.

- Verification: test `test_reset_held_fires_once`
- Status: Draft
- Rationale: a long hold on a rear button protects the match from an accidental reset.

### INP-009

When the reset button is released before its press has lasted 1.7 s, the scoreboard shall leave the match unchanged.

- Verification: test `test_reset_released_before_hold_does_nothing`
- Status: Draft

### INP-010

If a point or foul button is pressed less than the repeat-guard delay after the latest accepted press of the same button, then the scoreboard shall ignore that press.

- Verification: test `test_repeat_on_same_button_is_ignored_within_guard`
- Status: Draft
- Rationale: a double press on point or foul is a mistake; repeated undo and brightness presses are intended.

### INP-011

The scoreboard shall handle each button whatever the state of the other buttons.

- Verification: test `test_both_points_pressed_together`; test `test_points_still_fire_while_reset_is_held`
- Status: Draft

### INP-013

When one of these characters is received on the serial console, the scoreboard shall issue its command: `q` point left, `a` foul left, `p` point right, `l` foul right, `u` undo, `b` brightness, `R` new match.

- Verification: bench: send each character, observe its command's effect
- Status: Draft

### INP-014

The repeat-guard delay shall be a build-time setting, 0.5 s by default, where 0 accepts every press.

- Verification: inspection: `kRepeatGuardMs` in `lib/core/buttons.h`
- Status: Draft

### INP-015

The scoreboard shall read each button on the expander pin that `docs/HARDWARE.md` assigns to it.

- Verification: bench: press each button with the hardware test mode of SYS-012 enabled
- Status: Draft

## DSP — Display

Next ID: DSP-018

### DSP-001

While the new-match prompt is not shown, the scoreboard shall show the score screen.

- Verification: bench: the score is visible at rest and after the reset button is released
- Status: Draft

### DSP-002

The score screen shall show the left team's score in the left half of the display and the right team's in the right half.

- Verification: inspection: `preview/score_*.bmp`
- Status: Draft

### DSP-003

The score screen shall show each team's points as a decimal number without a leading zero.

- Verification: inspection: `preview/score_*.bmp`
- Status: Draft

### DSP-004

The score screen shall show each team's fouls as 3 circles, as many filled, from the top, as the team has fouls.

- Verification: inspection: `preview/score_*.bmp`
- Status: Draft

### DSP-005

When the score changes and neither ANI-004 nor ANI-005 calls for an animation, the scoreboard shall show the new score within 100 ms.

- Verification: bench: film a button press and the display at 120 frames/s or more
- Status: Draft

### DSP-006

The display shall refresh at 120 Hz or more.

- Verification: bench: `?` on the serial console
- Status: Draft
- Rationale: below that, the display flickers on camera.

### DSP-007

When a brightness command is received, the scoreboard shall set the display to the next brightness level of the cycle 25 % → 50 % → 75 % → 25 % of the panel's maximum.

- Verification: bench: four presses on brightness show three distinct levels, then the first again
- Status: Draft
- Rationale: no 100 % level, to bound the current drawn and the glare.

### DSP-008

While the score screen or an animation is shown, the scoreboard shall show the brightness gauge over it until 1 s ± 0.1 s after the latest brightness command.

- Verification: bench: time the gauge after one press, and after two presses 0.5 s apart
- Status: Draft

### DSP-009

The brightness gauge shall show 3 segments, as many filled as the rank of the brightness level in its cycle.

- Verification: inspection: `preview/brightness_*.bmp`
- Status: Draft

### DSP-010

While the brightness gauge is shown, the score screen shall keep both teams' scores entirely visible.

- Verification: inspection: `preview/brightness_*.bmp`
- Status: Draft

### DSP-011

While the reset button is pressed and its press has not yet issued a new-match command, the scoreboard shall show the new-match prompt in place of the score screen.

- Verification: bench: hold the reset button for 3 s, release, hold again for 6 s
- Status: Draft

### DSP-012

The new-match prompt shall show the text "Nouveau match ?".

- Verification: inspection: `preview/reset_prompt.bmp`
- Status: Draft

### DSP-013

The new-match prompt shall show a progress bar filled in proportion to the duration of the reset button's press, full at 1.7 s.

- Verification: bench: the bar fills over the length of the reset recording
- Status: Draft

### DSP-016

When the new-match command is issued, the scoreboard shall show the splash image for 3 s ± 0.1 s, then the score screen.

- Verification: bench: hold the reset button until the match resets, time the splash image
- Status: Draft

### DSP-014

While no animation plays, when a press on a point button is ignored, the scoreboard shall show a no-entry sign in place of that team's score for 400 ms ± 20 ms.

- Verification: inspection: `preview/ignored_point_left.bmp`; bench: press a point button twice within the repeat guard
- Status: Draft
- Rationale: tells whoever pressed that the press was seen and refused; a blink would be mistaken for an animation.

### DSP-015

While no animation plays, when a press on a foul button is ignored, the scoreboard shall show a no-entry sign in place of each of that team's foul circles for 400 ms ± 20 ms.

- Verification: inspection: `preview/ignored_foul_right.bmp`; bench: press a foul button twice within the repeat guard
- Status: Draft

### DSP-017

The score screen shall show each team's points centred horizontally between that team's foul circles and the centre line of the display.

- Verification: inspection: `preview/score_*.bmp`
- Status: Draft
- Rationale: the units digit moves when the tens digit appears.

## ANI — Animations

Next ID: ANI-012

Animation table. Each entry is described for the left team.

| ID | Kind | What it shows | Duration |
|---|---|---|---|
| P01 | Point | The score shakes harder and harder, explodes into sparks, the new score pops up. | 1.65 s |
| P02 | Point | A pump shotgun comes in from the team's edge of the display, in front of everything, and blows the other team's score to pieces; the pieces come back together. | 1.8 s |
| P03 | Point | A boxing glove on a spring comes in from the team's edge of the display and knocks the other team's score away; it wobbles back. | 1.45 s |
| P04 | Point | A block falls on the other team's score and flattens it; the score springs back. | 1.7 s |
| P05 | Point | The score spins like a slot machine reel and stops on the new score. | 1.25 s |
| P06 | Point | The new score falls from the top, pushes the old one out and bounces. | 1.0 s |
| P07 | Point | The old score lifts off like a rocket; the new one rises from the bottom. | 1.5 s |
| P08 | Point | The old score melts column by column; the new one pours in from the top. | 1.4 s |
| P09 | Point | The score glitches: shifted rows, split colours. | 0.9 s |
| P10 | Point | A laser cuts the other team's score in two; the halves slide apart and join again. | 1.5 s |
| P11 | Point | Five fireworks burst over the display. | 2.05 s |
| P12 | Point | The score turns over like a card. | 0.7 s |
| P13 | Point | The score swells, turns pink and bursts into confetti. | 1.5 s |
| P14 | Point | Lightning strikes the other team's score, which stays charred for a moment. | 1.4 s |
| F01 | Foul | The circle fills and sends out rings. | 0.9 s |
| F02 | Foul | A yellow card pops up over the team's score, then shrinks into the circle. | 1.3 s |
| F03 | Foul | The filled circle falls from the top like a stamp; the picture shakes. | 0.8 s |
| F04 | Foul | The circle fills with liquid poured from the top. | 0.95 s |
| F05 | Foul | The circle spins like a coin and lands filled. | 1.1 s |
| F06 | Foul | A tomato flies across the display and splats on the circle. | 1.1 s |
| F07 | Foul | The team's score turns red and shakes with anger. | 1.0 s |
| F08 | Foul | A mallet comes down on the circle. | 1.05 s |

### ANI-001

While an animation plays, the scoreboard shall handle every press as it does at rest.

- Verification: bench: press point twice during one animation, the score gains two points at once
- Status: Draft

### ANI-002

When the splash image appears, the scoreboard shall grow it from the centre of the display to its full size in 1 s ± 0.1 s.

- Verification: inspection: `preview/splash_0100.bmp`, `preview/splash_0300.bmp`, `preview/splash_0600.bmp`; bench: watch the splash at power-on
- Status: Draft

### ANI-003

While the splash image is shown at its full size, the scoreboard shall show yellow and white sparkles, one pixel each, on dark pixels all over the display, each lit for 160 ms ± 20 ms.

- Verification: inspection: `preview/splash_2000.bmp`; bench: watch the splash at power-on
- Status: Draft

### ANI-004

When a team gains a point, by a point command or by a penalty, the scoreboard shall play one point animation of the animation table.

- Verification: test `test_point_calls_for_a_point_animation`; test `test_third_foul_calls_for_the_opponents_point_animation`; test `test_third_foul_without_penalty_point_calls_for_no_animation`; bench: press a point button
- Status: Draft

### ANI-005

When a foul command fills one of a team's foul circles, the scoreboard shall play one foul animation of the animation table on that circle.

- Verification: test `test_foul_calls_for_a_foul_animation`; bench: press a foul button
- Status: Draft

### ANI-006

When an animation is to be played, the scoreboard shall choose it at random among those of its kind, the one of that kind played last excepted.

- Verification: bench: press a point button ten times while the serial console names each animation, no name comes twice in a row
- Status: Draft

### ANI-007

The scoreboard shall play each animation for the duration the animation table gives ± 50 ms, then show the score screen.

- Verification: test `test_every_animation_ends_on_the_new_score`; bench: film an animation and time it
- Status: Draft

### ANI-008

The scoreboard shall draw each animation of the right team as the mirror image of the left team's, the digits keeping their reading direction.

- Verification: test `test_every_animation_ends_on_the_new_score`; inspection: the page rendered by `python3 tools/make_animations.py right`
- Status: Draft

### ANI-009

While an animation plays, when a command other than brightness is received, the scoreboard shall end that animation within 100 ms.

- Verification: bench: press the undo button during an animation, the score screen shows at once
- Status: Draft
- Rationale: the score shown never lags behind the referee; an accepted point or foul then starts its own animation.

### ANI-010

While an animation plays, when a press is ignored, the scoreboard shall keep playing the animation.

- Verification: bench: press the same point button twice within the repeat guard, the animation plays to its end without a no-entry sign
- Status: Draft

### ANI-011

While an animation plays, the scoreboard shall draw a new picture at least 20 times per second.

- Verification: bench: play every animation, then send `?` on the serial console, the slowest animation frame reported is 50 ms or less
- Status: Draft

## SND — Sound

Next ID: SND-007

### SND-001

When a button press is accepted, the scoreboard shall play that button's sound on the speaker.

- Verification: bench: press each button, listen; press a point button twice within the repeat guard, one sound
- Status: Draft

### SND-003

The sound of the point, foul, undo and brightness buttons shall be the recording `tools/make_sounds.py` assigns to each.

- Verification: bench: press each of these buttons, compare with its recording
- Status: Draft

### SND-005

When the new-match prompt appears, the scoreboard shall play the reset recording, and no other sound when the new-match command is issued.

- Verification: bench: hold the reset button until the match resets
- Status: Draft
- Rationale: the hold lasts as long as the recording, so the sound and the progress bar end together.

### SND-006

When the reset button is released before the new-match command is issued, the scoreboard shall stop the reset recording.

- Verification: bench: press the reset button and release it at once
- Status: Draft

### SND-004

When a button press is accepted while a recording plays, the scoreboard shall stop that recording and play the new sound.

- Verification: bench: press point then foul within the point recording
- Status: Draft
- Rationale: a long recording must not delay the feedback of the next press.

### SND-002

If the audio codec does not answer at power-on, then the scoreboard shall operate without sound.

- Verification: inspection: `audio::tone` does nothing until `audio::begin` succeeds
- Status: Draft

## PER — Persistence

Next ID: PER-007

### PER-001

When powered on, the scoreboard shall restore the match as it stood at power-off.

- Verification: test `test_persisted_image_restores_score_and_history`; bench: cut the power mid-match, power on, undo once
- Status: Draft

### PER-002

If the power is lost while a command is being handled, then at the next power-on the scoreboard shall restore the match as it stood either before or after that command.

- Verification: inspection: `src/storage.cpp` stores the match in one atomic write
- Status: Draft

### PER-003

If the stored history contains an invalid action, then the scoreboard shall restore the actions that precede it.

- Verification: test `test_load_stops_at_corrupted_byte`
- Status: Draft

### PER-004

If no history is stored, then the scoreboard shall start a match with no points, no fouls and an empty history.

- Verification: bench: power on after erasing the flash
- Status: Draft

### PER-005

When powered on, the scoreboard shall restore the brightness level in use at power-off.

- Verification: bench: set 75 %, cut the power, power on
- Status: Draft

### PER-006

If no valid brightness level is stored, then the scoreboard shall use the 25 % level.

- Verification: bench: power on after erasing the flash
- Status: Draft

## SYS — System

Next ID: SYS-018

### SYS-001

When powered on, the scoreboard shall show the splash image within 1 s, and the score screen 3 s ± 0.1 s after power-on.

- Verification: bench: time the splash image at power-on
- Status: Draft

### SYS-016

While the splash image is shown, at power-on or after a new-match command, the scoreboard shall handle every press as it does on the score screen.

- Verification: bench: press a point button during the splash image, the score shown after it has gained one point
- Status: Draft

### SYS-002

If its firmware stalls, then the scoreboard shall restart on its own.

- Verification: inspection: `setup()` in `src/main.cpp` enables the loop watchdog
- Status: Draft

### SYS-003

If the display cannot start, then the scoreboard shall report it on the serial console.

- Verification: inspection: `setup()` in `src/main.cpp`
- Status: Draft

### SYS-004

When `?` is received on the serial console, the scoreboard shall print the display's refresh rate, the number of actions in the history, the brightness level and the duration of the slowest animation frame drawn since the previous `?`.

- Verification: bench: send `?`
- Status: Draft

### SYS-005

When powered on, the scoreboard shall print on the serial console every I2C address that answers.

- Verification: bench: read the boot messages
- Status: Draft

### SYS-006

If no expander answers at its default address and at least one answers at another address of its range, then the scoreboard shall use the lowest of these.

- Verification: bench: move an address jumper, the buttons still work
- Status: Draft

### SYS-007

When it uses the expander at another address than the default one, the scoreboard shall print that address on the serial console.

- Verification: bench: move an address jumper, read the boot messages
- Status: Draft

### SYS-008

While the expander is not detected, the scoreboard shall keep handling the serial console.

- Verification: bench: unplug the expander, power on, send `q` on the serial console
- Status: Draft

### SYS-009

If the expander is not detected at power-on, then the scoreboard shall report it on the serial console.

- Verification: bench: unplug the expander, read the boot messages
- Status: Draft

### SYS-010

While the expander is not detected, the scoreboard shall try to detect it every 2 s ± 0.2 s.

- Verification: bench: power on without the expander, plug it, the buttons work within 3 s
- Status: Draft

### SYS-011

When a press is registered, the scoreboard shall print the button's name and its input pin on the serial console.

- Verification: test `test_just_pressed_reports_each_registered_press_once`; bench: press each button, read the serial console
- Status: Draft

### SYS-012

Where the hardware test mode is enabled at build time, the scoreboard shall show on the display the name of the latest pressed button.

- Verification: bench: flash the `hwtest` environment, press each button
- Status: Draft
- Rationale: checks the wiring on the assembled panel.

### SYS-013

Where the hardware test mode is enabled at build time, the scoreboard shall show on each module its number, 1 to 4 from the left, a mark in its top-left corner and an arrow pointing up.

- Verification: inspection: `preview/hwtest.bmp`; bench: flash the `hwtest` environment, compare the display with that image
- Status: Draft
- Rationale: reveals a module mounted the other way round or chained out of order.

### SYS-014

Where the hardware test mode is enabled at build time, the scoreboard shall leave the stored match and brightness level unchanged.

- Verification: bench: flash `hwtest`, press buttons, flash `scoreboard`, the earlier match is restored
- Status: Draft

### SYS-015

Where the hardware test mode is enabled at build time, when powered on, the scoreboard shall play an 880 Hz tone for 0.3 s on the speaker.

- Verification: bench: flash the `hwtest` environment, listen at power-on
- Status: Draft
- Rationale: checks the codec, the amplifier and the speaker.

### SYS-017

When the expander stops answering, the scoreboard shall keep the score screen shown with the score unchanged.

- Verification: bench: unplug the expander mid-match, the score stays shown
- Status: Draft
- Rationale: a lost expander is a wiring fault, fixed in the wiring.
