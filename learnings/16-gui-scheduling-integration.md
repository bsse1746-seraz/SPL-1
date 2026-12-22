# M9.4 - GUI Scheduling Integration

## 1. Objective

Connect the Qt desktop application to the existing scheduling
engine without duplicating scheduling algorithms.

## 2. Application workflow

1. Import the department CSV dataset.
2. Validate the department data.
3. Select a scheduling algorithm.
4. Select the scheduling objective.
5. Execute the scheduling service.
6. Independently validate the result.
7. Display the generated timetable.

## 3. Architecture

MainWindow handles user interaction.

DepartmentState manages the imported department and validated
schedule.

SchedulingService connects the presentation layer to the existing
scheduling algorithms.

Validator checks the complete timetable against hard constraints.

## 4. Background execution

The scheduling operation runs in a QThread worker.

The worker receives a copy of the scheduling problem.
This allows scheduling to execute without blocking the GUI event loop.

Import and generation controls are disabled during scheduling.
The completed result is processed by the GUI thread.

Cancellation during an active scheduling operation is not implemented.

## 5. Scheduling modes

Input-order backtracking processes sessions in their original order.

MRV selects a variable with the minimum remaining valid options.

Forward checking removes incompatible future assignments.

Preference optimization attempts to improve teacher satisfaction
while preserving all hard constraints.

## 6. Verification

Implementation commit: 02213c8.

Windows acceptance:

- GUI compilation and launch passed.
- 289 regression tests passed.
- 12 sessions successfully scheduled.
- Zero hard constraint violations.
- 8901 feasibility attempts.
- Zero backtracks.
- 64 improvement attempts.
- Optimal preference penalty: 16.
- GUI timetable preview displayed successfully.

## 7. Revised project scope

The project uses one fixed instructor per session.

The existing Sunday-to-Thursday calendar and 30-minute time units
remain unchanged.

Theory credits require 60 minutes per credit.
Laboratory credits require 120 minutes per credit.

A 0.75-credit laboratory requires 90 minutes.
A 1.5-credit laboratory requires 180 minutes.

Co-teaching and overlapping batch subdivisions are not required
for the current SPL-1 scope.

## 8. Viva questions

Q: Did you implement a new scheduling algorithm for the GUI?
A: No. The GUI reuses the existing SchedulingService.

Q: Why use a separate worker thread?
A: To prevent computational work from blocking the interface.

Q: What happens if no valid timetable exists?
A: The system reports that no feasible timetable was found.

Q: How do you ensure the generated timetable is correct?
A: Independent validation checks the hard constraints before publication.

Q: Does optimal preference scoring mean all teachers are satisfied?
A: No. It means the best hierarchy-based preference score has
been proven for the given problem and scoring model.

## 9. Remaining work

- Weekly visual timetable and filters.
- Make-up scheduling GUI.
- PDF export.
- Final integration and evaluation.
