# M4.3 — Hierarchy-aware timetable optimization

## From feasibility to optimization

M4.1 measured dissatisfaction, and M4.2 defined a strict designation hierarchy. Neither changed which timetable was selected. M4.3 adds a separate optimization mode. Existing callers of SchedulingService::generate still receive the original first valid solution. SchedulingService::optimize returns the selected timetable and a report with the baseline cost, extra attempts, and termination status.

The department assigns teachers to courses. The algorithm changes only start slots and rooms, never teacher assignments. A preferred day or time can be missed; hard unavailability, clashes, capacity, lab suitability, and calendar rules cannot be violated. An actual class cancellation is a separate future make-up scheduling problem.

## The algorithm

1. Generate the first valid timetable by the existing recursive backtracking search. If that search exhausts every candidate, report infeasible.
2. Save that valid timetable as the incumbent. If its penalty is zero, it is already optimal because penalties are nonnegative.
3. For every session, calculate its preference penalty at each academically permissible start slot. Insert candidates in increasing lexicographic cost using a handwritten stable insertion loop. Rooms do not affect preference penalties.
4. The cheapest academic slot for each session provides an optimistic minimum. Build suffixMinimum: the sum of these minimum scores for all sessions from index i onward.
5. Search again. At every depth, add the partial timetable's cost to suffixMinimum[i]. If that bound cannot strictly improve the incumbent, prune the branch.
6. Use Scheduler::canPlace for hard constraints at every candidate. Assign, recurse, undo. A complete strictly better assignment replaces the incumbent.
7. Return the incumbent after proving no improvement possible or reaching the additional attempt limit. The service independently validates and rescoring checks the selected result.

A branch with a lower bound equal to the incumbent also cannot improve it. Keeping the incumbent on equal scores avoids changing schedules without an objective benefit.

## Why the lower bound is valid

A session's preference rank is fixed, and its penalties are additive. For each remaining session the best unconstrained academic slot cannot cost more than the slot selected by any feasible completion. Summing these lower bounds is valid even when rooms, availability, or clashes mean those minima cannot all be achieved together. Ignoring those restrictions makes the estimate optimistic, never an overestimate. Lexicographic ordering is preserved when adding the same vector. Therefore a bound that is equal to or worse than the incumbent cannot lead to a better complete assignment.

For four ranks, the score comparison takes at most four comparisons (constant time). Designation priority is strict: ordinary total minimization is not the objective.

## Worked demonstrations

Built-in data: Teacher A (Professor) prefers Monday/Wednesday 09:00–11:00. The first schedule costs 34: day cost 20, time cost 14, requested day off cost 0. The optimizer puts Theory on preferred mornings and the lab on Monday afternoon. The lab spans four nonpreferred half-hour units at 2 points each, so its penalty is 8. Every other session can score zero. This equals the unconstrained minimum and proves optimality for that example, not for real IIT-DU data.

| Measure | Baseline | Selected |
| --- | ---: | ---: |
| Professor penalty | 34 | 8 |
| Associate Professor penalty | 0 | 0 |
| Assistant Professor penalty | 0 | 0 |
| Lecturer penalty | 0 | 0 |
| Overall penalty | 34 | 8 |
| Violated hard constraints | 0 | 0 |

This is a 26-point reduction (~76.5%) on the demonstration only. The baseline makes 129 candidate checks; optimization makes 39 more. These are counts, not a claim that total execution time is reduced.

A separate conflict fixture has only two available times for a professor and a lecturer who share a batch. The first valid timetable gives the lecturer the preferred time and scores (5, 0, 0, 0). The optimum gives the professor the preferred time and scores (0, 0, 0, 20). Overall cost rises, but the hierarchy improves. An independent exhaustive enumeration checks this small fixture.

## Search bounds and complexity

The optional improvement-attempt limit counts calls to candidate placement checking after baseline feasibility and preprocessing. It defaults to 100,000; zero allows retaining a baseline without further candidate checks. It is not a wall-clock deadline and does not bound first-valid search. The status is Optimal (proof by bounds or exhaustion), AttemptLimit (valid incumbent, optimum unproven), or Infeasible (baseline exhausted). A score of zero needs no improvement search.

For N sessions, R rooms and S weekly start slots, the worst-case search tree is exponential in N, with up to (S*R)^N leaf assignments. Each placement checks up to N existing assignments and the occupied units. Stable insertion sorting needs O(N*S^2) comparisons in the worst case, and score tables occupy O(N*S) space. Backtracking uses O(N) recursion/storage beyond these tables and the actual problem data. Pruning can dramatically reduce visited nodes but does not alter worst-case exponential complexity. Future MRV and forward checking will address search efficiency; scaling and runtime must be evaluated on full departmental datasets.

## Tests and usage

The development GCC C++17 build passed all 135 checks, retaining the previous 120 and adding 15. The new checks cover objective improvement, strict designation priority including higher aggregate cost, comparison with an exhaustive oracle, optimum proof, zero and one-attempt limits, no-preference zero cost, equal-rank ties, hard unavailability, infeasibility, invalid configuration, and independently validated results.

On Windows, compile using scripts/build.ps1, run build/timetablex.exe --test, then --demo, --optimize, and --optimize 0. The optimized result is exported to timetable.csv; each successful demo replaces that export. To keep multiple results, copy the exported CSV between runs. Windows verification is required before committing.

## Viva questions

- **Which algorithms are used?** Constraint satisfaction with recursive backtracking for feasibility; lexicographic branch-and-bound for optimization. Stable insertion orders candidate slots by preference cost.
- **What does the incumbent mean?** The best valid complete timetable found so far, starting with the first valid solution.
- **Why is pruning safe?** A lower bound is optimistic; if it cannot beat the incumbent, no solution in that branch can improve it.
- **Why can 20 be better than 5?** The objective compares the rank totals from Professor downward, not the aggregate.
- **What happens when the limit is reached?** Return the valid incumbent and report that optimality is unproven.
- **Does a professor override a hard clash?** Never. Priority applies only to soft preferences on valid solutions.
- **Does equal designation guarantee equal satisfaction?** No. It guarantees equal weights, not equal outcomes or a fairness policy beyond the sum of penalties.
