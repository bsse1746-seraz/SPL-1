# M6 — Department-level data management

## Goal

Previous demos loaded course requirements but relied on hardcoded teachers, batch sizes and room capacities. M6 accepts a complete prepared department dataset without changing C++ code. The example is entirely synthetic; actual faculty, rooms and semester requirements must be supplied and verified with the department before operational use.

## File structure

Create a folder with these four files. Use exact headers, comma-separated unquoted fields, semicolon-separated lists and UTF-8 text. The loader handles Windows CRLF and an optional UTF-8 byte-order mark. Do not put commas or double quotes inside values. Blank lines are skipped; each table must contain at least one row. IDs must be nonempty, case-sensitive ASCII letters, digits, underscores or hyphens. Names may contain spaces; display names must not be blank or duplicate within an inventory. If two instructors have the same name, use distinct display labels with their official IDs.

### teachers.csv

```csv
teacher_id,name,designation,preferred_days,preferred_times,requested_days_off,unavailable
T01,Demo Professor,Professor,Monday;Wednesday,09:00-11:00,Thursday,Sunday@09:00-09:30
T02,Demo Associate,Associate Professor,Tuesday,09:00-12:00,,Sunday@11:00-12:00
T03,Demo Assistant,Assistant Professor,Sunday;Thursday,09:00-12:00,Wednesday,
T04,Demo Lecturer,Lecturer,Sunday,10:00-13:00,,
```

Designation labels must match Professor, Associate Professor, Assistant Professor or Lecturer. Preferred times recur each teaching day; preferred-day and time lists are independent. Empty preference lists accept any day or time. Requested days off are soft penalties, not hard blocks. The unavailable column represents hard restrictions with Day@HH:MM-HH:MM syntax, for example Sunday@09:00-10:30;Thursday@14:00-17:00. Empty unavailable means unrestricted availability within the existing academic windows. Use the full English weekday names Sunday through Thursday. All times use 24-hour HH:MM on the half-hour grid from 09:00 through 17:00; every range must have positive length. End times are exclusive.

### rooms.csv

```csv
room_id,name,type,capacity
R101,Lab-101,computer_lab,40
R102,Classroom-102,classroom,35
R103,Classroom-103,classroom,30
```

Capacity is a positive integer. Current supported types are classroom and computer_lab. A theory class may use either; a lab needs a computer lab large enough for its group.

### groups.csv

```csv
batch_id,name,size
B17,Demo Batch 17,32
B18,Demo Batch 18,26
B19,Demo Batch 19,28
```

Size is a positive integer. Each batch is scheduled as one group; subdivision is not modeled here.

### courses.csv

```csv
course,teacher_id,batch_id,theory_half_credits,lab_half_credits,theory_pattern_minutes,lab_pattern_minutes
Programming,T01,B17,4,2,60;60,120
Mathematics,T02,B17,3,0,90,
Algorithms,T01,B18,4,0,60;60,
English,T04,B18,4,0,60;60,
Databases,T03,B19,4,2,60;60,120
Discrete Math,T02,B19,2,0,60,
```

The existing contact-hour policy remains 60 theory minutes per credit and 120 lab minutes per credit. The input uses integer **half-credits**: 4 = 2 credits, 3 = 1.5 credits and 2 = 1 credit. The approved session patterns list minutes. Leave the pattern empty when credits are zero. A course label may recur for another batch, but a given course/batch pair must have only one definition. The department assigns the teacher before scheduling; the solver never selects a replacement instructor.

## Loader implementation

DepartmentCsv.hpp exposes a stream-based API (useful for tests and a later GUI) and a directory-based API (useful for the CLI). DepartmentDataset wraps the existing Problem plus external ID vectors. A map from external string IDs to internal vector indices resolves course references even if the teacher and group rows are reordered. The maps also detect duplicates. Room IDs are retained alongside their internal indices. The core solver continues using numeric indices, so no scheduling algorithm change is necessary.

CsvFields.hpp contains shared parsing helpers extracted from the legacy course loader. readTable validates headers and column counts, preserves empty final fields, rejects malformed rows and attaches file and line numbers to row parsing errors. Credit-pattern and model errors raised during final session generation and validation identify the invalid course or input but may not include the original line number.

The loader converts weekday names to day indices and HH:MM to half-hour units relative to 09:00. A hard blocked interval sets the corresponding availability entries to false. Teacher preferences remain independent of the hard restrictions. The M2 session generator creates the sessions and M5 validation checks the resulting problem. No partially loaded dataset is returned after an error.

Input parsing is linear in the characters read apart from dictionary operations. The std::map ID lookups and insertions take O(log R) per reference for R resources. For N generated sessions, the existing M5 session integrity check can still take O(N^2). These are loader costs; the existing feasibility and optimization searches remain exponential in the worst case.

## Run and verify

From the repository root, use Windows PowerShell:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
.\build\timetablex.exe --test
.\build\timetablex.exe --department data/department
```

The synthetic example produces twelve sessions, with four teachers, three rooms and three batches. It improves the hierarchy score from (34,14,13,4) to (8,0,8,0), or total 65 to 16, in 64 additional candidate checks. Both labs must be in the afternoon, incurring eight time-preference points each; the fixture reaches its optimistic lower bound. Every session passes independent validation. The console prints the complete result, then filtered views for every batch, teacher and room. The full weekly export is department_timetable.csv, independent of the older timetable.csv. A successful export replaces the previous department export. A malformed dataset or exhausted infeasible search returns a nonzero CLI exit status and leaves the previous export intact.

Use an optional improvement budget, for example:

```powershell
.\build\timetablex.exe --department data/department 0
```

The zero-budget fixture retains 65 and reports unproven optimality. The existing original --demo, --optimize, --demo-file and --impossible commands remain available.

## Test design and limitations

The previous 183 checks remain. Forty-five new checks cover four designations, external ID mapping, row reorder, arbitrary inventory counts, time conversions, hard unavailable ranges, empty optional values, actual optimization, lab placement, Windows line endings and BOM, missing headers, duplicate/invalid IDs and names, unsupported room types, malformed time ranges and integers, unresolved references, incorrect credit patterns and genuine infeasibility.

Development GCC C++17 verification: 228 tests passed. CLI checks verified all batch/teacher/room views, twelve exported rows and both lab rooms, plus nonzero failure statuses for missing files, invalid budgets and impossible or malformed datasets. Failed input did not change the previous export. Windows verification is required before committing.

The four CSV files are an editable structured input format, not a database or full CSV dialect. The current label uniqueness requirement prevents ambiguous output views. Calendar, credit conversion and penalty defaults are not editable through these four files yet. Daily-specific preferred time ranges, shared classes between multiple batches, authentication, database persistence and GUI editing are not implemented. Initial feasibility search remains unbounded; the optimization budget limits improvement checks only. Actual department-scale runtime must be evaluated under M7/M10.

## Viva questions

- **Why use external IDs instead of the teacher's row number?** Row order can change. A stable ID maps the course to the same instructor regardless of position.
- **Why separate four files?** They represent distinct entities; a course refers to existing teacher and batch IDs instead of duplicating all resource data.
- **Why reuse Problem?** The application can load a new dataset without changing constraints or the solver. Future GUI code can use the same service.
- **How do blocked and preferred times differ?** A blocked interval prohibits a placement. A preference is a soft cost that may be missed while the timetable remains valid.
- **Does M6 replace the backtracking algorithm?** No. It prepares validated inputs and displays results using the existing engine.
- **Is the demo the IIT timetable?** No. It demonstrates the department data format with fictional records; operational use needs verified real data.
