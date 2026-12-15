# M4.2 — Academic designation priority

## Requirement

The supervisor asked for a system usable in the department. Professors have highest preference priority, followed by associate professors, assistant professors and lecturers. Teachers of the same designation receive equal priority. Teacher-course assignments remain fixed. Preferences may be missed; actual missed or cancelled classes may later be rescheduled after consulting students.

## Representation

`TeacherDesignation` is a scoped C++ enum with four named values. Each `TeacherPreference` record carries a designation. Older records default to Lecturer (a compatibility choice, not a claim about actual faculty rank). The preference data may still be omitted entirely.

`PreferencePenalty::byDesignation` is an array of four long long values, initially zero, in highest-to-lowest priority order. Each session contributes its original day, time and day-off costs to both the existing cost categories and its teacher's rank total. No existing weights have changed. The sum of the four rank totals equals total().

## Comparison

`betterThan` compares rank penalties from left to right. At the first differing value the smaller one wins. If all four match, neither score is better. This is lexicographic comparison, like ordering words in a dictionary. It takes at most four comparisons, O(1), regardless of teacher count. Scoring adds a constant amount of rank bookkeeping per session; the existing validity and preference checks still determine the overall cost of scoring.

| Timetable | Professor | Associate | Assistant | Lecturer | Overall |
| --- | ---: | ---: | ---: | ---: | ---: |
| A | 0 | 5 | 10 | 15 | 30 |
| B | 5 | 0 | 0 | 0 | 5 |

A is better in the hierarchy because its professor penalty is lower. Ordinary total minimization would choose B. The total remains useful as a descriptive statistic.

If two professors both want the same non-shareable time and only one can get it, equal penalties for the alternatives produce a tie. No preference is given based on name, ID, age or seniority within a rank. Equal weighting does not guarantee equal individual satisfaction if workloads differ; a fairness policy beyond equal weights is not currently specified.

## Verification

The prior 105 automated checks were retained. Fifteen new checks cover all four rank totals, consistency with the original penalties, backward compatibility, equal-rank ties, strict priority between adjacent ranks, lower-rank tie breaking, invalid designation, hard unavailability, clashes and the service's unchanged first-valid behavior.

The GCC C++17 development build passed 120 checks. The built-in demo reports 34 overall, with rank penalties (34, 0, 0, 0); the course CSV demo reports zero preference penalty because it has no preference data. The impossible case still reports no valid timetable. Windows verification is required before committing this candidate.

## Limitations and next steps

This milestone implements hierarchical scoring, not hierarchy-aware search. M4.3 will use the comparator to select a better valid timetable, subject to a stated search limit; a bounded search cannot promise a global optimum unless it proves one. Hard constraints always take precedence. Real teacher designations and preferences will be loaded from structured inputs later. The demonstration's teachers and designations are fictional examples.

A later make-up feature should identify an actual cancelled or missed session, propose teacher/batch/room-compatible replacement times, and require confirmation. A soft preference violation alone does not create an additional session.

## Viva questions

- **Why not multiply preference penalties by 4, 3, 2, 1?** Many lower-rank violations could then outweigh a higher-rank violation. Lexicographic comparison implements strict hierarchy without arbitrary multipliers.
- **Can a professor be scheduled when unavailable?** No. Availability is a hard constraint independently validated before scoring.
- **What if two lecturers want the same slot?** Their penalties are equally weighted. The comparison cannot prefer one simply because of the teacher ID.
- **Does this feature already optimize the timetable?** No. It models, scores and compares complete timetables. The solver still returns its first valid assignment.
