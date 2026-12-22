# TimeTableX

**Automated University Timetable Generator and Optimizer**

Mohammad Seraz Alam Raihan · BSSE1746 · Software Project Lab I (SPL-1)

Institute of Information Technology, University of Dhaka · C++17

TimeTableX helps a department coordinator turn course requirements into a weekly timetable. The department assigns each teacher in advance. The scheduler finds a time and room for every required session while enforcing the academic calendar and preventing resource conflicts.

The modular implementation builds on M1–M3. At the start of the refactor, both `main` and `feature/lab-scheduling` pointed to the same working checkpoint, [`8b929d8`](https://github.com/bsse1746-seraz/SPL-1/commit/8b929d8).

## What works

| Area | Current behavior |
| --- | --- |
| Calendar | Sunday–Thursday in 30-minute units. Theory runs within 09:00–13:00, break is 13:00–14:00, and labs run within 14:00–17:00. |
| Courses and credits | Fixed teacher and batch IDs, integer quarter-credits with backward-compatible half-credit CSV input, and approved session lengths from built-in data or the course CSV. |
| Availability | Checks every occupied half-hour. The built-in demo blocks Teacher A on Sunday 09:00–09:30. The CSV demo starts with unrestricted availability. |
| Conflicts and rooms | Checks overlapping teachers, batches, and rooms. A room must have enough seats. Labs require a computer lab. |
| Scheduling | Handwritten recursive backtracking, with optional MRV and forward checking for feasibility. Branch-and-bound improves the designation hierarchy score. |
| Validation and output | A separate validator checks problem integrity and completed assignments, including exact required session matching. The CLI shows the full timetable and both batch views and writes `timetable.csv`. |
| Teacher preferences | Preferred days and recurring time ranges, requested days off, configurable weights, and a penalty breakdown by type and academic designation for the first valid schedule. |
| Department inputs | Four CSV tables with named IDs, teacher preferences and blocked times; full, batch, teacher and room views. |
| Tests | 289 self-checks cover M1–M9.3A.1 (GCC and Windows verified), including departmental input, credit integrity, preference optimization and safe export. |

The demonstration policy uses 60 minutes per theory credit and 120 minutes per lab credit. The sample inventory has three teachers, two batches, and two rooms. Example data and contact-hour conversions are project fixtures.

## How scheduling works

Each required session is a CSP variable. Its candidate values are pairs of weekly start slot and room. Calendar windows, availability, capacity, lab suitability, and resource conflicts restrict which pairs can be chosen together. The scheduler tries pairs in order, recurses to the next session, and undoes the current choice if deeper search runs out of options.

```mermaid
flowchart TD
    A["Course data and resources"] --> B["Session generation"]
    B --> C["Scheduling service"]
    C --> D["Recursive search"]
    D -->|Complete| E["Independent validator"]
    D -->|Exhausted| F["No timetable"]
    E -->|Valid| G["Console views and CSV"]
```

See [architecture](docs/ARCHITECTURE.md) for module boundaries and the GUI integration path.

## Build on Windows

Open PowerShell at the repository root. With GCC/MinGW `g++` on your PATH, run these commands.

```powershell
g++ --version
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
.\build\timetablex.exe --test
.\build\timetablex.exe --demo-file data/courses.csv
```

The script compiles as C++17 and writes `build/timetablex.exe`. The execution-policy setting applies to this PowerShell process. Double-clicking `scripts/run_windows.bat` builds and opens the interactive menu.

With CMake 3.16+ and a C++17 compiler configured, use the following commands.

```powershell
cmake -S . -B build/cmake
cmake --build build/cmake --config Release
Push-Location build/cmake
ctest -C Release --output-on-failure
Pop-Location
```

CMake creates the `timetablex_core` library and `timetablex` executable. If MinGW is your only Windows toolchain and `mingw32-make` is on PATH, use `cmake -S . -B build/mingw -G "MinGW Makefiles"` and use `build/mingw` in the subsequent commands.

## Run the demos

```powershell
.\build\timetablex.exe
.\build\timetablex.exe --demo
.\build\timetablex.exe --optimize
.\build\timetablex.exe --optimize 0
.\build\timetablex.exe --demo-file data/courses.csv
.\build\timetablex.exe --impossible
.\build\timetablex.exe --test
```

The sample CSV produces **nine sessions**, reports **zero hard-constraint violations**, and assigns `C++ Lab` to Room-101 on Sunday 14:00–16:00. A successful run writes `timetable.csv` in the current working directory. An impossible run reports exhausted search and leaves any existing export intact. The test command ends with `289 tests passed.`

### Course CSV

The [sample file](data/courses.csv) uses the header and row format below.

```csv
course,teacher_id,batch_id,theory_half_credits,lab_half_credits,theory_pattern_minutes,lab_pattern_minutes
C++,0,0,4,2,60;60,120
Math,1,0,3,0,90,
```

Teacher IDs are 0–2 for Teachers A–C. Batch IDs 0 and 1 are BSSE-17 and BSSE-18. Four half-credits mean 2.0 credits. Separate durations within a component with semicolons. Leave the pattern field empty for a component with zero credit. The parser expects the exact header and unquoted fields.

## Repository layout

| Path | Role |
| --- | --- |
| `include/timetablex/` | Public headers for models, scheduling, the application service, demo data, and CSV I/O. |
| `src/` | Entry point and module implementations. |
| `tests/` | Self-checks available through `--test` and CTest. |
| `data/` | Legacy course-only example and synthetic department dataset. |
| `scripts/`, `.github/workflows/` | Windows build and menu launcher, plus CI configuration. |
| `docs/`, `learnings/` | Architecture, demo, verification, and milestone notes. |

The [refactor notes](docs/REFACTOR_NOTES.md) list the complete tree. The proposal documents and root `code.c` are historical course material. The original monolithic source remains available through the checkpoint in Git history.

## Scope and roadmap

The current search is intended for small demonstration datasets. The baseline mode chooses the first feasible solution in input order; optimization mode also considers alternative placements. Classes can cluster early in the week, and repeated sessions can occur on the same day. The legacy course-only mode uses demo resources. Department mode loads its own resource inventories, availability and preferences.

M4.1 models teacher preferences and scores the first valid timetable. M4.2 adds designation-based scoring and lexicographic score comparison. M4.3 implements hierarchy-aware timetable selection. M5 strengthens input and timetable validation. M6 introduces department data files and dynamic views. M6.1 validates synthetic datasets up to 480 students. M7 adds optional MRV and forward checking with reproducible feasibility benchmarks. M8 adds one-week make-up scheduling from a published CSV. M9.1 and M9.2 establish the Qt 6 desktop application foundation. M9.3 adds validated department import and resource tables. Real-world compatibility, GUI scheduling integration, PDF export and broader evaluation remain next steps. A future GUI can prepare a `Problem`, call `SchedulingService::generate` or `SchedulingService::optimize`, and display its result. See the [roadmap](docs/ROADMAP.md), [midterm demo and viva guide](docs/MIDTERM_DEMO.md), and [learning notes](learnings/README.md).

## Teacher preference scoring

The built-in `--demo` supplies Teacher A with preferred days Monday and Wednesday, a recurring 09:00–11:00 time range, and a request for Thursday off. The CSV course demo supplies no preferences and scores zero. Department mode accepts preference and availability data from files.

`Problem::preferences` is either empty or contains one record per teacher. Empty day and time lists mean unrestricted preferences. A time range uses half-hour units relative to 09:00 and excludes its end. A session may cross adjacent preferred ranges. Overlapping ranges count each occupied unit once. A requested day off is charged per session.

The default weighted score is `5 × nonpreferred-day sessions + 2 × nonpreferred half-hours + 15 × sessions on requested days off`. All three weights can be set in `Problem::penaltyWeights`. Zero disables a category. Negative weights and malformed preference records raise an error.

`SchedulingService::generate` returns the independently validated placements together with `ScheduleResult::preferencePenalty`. Its three components, `total()`, and four `byDesignation` scores expose the scoring result for CLI and future GUI callers. The baseline service stops at the first valid timetable; the separate optimization service compares alternatives.

See [preference scoring notes](learnings/06-teacher-preference-scoring.md) for a worked example and the [seven-day plan](docs/SEVEN_DAY_PLAN.md) for the proposed development sequence.

### Academic designation priority (M4.2)

The department's requested priority order is Professor, Associate Professor, Assistant Professor, then Lecturer. `TeacherPreference::designation` represents this rank; older preference records default to Lecturer so they retain equal priority. Demonstration names and designations are illustrative, not actual faculty data.

Each session's existing weighted penalty is also accumulated into its teacher's designation total. All teachers within a designation have the same weights. The four totals sum to the original overall penalty.

`PreferencePenalty::betterThan` compares the four totals in priority order, returning true only at the first differing rank with a lower penalty. It never breaks a tie using teacher name or ID. The M4.3 optimizer calls this comparator to select timetables. Hard constraints always take precedence. An unsatisfied preference does not cancel a scheduled class. A later make-up feature will propose free slots for genuinely cancelled or missed classes, subject to room suitability and student confirmation.

See [M4.2 learning notes](learnings/07-designation-priority.md).

### Hierarchy-aware optimization (M4.3)

Use `--optimize [attempt-limit]` with the built-in example or call `SchedulingService::optimize(problem, limit)`. The original `--demo`, course CSV mode and first-valid API remain available for comparison. The optional limit defaults to 100,000 additional slot/room checks; it does not limit the initial feasibility search or candidate-score preprocessing. Zero skips improvement attempts if improvement remains possible.

The optimizer first saves the baseline timetable. It precomputes the preference cost of each academic slot, orders candidates using handwritten stable insertion, and uses a suffix sum of the cheapest remaining session scores as a lower bound. Recursive branch-and-bound checks candidates with the existing hard constraints and only retains strictly better complete timetables. The service independently validates and scores the selected result.

The built-in demo improves the overall penalty from 34 to 8 in 39 additional candidate checks, with professor penalty 34 to 8 and all other ranks zero. The 8 is unavoidable because Teacher A's two-hour lab cannot fit the morning time preference. The result reaches the lower bound and is proven optimal for this fixture. Zero hard-constraint violations remain. A different fixture can increase the raw total while improving the designation hierarchy, which is the actual objective.

The report distinguishes proven optimality from a bounded best-found result. If the improvement limit is reached, it returns its best valid incumbent rather than claiming infeasibility or guaranteed optimality. Worst-case search is exponential; large departmental data and initial feasibility search are not yet performance-bounded. Equal-rank ties retain the first feasible incumbent, not a separate seniority or fairness rule.

See [M4.3 learning notes](learnings/08-hierarchy-aware-optimization.md).

### Advanced validation (M5)

`validateProblem` checks prepared input before the application service searches: nonempty sessions and inventories, one 80-unit availability row per teacher, valid names, positive group sizes and room capacities, valid room types, valid session references and academic durations. When course requirements are present, it regenerates the expected sessions and matches them one-to-one against the supplied sessions (including teacher, group, duration and theory/lab type), independent of their order. This prevents a missing, duplicate or modified session from silently changing the agreed course-credit requirements. Direct session-only callers are still supported.

Malformed input raises `std::invalid_argument` at the scheduling service boundary; a well-formed but impossible problem returns `found=false` after feasibility search. The legacy boolean scheduler and final hard validator return false for malformed hard input. Soft preferences remain separate; contradictory soft choices can increase the score without invalidating a timetable.

CSV export verifies the complete timetable before opening the output file, preserving existing exports if validation fails. Valid exports still replace the destination, and this is not an atomic-write guarantee for disk failures. The course parser rejects numeric overflow and stream errors.

See [M5 learning notes](learnings/09-advanced-validation.md). M6 maps external identifiers to the existing numeric resource indices.

### Department data (M6)

From the repository root:

```powershell
.\build\timetablex.exe --department data/department
```

The included **synthetic** department example has four teachers (one per designation), three rooms, three batches, six course requirements and twelve generated sessions. It is not an official IIT-DU dataset. Copy the whole dataset directory to create your own; edit the four CSV tables without changing any C++ source. The directory path may contain spaces (quote it in PowerShell). Optionally specify the improvement attempt budget after the directory, e.g. `--department data/department 0` for baseline only.

| File | Contents |
| --- | --- |
| teachers.csv | Teacher ID, name, designation, preferred weekdays and times, requested days off, hard blocked time ranges. |
| rooms.csv | Room ID, name, type and capacity. |
| groups.csv | Batch ID, name and student count. |
| courses.csv | Course name, fixed teacher and batch IDs, credits and approved session patterns. |

IDs are case-sensitive and independent of inventory row order; duplicate IDs or display names within an inventory are rejected. Repeated course labels are permitted across different batches but not within the same batch. Headers are exact; fields are unquoted, comma separated and lists use semicolons. UTF-8 BOM and Windows CRLF are accepted. See the [dataset guide and viva notes](learnings/10-department-data-management.md) for complete examples.

Department mode reuses the existing credit generator, problem validator and optimization service. It prints a full timetable and separate views for every batch, teacher and room, then writes `department_timetable.csv` in the working folder (ignored by Git). Malformed input and exhausted infeasible search return a nonzero exit status without opening the export. A later successful run replaces that file. The original demo commands and `timetable.csv` remain available.

The synthetic example reduces total penalty from 65 to 16, with rank costs (34,14,13,4) to (8,0,8,0). The optimization reaches its lower bound in 64 additional candidate checks; all 12 sessions pass independent hard validation. The improvement budget does not bound initial feasibility search. No real department-scale performance or actual data completeness is claimed.


### MRV and forward checking (M7)

Compare the original input-order backtracking against heuristic feasibility search:

```powershell
.\build\timetablex.exe --benchmark data/department
.\build\timetablex.exe --optimize-mrv
.\build\timetablex.exe --department-mrv data/department
```

The benchmark uses identical inputs and independent validation for both modes, averages five service runs per mode, and does not optimize or export schedules. MRV selects the unassigned session with the fewest remaining legal slot/room pairs. Forward checking temporarily removes values incompatible with each new assignment; a trail restores those values on backtracking. Fixed teachers, academic windows, availability and room constraints are unchanged. Ties in domain size use the original session index.

The new modes use the heuristic for first-feasible search, then pass that incumbent to the existing designation-aware branch-and-bound optimizer. The original commands remain unchanged. On the included constrained synthetic fixture, input-order search tries 396 placements and backtracks 390 times, whereas MRV tries six placements with zero backtracks. MRV has preprocessing and bookkeeping overhead on easier cases; neither speedup nor optimality is implied by MRV itself. The initial feasibility search remains unbounded and worst-case exponential.

See [M7 learning notes](learnings/11-mrv-forward-checking.md) for exact definitions, benchmark results, testing and limitations.

Windows verification on 20 December 2026: all 246 self-tests and all 10 MRV scalability runs passed. The constrained fixture reduced backtracks from 390 to zero and mean runtime from 2.040 ms to 0.105 ms (five runs). MRV was slower on the easy demo and the synthetic multi-department inputs; both strategies remain available. See [M6.1 baseline](docs/M6_1_SCALABILITY.md) and [M7 comparison](learnings/11-mrv-forward-checking.md). Implementation commit: `854857f`.

### Make-up scheduling (M8)

Generate the departmental timetable, or use an existing export for the same dataset:

```powershell
.\build\timetablex.exe --department data/department
.\build\timetablex.exe --makeup data/department department_timetable.csv revised_week.csv
```

Select the cancelled occurrence, choose one suggested replacement and explicitly enter YES after checking teacher and students' actual availability. The service keeps the fixed instructor, group, duration and every other placement unchanged. The replacement must start after the original occurrence ends within the same teaching week. Room, calendar, capacity, teacher availability and clash rules are independently rechecked. Options are ranked by session preference penalty, with chronological/room order breaking ties. The original export is not modified; choose a new unused output path. For later changes that week, use the revised CSV as input and another new filename.

This is a one-week revision, not a date-aware cancellation system. The input dataset must still match and validate the published timetable; new one-off teacher unavailability, room closures, individual student availability, cross-week recovery and audit records are not modeled. The coordinator confirms real-world availability manually. See [M8 learning notes](learnings/12-makeup-scheduling.md).

Windows verification on 21 December 2026: 275/275 self-tests passed; the interactive make-up demo offered 32 eligible replacements for Programming and accepted option 31 (Thursday 12:00–13:00, Lab-101) after explicit confirmation. The CLI reported zero hard violations and exported the revised week. Implementation commit: `5f70f81`.

### Qt desktop foundation (M9.1-M9.2)

TimeTableX now includes an optional Qt 6 Widgets desktop application.
The GUI and CLI link to the same C++17 timetablex_core static library.

The verified Windows environment uses MSYS2 MinGW64, GCC 16.2.0,
Qt 6.12.1, CMake 4.5.2 and Ninja 1.13.2.

From the repository root:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build-gui.ps1
.\build\gui\timetablex_gui.exe
```

The GUI build script currently assumes MSYS2 is installed at C:\msys64.
The TIMETABLEX_BUILD_GUI CMake option defaults to OFF, so the
existing console application does not require Qt.

The desktop foundation provides a dashboard and nine navigation pages:
Dashboard, Teachers, Courses, Batches, Rooms, Generate, Timetable,
Make-up and Export.

Windows verification on 21 December 2026:
275/275 regression tests and 11/11 manual GUI checks passed.
Implementation commit: 6798420.

The current GUI is a navigation foundation. Data import, timetable
generation, make-up operations and PDF export are not yet connected.

See [M9.2 learning notes](learnings/13-qt-gui-foundation.md).

### GUI department data management (M9.3)

The dashboard imports a directory containing teachers.csv, rooms.csv,
groups.csv and courses.csv.

DepartmentState reuses the existing backend CSV parser and stores one
validated department dataset. Failed or cancelled imports preserve
previously loaded data.

The dashboard displays resource counts, required sessions and total
students. Four read-only resource pages display the imported data.
Columns can be resized, scrolled and inspected through tooltips.

The synthetic dataset contains four teachers, six course requirements,
three batches, three rooms, twelve sessions and 86 students.

Windows verification: 275/275 regression tests passed. Valid import,
cancelled import, invalid import, repeated import, resource tables,
column resizing and scrolling were verified.

Implementation commit: 66e5dd6.

Scheduling, make-up operations and PDF export are not yet connected
to the GUI. Real IIT-DU data requires additional model compatibility.

See [M9.3 learning notes](learnings/14-gui-department-management.md).

### Quarter-credit support (M9.3A.1)

Credits are represented internally using integer quarter-credit units.
For example, 0.75 credits equals 3 units, and 3 credits equals 12 units.

Legacy CSV headers containing theory_half_credits and lab_half_credits
remain supported. Their values are converted automatically.

The new CSV schema uses theory_quarter_credits and lab_quarter_credits.
Both credit columns must use the same schema.

The CLI and GUI display quarter-credit values exactly.

The synthetic data/quarter-credit-demo dataset demonstrates a
0.75-credit laboratory course with a 90-minute session under the
existing demonstration credit policy.

This is not a verified IIT-DU laboratory contact-hour policy.

Verification: all 289 tests passed on GCC and Windows, including
the original 275 tests and 14 additional quarter-credit checks.

Implementation commit: 87c42a8.

See [M9.3A.1 learning notes](learnings/15-quarter-credit-support.md).

### GUI scheduling integration (M9.4)

The Qt desktop application now connects directly to the existing
C++17 SchedulingService.

Supported options:

- Input-order backtracking.
- MRV with forward checking.
- First valid timetable generation.
- Hierarchy-aware teacher preference optimization.
- Configurable preference improvement attempt limit.

Scheduling runs in a background worker thread.
Successful results are independently validated before publication.
The Timetable page displays the generated sessions chronologically.

Verified Windows results on 23 December 2026:

- Regression tests: 289/289 passed.
- Scheduled sessions: 12/12.
- Hard constraint violations: 0.
- Feasibility attempts: 8901.
- Backtracks: 0.
- Improvement attempts: 64.
- Optimal preference penalty: 16.
- Designation penalties: 8, 0, 8, 0.

Implementation commit: 02213c8.

Project scope retains the existing academic periods, 30-minute units,
quarter-credit support and one assigned instructor per session.

The current GUI uses a chronological table. Weekly visualization,
make-up integration and PDF export remain future milestones.

See [M9.4 learning notes](learnings/16-gui-scheduling-integration.md).

### Visual weekly timetable (M9.5)

The desktop application supports:

- Sunday-to-Thursday weekly timetable.
- Batch-wise, teacher-wise and room-wise views.
- Complete department timetable in chronological list format.
- 30-minute academic time units.
- Duration-based session blocks.
- Blue theory classes and green laboratory classes.
- Lunch break visualization.
- Full session details through tooltips.

The visualization uses the independently validated schedule.
It does not modify scheduling decisions or constraints.

Verification on 23 December 2026:

- 289/289 regression tests passed.
- Weekly batch timetable verified on Windows.
- Variable class durations and lunch break displayed correctly.
- Resource filtering logic verified.
- Compact timetable layout verified.

Implementation commit: 4a8b148.

See [M9.5 learning notes](learnings/17-weekly-timetable.md).

### Make-up scheduling GUI (M9.6)

The Qt application integrates the existing MakeupService.

Users can select a cancelled class, search for feasible later
replacements and explicitly confirm an alternative.

Features:

- Preference-ranked replacement options.
- Teacher, batch and room conflict checking.
- Preservation of class duration and assigned instructor.
- Explicit confirmation before timetable modification.
- Independent validation of the revised timetable.
- Automatic timetable refresh after confirmation.
- Recalculation of the preference penalty.

Only the selected occurrence is changed.
The previous global optimization certificate is removed because
the revised timetable has not been globally reoptimized.

Verification on 23 December 2026:

- 289/289 regression tests passed.
- Make-up confirmation verified in the Windows GUI.
- Focused state checks verified preservation of other sessions.

Implementation commit: 856a3a3.

See [M9.6 learning notes](learnings/18-makeup-gui.md).
