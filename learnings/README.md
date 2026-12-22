# TimeTableX — Learning Notes

This directory records the design decisions, implementation logic, tests, and viva explanations for the TimeTableX SPL-1 project.

## Reading order

Notes 1–3 below are historical checkpoint records. They show the source paths and credit rules from those milestones. Use note 4 for the current structure and build.

1. [M2 Step 1 — Credit-Based Session Generation](02-credit-based-session-generation.md)
2. [M2 Step 2 — Structured Course Input](03-csv-course-input.md)
3. [M3 — Room Management](04-room-management.md)
4. [Modular Architecture](05-modular-architecture.md)

## Workflow

For each feature: define expected behavior, implement in C++17, compile, run automated tests and the demonstration, review source changes, then commit and push. Test results are recorded as checkpoints, not assumed to remain true after future edits.

## Project scope reminder

The department fixes teacher-course assignments. Theory runs within 09:00–13:00; 13:00–14:00 is a mandatory break; the current lab rule requires 14:00–17:00 sessions. The credit policy currently uses *illustrative, configurable values*, not a verified IIT-DU regulation.

## Teacher preferences

[06 — Teacher preference scoring](06-teacher-preference-scoring.md) explains the M4 Step 1 model, weighted costs, and the difference between feasibility and preference-aware selection.

[07 — Academic designation priority](07-designation-priority.md) covers rank penalties, lexicographic comparison, equal-priority ties, and planned integration with the solver.

[08 — Hierarchy-aware optimization](08-hierarchy-aware-optimization.md) explains the branch-and-bound algorithm, proof of the lower bound, attempt limits, worked examples and viva questions.

[09 — Advanced validation and testing](09-advanced-validation.md) explains malformed vs infeasible inputs, course-session integrity, safe export and regression testing.

[10 — Department data management](10-department-data-management.md) explains the four CSV formats, ID mapping, loading pipeline, timetable views, tests and viva questions.

[11 — MRV and forward checking](11-mrv-forward-checking.md) explains dynamic domains, reversible pruning, benchmarks and viva questions.

[12 — Make-up scheduling](12-makeup-scheduling.md) explains published timetable import, single-occurrence replacement, confirmation and limitations.

[13 - Qt GUI foundation](13-qt-gui-foundation.md) explains the desktop architecture, Qt Widgets, event-driven navigation and build integration.

[14 - GUI department management](14-gui-department-management.md) explains validated import, shared application state and resource tables.

[15 - Quarter-credit support](15-quarter-credit-support.md) explains exact credit representation, CSV compatibility and contact-hour validation.

[16 - GUI scheduling integration](16-gui-scheduling-integration.md) explains service integration, worker threads and validated timetable publication.

[17 - Weekly timetable](17-weekly-timetable.md) explains duration-based visualization and resource filtering.

[18 - Make-up scheduling GUI](18-makeup-gui.md) explains replacement suggestions, confirmation and schedule consistency.
