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
| M9.1, completed | Qt 6, CMake and Ninja environment setup. | Independent Qt smoke test and 275 Windows regression checks passed. |
| M9.2, implemented | Desktop window, dashboard, nine navigation pages and optional Qt build target. | 11 manual GUI checks and 275 regression tests passed; implementation `6798420`. |
| M9.3, implemented | Validated GUI department import, shared data state, dynamic counters and read-only resource tables. | Windows GUI acceptance passed; 275 regression tests passed; implementation `66e5dd6`. |
| M9.3A.1, implemented | Quarter-credit representation and backward-compatible CSV schemas. | 289 GCC and Windows tests passed; GUI verified; implementation `87c42a8`. |
| M9.3A.2, out of scope | Retain the existing academic calendar and 30-minute scheduling units. | Fixed academic periods are sufficient for the current SPL-1 scope. |
| M9.3A.3-M9.3A.6, scope revised | Retain one assigned instructor per session and independent batches. Use an adapted real-world dataset for final evaluation. | Co-teaching and overlapping batch subdivisions are outside the current project scope. |
| M9.4, implemented | Scheduling service integration, background execution and validated timetable preview. | 289 regression tests passed; 12 sessions scheduled with zero hard violations and optimal preference penalty 16. Implementation: 02213c8. |
| M9.5, implemented | Weekly timetable visualization, resource filters and duration-based class blocks. | 289 regression tests passed; weekly GUI verified. Implementation: 4a8b148. |
| M9.6, implemented | Make-up scheduling GUI with preference-ranked alternatives and explicit confirmation. | 289 regression tests passed; validated replacement verified on Windows. Implementation: 856a3a3. |
| M9.7, planned | PDF generation and export. | Readable exported timetable documents. |
| M9.8, planned | GUI integration and regression. | End-to-end acceptance and regression testing. |
| M10, planned | Final evaluation and documentation. | Reproducible release and presentation demonstration. |

Keep teacher–course assignments fixed. Add any new hard constraint to both candidate checking and final validation, with a case that deliberately violates it.
