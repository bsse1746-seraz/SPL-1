# M8 — Make-up class scheduling

## Motivation and scope

A scheduled class can be missed or cancelled. This feature does not treat a soft preference violation as cancellation. The coordinator selects an actual occurrence from a previously published timetable and checks suggested replacements with the teacher and students. One teaching week is revised; the recurring master timetable remains unchanged.

The coordinator supplies the same four department CSV inputs plus a timetable CSV exported by TimeTableX. The loader matches each row to an unassigned required session by course, type, teacher, batch and duration. Day, start time and room are converted to internal indices. Repeated equivalent sessions are matched one-to-one in row order. The complete imported schedule must pass validation. Display names must match the current dataset; the format does not contain stable dated occurrence IDs. The loader supports the quoted format emitted by the application, including doubled quote escapes, CRLF and BOM, not arbitrary spreadsheet dialects.

## Algorithm

1. Copy the original placement vector.
2. Choose a cancelled occurrence by its displayed one-based number.
3. Enumerate start slots from the old session's end to the end of Thursday, and all room indices.
4. For each candidate, replace only the selected placement in the copy. Use the existing independent validator to reject clashes, unsuitable rooms, insufficient capacity, unavailable instructors and invalid academic windows.
5. Score the remaining feasible placements with the existing preference scorer. Stable insertion orders them by increasing penalty, then original time and room enumeration order.
6. If the coordinator selects and confirms an option, validate the resulting complete schedule again and export to a new filename.

Because only one session changes, all other preference penalties are constant. Ranking this teacher's options by their session penalty is equivalent to comparing the resulting hierarchy scores for this single move. It does not optimize the whole timetable again.

## Implementation files

- `app/MakeupService.hpp` and `src/app/MakeupService.cpp`: suggestion and confirmation logic.
- `TimetableCsv.hpp` and `src/io/TimetableCsv.cpp`: import existing published exports.
- `src/cli/Console.cpp`: choose occurrence, review alternatives, confirm and export.
- `tests/MakeupTests.cpp`: regression tests for conflicts, capacity, chronology, lab type, malformed imports and unchanged placements.

The original placement vector is const; confirm returns a new vector. Invalid requests throw an exception, and an empty candidate list means there is no eligible later placement with other sessions fixed.

## Complexity and limitations

With N sessions and at most D = 80 times room count potential placements, the straightforward implementation makes at most D full validations. The existing validator's pairwise conflict and course-session matching checks take O(N²) time; stable insertion takes O(D²) in the worst case. Overall worst-case time is O(DN² + D²), excluding input parsing and other inventory scans; storage for the candidate copy and suggestions is O(N + D). This is a deliberate reuse of verified validation, not a claim of optimal runtime.

Only an existing valid schedule under the original input can be loaded. Newly blocked teacher or room times, dated calendar exceptions, student-level availability, next-week recovery and multiple simultaneous cancellations are not modeled. Students' freedom is inferred from their group timetable and manually confirmed by the coordinator. The feature assumes a single-user workflow; an output existence check is not an atomic concurrent file creation guarantee. Cancellation history is not persisted separately. A revised CSV can be loaded again to make another single change, using a fresh output name.

## Worked example

In the synthetic department dataset, Programming is scheduled Monday 09:00–10:00 in Lab-101. Choosing the first occurrence and first suggested replacement moves it to Monday 11:00–12:00 in the same room. All other 11 rows remain unchanged. Entering NO instead of YES produces no revised export. Existing destination files are rejected.

## Viva questions

- Why not rerun the scheduler? To avoid disrupting unrelated confirmed classes.
- Why reuse the validator? To enforce the same hard constraints independently of the original search algorithm.
- Can a professor override a clash? No; designation priority ranks only feasible alternatives.
- What happens if no later slot exists? The system reports failure without changing the original schedule.
- What is not supported? A dated attendance/cancellation database, one-off availability exceptions, automatic student confirmation or a cross-week calendar.

## Verification

The prior 246 C++ tests pass, and M8 adds 29 checks for a total of 275. GCC CLI acceptance also verified explicit decline, confirmed export with exactly one changed row, re-import of the revised timetable, existing-output rejection and preservation of published bytes. Windows verification on 21 December 2026: all 275 tests passed. The interactive demo listed 32 feasible alternatives and the coordinator selected option 31, moving Monday 09:00–10:00 Programming to Thursday 12:00–13:00 in Lab-101. Its penalty was 24 rather than the minimum 4; the coordinator can choose any valid option after confirming actual availability. The application reported successful revised CSV export and zero hard violations. The independent byte-preservation and exact one-row-change checks were conducted in the GCC acceptance run, not repeated in the Windows CLI session. Implementation commit: `5f70f81`.
