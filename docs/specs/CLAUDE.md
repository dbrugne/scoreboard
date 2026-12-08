# Writing requirements

These rules bind every creation or modification of a requirement in `REQUIREMENTS.md`. A change is done when every rule below holds for every requirement it touched.

## Each requirement

- **Necessary**: removing it would leave the scoreboard missing a behaviour someone needs.
- **Atomic**: one behaviour, one sentence. An "and" or "or" joining two behaviours makes two requirements.
- **Unambiguous**: one possible reading. Every quantity has a number, a unit and, when measured, a tolerance ("within 1 s", "25 ms ± 5 ms").
- **Verifiable**: a test, a measurement or an inspection can prove it holds, and the requirement names it.
- **Feasible** on the hardware of `docs/HARDWARE.md`.
- **Solution-free**: it states what the scoreboard does as seen from outside (buttons, display, speaker, power), never how the firmware does it.
- **Complete**: it reads alone, with its trigger or state and its expected result.
- **Positive**: it states what happens. "A press on undo with an empty history leaves the score unchanged", rather than "undo shall not fail".

## Wording

One sentence in English, with "shall" as the only normative verb, following one EARS pattern:

| Pattern | Form |
|---|---|
| Ubiquitous | The scoreboard shall *response*. |
| Event | When *trigger*, the scoreboard shall *response*. |
| State | While *state*, the scoreboard shall *response*. |
| Unwanted | If *abnormal condition*, then the scoreboard shall *response*. |
| Optional | Where *option is enabled*, the scoreboard shall *response*. |

Patterns combine in that order: "While *state*, when *trigger*, the scoreboard shall *response*."

Every term with a project meaning is defined once in the glossary of `REQUIREMENTS.md` and used with that meaning only.

## The set

- **Consistent**: no two requirements can demand different results in the same situation.
- **Covering**: each behaviour has its nominal case, its limits (maximum score, empty history) and its abnormal cases (missing expander, power cut).
- **Single**: each behaviour is specified by one requirement; others refer to it by ID.

## Identifiers

`CAT-NNN`: the category prefix, then a three-digit number allocated in increasing order within the category. An ID keeps its meaning for life: a deleted requirement's ID stays unused, and each category states its next free ID.

## Categories

| Prefix | Category | Scope |
|---|---|---|
| MAT | Match | Points, fouls, penalty, score limits, undo, new match |
| INP | Inputs | Buttons, debounce, repeat guard, serial console |
| DSP | Display | Screens, layout, brightness |
| ANI | Animations | Transient visual feedback |
| SND | Sound | Audio feedback |
| PER | Persistence | What survives a power cut |
| SYS | System | Boot, timing, degraded modes |

A new category needs the owner's validation.

## Format

```markdown
### MAT-001

When the left point button is pressed, the scoreboard shall add one point to the left team.

- Verification: test `test_points_and_fouls`
- Status: Approved
- Rationale: only when the reason is not obvious.
```

- **Verification** is one or more, separated by `;`, of `test <function name>` (host unit test), `bench: <procedure and expected observation>` (on the hardware) or `inspection: <what to look at>`.
- **Status** is `Draft` (written, awaiting the owner's validation), `Approved` (validated by the owner) or `Verified` (approved, implemented, and its verification passes). Only the owner moves a requirement out of `Draft`; editing the sentence of an `Approved` or `Verified` requirement returns it to `Draft`.
