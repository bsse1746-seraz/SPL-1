# M7 — MRV and forward checking

## Purpose

The timetable is a constraint satisfaction problem (CSP). Each weekly session is a variable and each legal (start slot, room) pair is a value. A domain is the set of currently possible values. After M6, the original recursive solver uses input order; this can spend a long time assigning flexible sessions before discovering a highly restricted session cannot fit.

M7 adds an optional feasibility strategy. It does not change credits, fixed teacher assignments, hard constraints, preference weights or the designation hierarchy. Its first valid schedule can differ from the original schedule. The existing M4.3 optimizer starts from whichever first feasible schedule is generated.

## Minimum Remaining Values (MRV)

Select the unassigned session with the smallest number of active values. Equal domain sizes choose the original session index, not academic designation. Designation controls the soft objective in the optimizer, not the MRV variable ordering.

For example, if A has six legal placements, B has one, and C has three, schedule B first. If B occupies A's candidate X, remove X from A's domain. If all of C's candidates disappear after a choice, that branch cannot produce a valid timetable.

## Forward checking

1. Build initial domains. Each value must independently satisfy the calendar, duration, room capacity/type and teacher availability.
2. Choose an unassigned session with MRV.
3. Assign one active placement.
4. For every other unassigned session, deactivate any value with an overlapping interval sharing a teacher, group or room.
5. If any unassigned domain is empty, undo immediately. Otherwise recurse.
6. On failure, restore only the values removed since this choice and try the next active placement.

This is not arc consistency: it only propagates constraints from newly assigned sessions to unassigned sessions. It may miss a conflict between two future sessions until deeper in the search. It is safe to remove a value that conflicts with an assigned value, since no valid completion can contain both. On undo, the trail restores the exact pre-choice domains, preserving all other earlier restrictions. All valid completions therefore remain reachable.

## C++ design

- `Scheduler.hpp`: SearchMode and SearchStatistics; default InputOrder keeps the existing API behavior.
- `Scheduler.cpp`: compatible is the shared pairwise overlap predicate. DomainSearch contains vectors of placements, active flags, active counts and a trail of (session index, candidate index) pairs.
- `generateMRV`: constructs legal domains while every session is still unassigned.
- `searchMRV`: recursive MRV selection, forward checks, trail checkpoints and restoration.
- `SchedulingService`: selects the mode, independently validates, scores and returns placements and metrics.
- `Console.cpp`: optional heuristic commands and feasibility benchmark.
- `SearchTests.cpp`: regression tests including exhaustive small fixtures.

Placements remain indexed by original session index, so dynamic search order does not alter teacher/course assignments or the output mapping.

## Complexity and limitations

For N sessions and up to D initial slot/room pairs per session (D <= 80 times the number of rooms), domain storage is O(ND). Initialization makes at most ND candidate checks; a check also examines availability and may scan earlier session entries. MRV scans N session indices per recursion; forward checking scans up to ND candidate entries per tried assignment. The trail uses O(ND) entries along a branch because a value can be removed only once before restoration. Recursion depth is at most N. Worst-case search remains exponential, with up to D choices at each depth. Heuristics can reduce search but do not guarantee speedup. The unbounded initial feasibility search may still be slow on large or difficult inputs.

## Benchmark and evaluation

Use `--benchmark data/department`. Both strategies receive the same data, generate a first feasible timetable, independently validate and score it. No branch-and-bound search or CSV export is measured. Runtime is averaged over five calls per strategy and includes service validation and scoring.

| Fixture | Input-order backtracks | MRV backtracks | Input-order checks | MRV checks |
| --- | ---: | ---: | ---: | ---: |
| Built-in demo (9 sessions) | 0 | 0 | 129 | 3432 |
| Constrained synthetic fixture (6 sessions) | 390 | 0 | 31252 | 566 |
| Synthetic department (12 sessions) | 0 | 0 | 281 | 8901 |

The constrained fixture has flexible sessions listed before three sessions with only one legal time each. It intentionally exposes the original ordering weakness. Report it as a controlled stress test, not typical real departmental performance.

