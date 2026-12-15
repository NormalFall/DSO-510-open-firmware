# Documentation guidelines

Back to [AGENTS.md](../../AGENTS.md).

`AGENTS.md` is loaded in every session; everything under `docs/agents/` is
loaded on demand.  That only works while the notes stay short and each fact has
exactly one home.  These are the rules that keep it that way - they exist
because the file grew from ~80 to ~850 lines by accreting rationale.

## Budgets

| Limit | Value |
| --- | --- |
| `AGENTS.md` | 120 lines |
| one topic file | 180 lines |

The numbers are a prompt to reorganise, not a target: when a file reaches one,
split it along a subsystem seam and add the index rows.

## Rules

1. **The index is an index.**  New knowledge goes into a topic file; `AGENTS.md`
   gets one table row, plus one imperative line under *Hard rules* if the rule
   can never be broken.
2. **Hard rules are one line.**  The mechanism that makes them necessary lives
   in the topic file and is linked, not restated.
3. **One fact, one home.**  The second place links to the first instead of
   repeating it - a fact written down twice is a merge waiting to happen.
4. **Rules, not history.**  Write "Do X"; add only the fragment of "because Y"
   that stops a reader from removing X.  No dates, no "we tried", no run
   counts, no debugging transcripts, no "observed on hardware" anecdotes -
   the behaviour that a test asserts belongs in `verified.md`.
5. **No build output in prose.**  Image size, hashes, heap, stack marks and free
   RAM come from `make report` and the console, never from a doc.
6. **Tables for enumerations.**  Pins, keys, commands, ownership and symptoms
   get one line per entry; prose lists of the same data are bloat.
7. **Delete freely.**  A paragraph that repeats a code comment, the `help`
   output or a function name is not a spec; drop it or turn it into a rule.
8. **New topic file:** `# Title`, `Back to [AGENTS.md](../../AGENTS.md).`,
   within budget, one row in the index table, linked from the related topic.
9. **When a file hits its budget**, split it along a subsystem seam and update
   the index; do not simply raise the number.

## Where a fact goes

| Fact | File |
| --- | --- |
| pin, register, clock, magic value, bootloader layout | [hardware](hardware.md) |
| peripheral ownership, locking, ISR rules, SysTick, stacks | [rtos](rtos.md) |
| key events, hold/long-press policy, page switching | [input](input.md) |
| probe calibration, test pages, loop/trigger tests | [test-pages](test-pages.md) |
| build, flash, updater, recovery | [build](build.md) |
| source tree, task table, linker/startup | [architecture](architecture.md) |
| console command list | [console](console.md) |
| error line, symptom, mystery | [debugging](debugging.md) |
| "it works, expect N" | [verified](verified.md) |
| test order | [testing](testing.md) |
| Ghidra projects and scripts | [reverse-engineering](reverse-engineering.md) |

## Before committing a doc change

- The new fact has exactly one home, and the index row exists.
- No `make report` number, no unpinned digest, no story where a rule was enough.
- New prose is a rule or a table row, not an explanation.
- Links resolve.
