# TimeTableX roadmap

| Milestone | Scope | Evidence to collect |
| --- | --- | --- |
| M1–M3, implemented | Calendar and clashes, credit-based sessions and CSV, capacity and lab suitability. | Existing 74 checks and the nine-session sample demo. |
| Modular refactor, implemented | Separate core, application service, CSV, CLI, and tests. | Baseline output parity and reproducible builds. |
| M4.1, implemented | Weighted preferences for days, time ranges and days off. | 105 checks at the M4.1 checkpoint. |
| M4.2, implemented | Academic designation model, rank totals and lexicographic score comparison. | 120 checks passed in GCC and Windows; committed at `a705bc8` and documented at `5785783`. |
| M4.3, implemented | Hierarchy-aware timetable selection with branch-and-bound and an improvement attempt limit. | 135 checks passed in GCC and Windows; demo cost 34 to 8. Implementation `2997fc1`, documentation `5b290f8`. |
| M5, implemented | Advanced input and session integrity, infeasible inputs, safe export and regression cases. | 183 checks passed on GCC and Windows; implementation `857bfad`, documentation `a881c18`. |
| M6, implemented | Four structured department CSV inputs, ID mapping, dynamic batch/teacher/room views and export. | 228 checks passed in GCC and Windows; synthetic twelve-session dataset improves score 65 to 16. Implementation `0394654`, documentation `df46cfc`. |
| M6.1, implemented | Synthetic scalability fixtures for 60–480 students. | Ten Windows runs passed; test commit `4b75c9d`, documentation `c0f89cf`. |
| M7, implemented | Optional MRV with forward checking for initial feasibility; original search retained. | 246 GCC and Windows checks; 10/10 Windows MRV scalability runs; implementation `854857f`. |
| M8, implemented | One-week make-up scheduling from a published CSV, with explicit confirmation and separate revised export. | 275 GCC and Windows self-checks; CLI acceptance checks and Windows interactive demonstration; implementation `5f70f81`. |
| M9–M10, planned | Add validated input forms, a weekly grid, and batch or room views. Call the service and reuse export. | Demonstrate a GUI-generated schedule with the same validation as the CLI. |

Keep teacher–course assignments fixed. Add any new hard constraint to both candidate checking and final validation, with a case that deliberately violates it.
