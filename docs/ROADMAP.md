# TimeTableX roadmap

| Milestone | Scope | Evidence to collect |
| --- | --- | --- |
| M1–M3, implemented | Calendar and clashes, credit-based sessions and CSV, capacity and lab suitability. | Existing 74 checks and the nine-session sample demo. |
| Modular refactor, implemented | Separate core, application service, CSV, CLI, and tests. | Baseline output parity and reproducible builds. |
| M4.1, implemented | Weighted preferences for days, time ranges and days off. | 105 checks at the M4.1 checkpoint. |
| M4.2, implemented | Academic designation model, rank totals and lexicographic score comparison. | 120 checks passed in GCC and Windows; committed at `a705bc8` and documented at `5785783`. |
| M4.3, implemented | Hierarchy-aware timetable selection with branch-and-bound and an improvement attempt limit. | 135 checks passed in GCC and Windows; demo cost 34 to 8. Implementation `2997fc1`, documentation `5b290f8`. |
| M5, implemented | Advanced input and session integrity, infeasible inputs, safe export and regression cases. | 183 checks passed on GCC and Windows; implementation `857bfad`, documentation `a881c18`. |
| M6 | Four structured department CSV inputs, ID mapping, dynamic batch/teacher/room views and export. | 228 development tests; synthetic twelve-session dataset improves score 65 to 16. Windows verification pending. |
| M7, planned | Evaluate MRV and forward checking as separate algorithm changes. | Compare validity, attempts, elapsed time and rank costs. |
| M8, planned | Make-up class management for actual cancellations. | Suggest clash-free alternatives and require explicit confirmation. |
| M9–M10, planned | Add validated input forms, a weekly grid, and batch or room views. Call the service and reuse export. | Demonstrate a GUI-generated schedule with the same validation as the CLI. |

Keep teacher–course assignments fixed. Add any new hard constraint to both candidate checking and final validation, with a case that deliberately violates it.