The check counts describe different work: input order counts calls to canPlace, whereas MRV counts initial domain checks plus pairwise forward checks. Neither is a count of identical CPU operations. Placements tried and backtracks have the same meaning in both modes. The benchmark prints initial/forward checks, pruned values and empty domains for transparency.

The built-in and department examples have zero baseline backtracks, so MRV adds overhead there. The real benefit appears when early choices would force extensive backtracking. The benchmark does not establish how much of the gain comes from MRV versus forward checking separately.

`--department-mrv data/department` uses heuristic initial feasibility, then the existing hierarchy-aware optimizer. For the synthetic input, initial penalty 61 improves to 16 (designation totals from 34,14,13,0 to 8,0,8,0), proven optimal by the existing lower bound. This is distinct from the feasibility benchmark. The original department command reaches the same optimum from penalty 65.

## Testing

The 228 M6 checks remain. Eighteen named M7 checks cover valid schedules, constrained ordering, bookkeeping metrics, recovery from a failed branch, room/teacher/group clashes, partial overlaps, infeasibility, malformed inputs, bounded and unbounded-by-heuristic optimization behavior, and repeated runs. One automated check compares both solvers with exhaustive enumeration (using the independent validator) for 343 small availability configurations. The 246 checks passed in GCC and on Windows on 20 December 2026. The implementation was pushed at `854857f`.

## Viva questions

**What is MRV?** An ordering heuristic: choose the unassigned variable with the fewest currently legal values, so restrictive decisions are handled early.

**What is forward checking?** After assigning a variable, discard incompatible candidates of unassigned variables and stop a branch if any domain becomes empty.

**Why restore values?** The removals only apply under the current assignment. Removing them permanently would lose possible valid solutions.

**Does MRV optimize teachers' priorities?** No. It helps find a valid starting point; the separate branch-and-bound search compares penalty vectors in designation order.

**Does it always make the solver faster?** No. The domain setup and updates may cost more on easy cases. Benchmark both modes on identical inputs.

**Why validate again?** Search implementation errors must not silently produce invalid timetables. The independent validator checks the selected result.

## Windows measurement and scalability comparison

The student's Windows session on 20 December 2026 reported the following five-run mean feasibility timings.

| Fixture | Input-order (ms) | MRV + forward checking (ms) | Backtracks (input-order → MRV) |
|---|---:|---:|---:|
| Built-in demo | 0.063 | 0.329 | 0 → 0 |
| Constrained synthetic | 2.040 | 0.105 | 390 → 0 |
| Department demo | 0.157 | 1.134 | 0 → 0 |

The constrained example is about 19.4 times faster in this measurement. The other two examples are slower. Counts and timing must be interpreted together; MRV forward checks are not identical operations to candidate checks in input-order search.

Use the existing M6.1 runner to repeat the department scalability cases:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\test_scalability.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\test_scalability.ps1 -UseMrv
```

| Students | Sessions | Input-order first penalty | MRV first penalty | Selected penalty (both) | M6 optimized CLI ms | M7 optimized CLI ms |
|---:|---:|---:|---:|---:|---:|---:|
| 60 | 18 | 104 | 92 | 16 | 36.39 | 43.84 |
| 120 | 36 | 196 | 209 | 32 | 33.40 | 89.33 |
| 240 | 72 | 392 | 418 | 68 | 78.72 | 111.89 |
| 480 | 144 | 784 | 836 | 152 | 159.53 | 254.02 |

These are individual whole-process observations, including loading, validation, optimization, formatting and export, from the M6.1 and M7 Windows sessions on different dates. They are not controlled averaged solver timings. Each positive run contained zero hard violations and zero initial backtracks. All eight feasible runs and both undersized-lab rejection runs passed under MRV. The 100000 improvement-check budget was reached for both larger configurations, so optimality is unproven. First penalties can differ because the initial search order changes; total score alone does not define hierarchy optimality.

The original algorithm remains the default, with MRV as an explicitly selected alternative. Further real-data testing and tighter-resource experiments are needed before choosing a production strategy. See [M6.1 baseline evidence](../docs/M6_1_SCALABILITY.md).
