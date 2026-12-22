# M9.6 - Make-up Scheduling GUI

## Objective

Allow a coordinator to reschedule a cancelled class without
regenerating the complete weekly timetable.

## Workflow

1. Generate a valid timetable.
2. Select a cancelled occurrence.
3. Search for later feasible replacements.
4. Rank options by teacher preference penalty.
5. Select a replacement.
6. Explicitly confirm the replacement.
7. Validate and publish the revised timetable.

## Architecture

MainWindow manages user interaction.

DepartmentState maintains the current validated timetable.

MakeupService finds alternatives and confirms replacements.

PreferenceScorer recalculates the revised timetable penalty.

Validator independently checks all hard constraints.

## Important design decisions

Suggesting replacements does not modify the timetable.

Only the chosen occurrence moves after confirmation.

The original teacher, batch and session duration are preserved.

Other placements remain unchanged.

The original optimization certificate is invalidated after
a make-up replacement because global optimality is not re-proven.

## Verification

Implementation commit: 856a3a3.

- 289 regression tests passed.
- Windows GUI confirmation verified.
- Focused state checks passed.
- Valid replacements independently checked.
- Invalid replacement rejected.
- Remaining session placements preserved.

## Viva questions

Q: Why not regenerate the whole timetable for one cancelled class?
A: Regeneration could unnecessarily disturb other scheduled classes.

Q: How are alternatives ranked?
A: By teacher preference penalty, while respecting hard constraints.

Q: Does suggesting a replacement change the timetable?
A: No. Modification requires explicit confirmation.

Q: Can a make-up class occur before its original occurrence?
A: No. The replacement must start after the original occurrence ends.

Q: Is the revised timetable guaranteed to be globally optimal?
A: No. It is independently validated and preference-scored,
but global optimality is not re-established.

## Limitations

Make-up scheduling operates within the existing academic week.

Suggestion generation runs synchronously.

The GUI maintains the revised schedule in the current application session.
