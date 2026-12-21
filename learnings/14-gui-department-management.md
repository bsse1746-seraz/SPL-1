# M9.3 - GUI Department Data Management

## Objective

Connect the Qt desktop interface to the existing department
data management backend without duplicating the CSV parser.

## Main components

- DepartmentState.hpp: stores one validated department dataset.
- MainWindow.hpp: declares the shared state and GUI components.
- MainWindow.cpp: handles folder selection, import and display.
- DepartmentCsv: existing backend parser and validation.

## Import pipeline

1. QFileDialog selects a department directory.
2. The application opens the four required CSV files.
3. loadDepartmentCSV parses and validates the dataset.
4. DepartmentState replaces its data only after successful import.
5. The dashboard and resource tables refresh.

## Shared application state

The GUI maintains one DepartmentDataset containing the Problem
and external resource identifiers. All resource pages display
information from that shared dataset.

A failed import does not overwrite the previous valid dataset.
Repeated imports replace the dataset rather than append to it.

## Qt concepts

QFileDialog provides graphical folder selection.
QTableWidget displays resource information in rows and columns.
QHeaderView controls column resizing.
QMessageBox reports import errors.
QLabel displays counts and status information.

## Acceptance results

Implementation commit: 66e5dd6.

Windows verification:
- All 275 backend regression tests passed.
- Valid department import passed.
- Dashboard counts matched the synthetic dataset.
- Teachers, courses, batches and rooms displayed correctly.
- Cancelled and invalid imports preserved existing data.
- Repeated import did not duplicate records.
- Column resizing and horizontal scrolling passed.

## Real-world requirements discovered

The BSSE-17 third-semester routine supplied by the student reveals
additional requirements:

- Quarter-credit values such as 0.75.
- Academic periods of 50 teaching minutes.
- Classes beginning at 08:00.
- Multiple instructors for one laboratory session.
- Parallel laboratory subdivisions within a batch.
- Explicit academic session patterns.

These remain planned requirements, not completed features.
Actual teacher availability and room capacities require confirmation.

## Viva questions

Q: Why did you reuse DepartmentCsv?
A: It prevents duplication of parsing and validation logic.

Q: What is shared application state?
A: One dataset used consistently by all GUI pages.

Q: What happens when an invalid department is imported?
A: An error is displayed and the previous valid data is preserved.

Q: Does importing a department generate a timetable?
A: No. Import prepares and validates the data. Scheduling is
performed by the separate scheduling service.

Q: Why are real-world compatibility improvements needed?
A: The original demonstration model cannot fully represent
quarter credits, co-teaching and parallel laboratory groups.

## Current limitations

Resource tables are read-only. GUI scheduling, make-up operations
and PDF export remain future milestones.
