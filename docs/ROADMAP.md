# TimeTableX roadmap

| Milestone | Scope | Evidence to collect |
| --- | --- | --- |
| M1–M3, implemented | Calendar and clashes, credit-based sessions and CSV, capacity and lab suitability. | Existing 74 checks and the nine-session sample demo. |
| Modular refactor, implemented | Separate core, application service, CSV, CLI, and tests. | Baseline output parity and reproducible builds. |
| M4.1, implemented | Weighted preferences for days, time ranges and days off. | 105 checks at the M4.1 checkpoint. |
| M4.2, implemented | Academic designation model, rank totals and lexicographic score comparison. | 120 checks passed in GCC and Windows; committed at `a705bc8` and documented at `5785783`. |
| M4.3 | Hierarchy-aware timetable selection with branch-and-bound and an improvement attempt limit. | 135 development checks; demo cost 34 to 8, proven optimum. Windows verification before commit. |
| M5, planned | Advanced validation, infeasible inputs and regression cases. | Independent validator and negative tests. |
| M6, planned | Teacher, group and room inputs, including hard availability and soft preferences. | Load department datasets without editing resource arrays. |
| M7, planned | Evaluate MRV and forward checking as separate algorithm changes. | Compare validity, attempts, elapsed time and rank costs. |
| M8, planned | Make-up class management for actual cancellations. | Suggest clash-free alternatives and require explicit confirmation. |
| M9–M10, planned | Add validated input forms, a weekly grid, and batch or room views. Call the service and reuse export. | Demonstrate a GUI-generated schedule with the same validation as the CLI. |

Keep teacher–course assignments fixed. Add any new hard constraint to both candidate checking and final validation, with a case that deliberately violates it.
