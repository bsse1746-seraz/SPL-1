# Seven-day development plan

This is a proposed sequence beginning 15 December 2026. Daily progress depends on available study time and the final presentation requirements. Completion should be reported against demonstrated features. A percentage alone cannot establish readiness.

The starting point is the modular implementation on main at `4aea8b2`. It passed 74 baseline checks during restart verification. M4.1 adds scoring and was pushed as `a37553a` with documentation at `a9a2c3b`. M4.2 passed 120 checks on Windows and was pushed at `a705bc8` with documentation at `5785783`. M4.3 passed 135 checks on Windows and was pushed at `2997fc1` with documentation at `5b290f8`. M5 passed 183 checks on Windows and was pushed at `857bfad` with documentation at `a881c18`. M6 passed 228 checks on Windows and was pushed at `0394654` with documentation at `df46cfc`. M6.1 scalability testing passed ten Windows runs and was pushed at `4b75c9d` with documentation at `c0f89cf`. On 20 December, M7 passed 246 Windows self-checks and all ten MRV scalability runs; implementation pushed at `854857f`. On 21 December, M8 passed 275 GCC and Windows checks and the interactive make-up demonstration; implementation pushed at `5f70f81`. M9.1 and M9.2 completed on 21 December 2026. The Qt desktop foundation was pushed at 6798420; 275 regression tests and 11 manual GUI checks passed. M9.3 implementation was pushed at 66e5dd6 with 275 passing regression tests and successful manual GUI acceptance. Remaining: real-world compatibility, GUI scheduling integration, PDF export and final evaluation.

| Day | Deliverable | Acceptance evidence |
| --- | --- | --- |
| 1 | Teacher preference modeling and weighted scoring | Existing tests pass, custom weights change the score, hard constraints still hold, Windows build verified. |
| 2 | M4.2 designation modeling and rank scoring | Equal-rank ties, strict priority comparison, and hard constraints tested. |
| 3 | M4.3 hierarchy-aware selection with search limits | A fixture improves the lexicographic score of the first feasible timetable; search-limit status and hard validation are reported accurately. |
| 4 | Advanced validation, MRV and forward checking as time permits | Comparable fixtures report validity, attempts, and elapsed time for baseline and heuristic modes. |
| 5 | Teacher, room, group, availability and preference file inputs plus timetable views | A second dataset works without editing C++ resource arrays. |
| 6 | Required GUI integration | A small interface loads data, calls the existing service, displays a timetable, and exports it. Use Qt 6 Widgets and the existing C++17 scheduling service. |
| 7 | Regression checks, evaluation, documentation, and rehearsal | Repeatable build, passing checks, impossible-case demo, documented limitations, and a reviewed release checkpoint. |

Before each feature commit, review the exact staged paths and run the relevant checks. Record meaningful implementation, test, and learning changes. Commit and push after Windows verification. Preserve unrelated files and existing stashes.

The release target is an end-to-end demonstration that loads department data, schedules with fixed teacher assignments, respects all implemented hard constraints, reports and improves preference costs, and exports a timetable. A GUI is required for final submission; Qt 6 Widgets has been selected. Make-up scheduling should be implemented after stable department data and optimization, if time permits, without compromising regression checks. The seven-day sequence is a target rather than a guarantee.

M9.3A.1: Quarter-credit support verified with 289 tests and successful GUI acceptance. Implementation: 87c42a8.

M9.4 completed: GUI scheduling integration verified with 289 passing regression tests, 12 scheduled sessions, zero hard violations and optimal preference penalty 16. Implementation: 02213c8. Calendar customization and co-teaching are outside the revised SPL-1 scope.

M9.5 completed: weekly timetable and resource filtering implemented. 289 regression tests passed. Implementation: 4a8b148.

M9.6 completed: make-up scheduling GUI integrated and verified with 289 passing regression tests. Implementation: 856a3a3.
