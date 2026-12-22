# M9.5 - Visual Weekly Timetable

## Objective

Display the generated timetable as a readable academic routine
without changing the scheduling engine.

## Weekly representation

Columns represent Sunday through Thursday.

Rows represent 30-minute time intervals from 09:00 to 17:00.

Each session occupies the number of rows corresponding to
its durationUnits value.

Examples:

- One-hour theory: 2 rows.
- 90-minute session: 3 rows.
- Two-hour laboratory: 4 rows.
- Three-hour laboratory: 6 rows.

## Resource filtering

The GUI supports batch, teacher and room views.

Filtering uses existing resource indices rather than matching names.

All department sessions remain available in a chronological list
because independent resources can have simultaneous classes.

## Qt implementation

QTableWidget provides the timetable grid.

setSpan combines consecutive cells to represent class duration.

QComboBox provides resource selection.

QStackedWidget switches between the weekly and chronological views.

## Verification

Implementation commit: 4a8b148.

- 289 regression tests passed.
- GUI compilation and launch passed.
- Weekly batch visualization verified.
- Variable-duration class blocks verified.
- Lunch break and theory/lab colours verified.
- Compact layout verified.

## Viva questions

Q: How does a three-hour lab occupy six rows?
A: Each row represents 30 minutes. Three hours equals six units.

Q: Does filtering regenerate the timetable?
A: No. It displays a subset of the existing validated schedule.

Q: Why is the entire department shown as a list?
A: Different resources can have simultaneous classes.
A single-resource grid avoids overlapping visual blocks.

Q: Does the GUI modify scheduling constraints?
A: No. It is a presentation layer.

## Limitations

Large timetables may require scrolling.
PDF export and make-up scheduling integration are subsequent milestones.
