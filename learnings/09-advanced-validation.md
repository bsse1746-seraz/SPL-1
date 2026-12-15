# M5 — Advanced validation and testing

## Why validate before searching?

A university coordinator may enter invalid teacher IDs, malformed availability, a zero-capacity room or incorrect course credits. These are input errors, not scheduling conflicts. Searching such data wastes effort and can produce misleading errors or invalid indexing. M5 separates malformed data from valid but infeasible problems.

For instance, a teacher with an availability row containing fewer than 80 half-hour units is malformed. A teacher with a complete row containing only false values is a legitimate availability configuration. A required class for the latter teacher is infeasible.

## Where validation happens

- `validateProblem` checks the resource model and session integrity and throws invalid_argument with a diagnostic on malformed data.
- `SchedulingService::generate` and the optimizer reject malformed input and invalid preference configuration before searching.
- The existing lower-level boolean Scheduler::generate returns false for malformed hard input without starting search. This preserves its return convention.
- `validate` independently checks problem integrity, then every complete placement, including teacher/group/room clashes, academic windows, capacity, suitability and teacher availability.
- `exportCSV` calls the final validator before opening the output path, so invalid data cannot truncate an existing export.

Preference validation is separate from hard-constraint validation. Valid but conflicting preferences do not make a schedule infeasible.

## Session integrity

A prepared Problem can contain both course requirements and generated sessions. The new validation checks that the two agree exactly. It regenerates the expected sessions using the credit policy and approved patterns, then matches each supplied session against an unmatched expected session. Matching checks the course label, assigned teacher, group, duration and theory/lab type.

For example, a course with two one-hour theory sessions and one two-hour lab requires three specific sessions. Removing one, duplicating another instead, changing a teacher or changing the duration is invalid even if the remaining placements have no time conflicts.

The same collection of sessions in a different order is accepted. Repeated identical sessions are matched individually. A vector<bool> records which expected entries have already been matched, so an entry cannot be counted twice. If a problem supplies only prepared sessions and no course requirements, the independent resource and scheduling checks still apply.

For N sessions, handwritten matching takes O(N^2) time and O(N) auxiliary space, similar to the pairwise final clash checks. The required-session generator now rejects excess contact time before accumulating beyond the allowed amount. The matching validates consistency with the supplied course data, not with any external official university record.

## Test strategy

The 135 previous checks are unchanged. M5 adds 48 checks in ValidationTests.cpp, registered in both the CMake and PowerShell builds. They cover:

- Empty and malformed problem inputs, missing/extra or malformed availability rows, invalid IDs, capacities, types and durations.
- Missing, extra, substituted and modified credit sessions; reordered sessions remain valid.
- Invalid placement indices, unavoidable group clashes and hard-unavailable teachers.
- Contradictory soft preferences and large penalty weights.
- Malformed course CSV and safe, isolated export tests.

The exporter tests create their own temporary directory, verify file bytes remain unchanged on rejection, and clean up only that directory. They do not touch the user's timetable.csv.

## Verification and limitations

The GCC C++17 development run passed all 183 checks. AddressSanitizer and UndefinedBehaviorSanitizer also passed with no diagnostics; leak detection was disabled because LeakSanitizer cannot run in this environment. This is not a leak-check result. The baseline and optimized demo retain penalties 34 and 8, respectively; the course CSV demo retains nine valid sessions. A zero optimization budget retains a feasible incumbent, and the impossible demo does not overwrite an existing export. Windows verification is required before committing.

Resource IDs are numeric indices. Resource-name uniqueness and actual department data loading are not yet implemented. The validator uses the current supplied course requirements as the reference; it cannot verify whether that source itself represents official requirements. A valid export may still fail after opening due to an I/O error; atomic replacement is not implemented. The initial feasibility search is still not time-bounded. These are deliberate future work items, not evidence of full production readiness.

## Viva questions

- **Malformed vs infeasible?** Malformed means the input fails its structural/domain rules. Infeasible means all input rules hold but no timetable satisfies all hard constraints.
- **Why validate course-session consistency?** A clash-free timetable could omit a required class, change credit hours or silently reassign a teacher. Matching proves all intended sessions are represented.
- **Why not compare the order?** Order is not part of academic requirements. It can change with future search heuristics.
- **Why do conflicting soft preferences remain valid?** They express desires, not mandatory constraints. The optimizer minimizes their penalty under the hierarchy.
- **Why validate before opening an export?** Opening a file for writing can erase its contents. Invalid schedules should not destroy previous output.
- **Are 183 tests proof that the project has no bugs?** No. They establish the behavior of tested scenarios; new datasets and features require more verification.
