# M6.1 — Multi-department scalability evidence

Baseline: pushed M6 checkpoint `df46cfc`. The datasets and corrected test runner were verified on Windows on 16 December 2026 and pushed in commit `4b75c9d`. No scheduling source changes are needed for these experiments. The same four-table CSV loader is used for a pooled university dataset, with globally unique IDs. A group represents one cohort; a department entity, room ownership, and section splitting are not implemented.

All 228 existing automated self-checks passed under GCC 14.2.0, C++17 with -Wall -Wextra -Wpedantic (no optimization flag). Each valid experiment completed 18, 36, 72 or 144 sessions, with zero hard violations reported by the independent validator and matching exported row counts. Both undersized-lab fixtures failed with exhausted search, nonzero exit and no export. A 15-second external timeout protected the initial experiments; the 4-department negative case was checked with a 30-second timeout. Timeouts are not evidence of infeasibility.

## M6 baseline (before MRV)

| Departments | First-feasible candidate checks | Backtracks | First penalty | 100000-budget selected penalty | Improvement checks | Optimal? | Whole CLI time (ms) |
|---:|---:|---:|---:|---:|---:|---|---:|
| 1 | 1607 | 0 | 104 | 16 | 221 | Yes | 9.23 |
| 2 | 3239 | 0 | 196 | 32 | 6874 | Yes | 16.08 |
| 4 | 10793 | 0 | 392 | 68 | 100000 | Not proven | 64.68 |
| 8 | 38846 | 0 | 784 | 152 | 100000 | Not proven | 114.75 |


Times are single observed whole-process measurements on the GCC development environment, including file loading, validation, scoring, CLI formatting and export. They are not machine-independent solver benchmarks. The first-feasible runs use an improvement budget of zero; the optimization runs use 100,000. The actual objective compares rank penalty vectors lexicographically; total penalty is descriptive, not the objective by itself.

## Windows verification (16 December 2026)

The corrected PowerShell runner completed all ten cases successfully on the student's Windows computer. The earlier runner produced blank exit codes due to its process-handling approach; the corrected runner captures the native process exit code, drains both output streams and retains the original validation and timeout checks.

| Departments | Students | Sessions | Budget 0 runtime (ms) | Budget 100000 runtime (ms) | First penalty | Selected penalty |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | 60 | 18 | 60.83 | 36.39 | 104 | 16 |
| 2 | 120 | 36 | 71.77 | 33.40 | 196 | 32 |
| 4 | 240 | 72 | 34.21 | 78.72 | 392 | 68 |
| 8 | 480 | 144 | 57.89 | 159.53 | 784 | 152 |

All eight feasible runs returned exit code 0, reported zero hard-constraint violations and exported the expected number of sessions. All positive cases had zero initial feasibility backtracks and matched GCC candidate counts and preference scores. The 60-student and 240-student undersized-lab cases returned exit code 1 with exhausted-search messages and no export, in 39.01 ms and 76.72 ms respectively. The 240- and 480-student optimization runs reached the attempt limit, so their retained solutions are not proven optimal.

The Windows times are single whole-process observations, not averaged benchmarks or evidence of linear scaling. The four-department configuration demonstrates a valid schedule for its synthetic resource inventory; it is not a verification of a real departmental deployment.

## Repeat on Windows

Build from your verified M6 branch. From the root:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
.\build\timetablex.exe --test
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\test_scalability.ps1
```

The script records ten runs (four positive inputs at two budgets and two negatives at zero budget). Each run uses an isolated working folder inside ignored build/scalability, with its own export and stdout/stderr. It checks expected validity, exit status and row count. A timeout is reported separately and the script fails. The corrected runner passed the student’s Windows verification described above. For M7 after installation, add `-UseMrv` to the script invocation; keep the exact same datasets and attempt budgets.

## Interpretation and viva

The 240-student case uses four group records in the inventory and 72 session variables in the CSP. Individual students are not separate variables. Room capacity is affected by group size; search complexity is driven by the number of sessions, domains and resource conflicts. The valid fixtures intentionally supply enough rooms and have no initial backtracking; difficult cases may still require exponential search. The improvement budget does not bound initial search. A successful synthetic experiment establishes capability for that configuration, not a universal guarantee or verified real department deployment.

Q: Can the system handle four departments sharing a teacher?
A: Yes for the tested configuration, provided each actual shared teacher uses one ID in the common dataset. The hard predicate rejects their simultaneous classes independently of group identity.

Q: What if a lab has 40 seats for a 60-student cohort?
A: It is not eligible. The tested negative fixtures have no eligible lab and are rejected. Splitting into lab sections is a future feature, not automatic.

Q: Why continue M7 when M6 succeeded?
A: The baseline had zero backtracks on these particular positive datasets. MRV and forward checking can help on other highly constrained inputs, and a fair comparison must also disclose their overhead. The same CSV inputs can be reused with M7, supplemented by its constrained-order benchmark.

Q: Does an attempt-limited result prove optimal?
A: No. The best valid timetable found is retained; only a proven lower bound or exhaustive improvement search establishes optimality.


## Future IIT-specific dataset

The student reports that his department has 16 faculty members: seven professors, six associate professors, one assistant professor and two lecturers. These counts are not used in the synthetic fixtures. The existing designation hierarchy can represent all four ranks. A realistic deployment still needs the actual course assignments, batch sizes, room and lab capacities, availability and preferences.
