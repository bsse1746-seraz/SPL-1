# Seven-day development plan

This is a proposed sequence beginning 15 December 2026. Daily progress depends on available study time and the final presentation requirements. Completion should be reported against demonstrated features. A percentage alone cannot establish readiness.

The starting point is the modular implementation on main at `4aea8b2`. It passed 74 baseline checks during restart verification. The M4 Step 1 candidate adds scoring and passes 105 checks in a GCC C++17 build. Windows installation, verification, and the feature commit are pending.

| Day | Deliverable | Acceptance evidence |
| --- | --- | --- |
| 1 | Teacher preference modeling and weighted scoring | Existing tests pass, custom weights change the score, hard constraints still hold, Windows build verified. |
| 2 | Teacher availability and preference file input | File data changes the schedule or score, malformed input is rejected with clear errors. |
| 3 | Preference-aware selection with search limits | A fixture improves on the first feasible score, the selected timetable passes independent validation, search-limit status is reported accurately. |
| 4 | MRV and forward checking | Comparable fixtures report validity, attempts, and elapsed time for baseline and heuristic modes. |
| 5 | Teacher, room, and group inputs plus useful timetable views | A second dataset works without editing C++ resource arrays. |
| 6 | User interface integration if required for the final scope | A small interface loads data, calls the existing service, displays a timetable, and exports it. Confirm the GUI toolkit before implementation. |
| 7 | Regression checks, evaluation, documentation, and rehearsal | Repeatable build, passing checks, impossible-case demo, documented limitations, and a reviewed release checkpoint. |

Before each feature commit, review the exact staged paths and run the relevant checks. Record meaningful implementation, test, and learning changes. Commit and push after Windows verification. Preserve unrelated files and existing stashes.

The release target is an end-to-end demonstration that loads department data, schedules with fixed teacher assignments, respects all implemented hard constraints, reports and improves preference costs, and exports a timetable. GUI requirements and daily available hours must be confirmed before promising the full seven-day scope.
