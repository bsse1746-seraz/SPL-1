# M4 Step 1 — Teacher preference scoring

## Hard and soft rules

A hard rule determines validity. Teacher unavailability, resource clashes, room capacity, and lab suitability are hard rules. A soft preference adds a cost to an otherwise valid timetable. The department continues to assign teachers to courses.

## Representation

`TeacherPreference` stores preferred weekdays, recurring daily time ranges, and requested days off. Sunday is day zero. A time range `{0, 4}` covers 09:00–11:00 in 30-minute units. Its end is exclusive. Empty preferred lists accept all days or times. An empty `Problem::preferences` keeps existing callers valid. When records are supplied, there must be one per teacher.

`PenaltyWeights` defaults to 5 per session on a nonpreferred day, 2 per occupied nonpreferred half-hour, and 15 per session on a requested day off. The three values are configurable in problem data. Zero disables a category. Negative values are rejected.

## Worked example

Teacher A prefers Sunday 09:00–09:30 and requests Thursday off. A one-hour class on Thursday 09:00–10:00 is valid when all hard rules pass. Its score is 5 for the weekday, 2 for the half-hour outside the preferred range, and 15 for the day-off request. The total is 22. A day can incur both day-related penalties because the two preferences express separate costs.

The scorer checks all occupied units. It accepts a unit if any preferred range contains it. Duplicate and overlapping ranges do not multiply costs. Multiple time ranges are recurring daily ranges, with the preferred-day rule scored separately. Day-specific time ranges are outside this step.

## Application flow

`SchedulingService` checks preference configuration, generates the first valid timetable, independently validates it, then computes the score. `PreferencePenalty` stores three cost components and calculates their total. The CLI displays these costs. The CSV demo has no preference file input yet and therefore scores zero.

Scoring measures the returned timetable. Optimization will compare valid alternatives and select a better score. The current solver's placement order is unchanged.

## Verification

The original 74 checks remain in `SelfTests.cpp`. Another 31 checks in `PreferenceTests.cpp` cover empty and partial preference data, full and partial time satisfaction, multiple ranges, lab duration, accumulated costs, custom and zero weights, malformed ranges and weekdays, negative weights, hard unavailability, and the public scheduling service.

The C++17 GCC build in the development environment passed all 105 checks. Windows verification is pending. The existing PowerShell build script and CMake source lists include the new scorer and tests. Those two build entry points require separate local verification.

## Viva practice

- Why is Thursday off a soft rule? A timetable may use Thursday at a cost. To forbid teaching on Thursday, mark the occupied slots unavailable.
- Why count time in half-hours? The existing calendar uses a 30-minute grid. The score can therefore charge only the part of a session outside preferred ranges.
- Why use `long long` for costs? Several session costs can accumulate beyond the range of a small integer total.
- How does this affect search complexity? Scoring adds work after a solution is found. It does not change the current backtracking branching order.
- What is the scoring cost? With N sessions, at most D occupied units per session, R preferred ranges, and K preferred or day-off entries per teacher, the scoring loop costs O(N × (K + D × R)). The independent validator also performs its existing pairwise O(N²) check.
- How do I configure a real preference? Set the matching teacher's record and weights in `Problem`. A file loader is the next feature.
