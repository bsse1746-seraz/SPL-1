# M9.3A.1 - Quarter-Credit Support

## Problem

The original half-credit representation could not represent
0.75 credits, which appears in the BSSE-17 academic routine.

## Solution

Use integer quarter-credit units internally:

- 0.25 credit = 1 unit
- 0.50 credit = 2 units
- 0.75 credit = 3 units
- 1.00 credit = 4 units
- 1.50 credits = 6 units
- 3.00 credits = 12 units

This preserves exact values without floating-point rounding.

## Contact-hour calculation

Required minutes = quarter-credit units * minutes per credit / 4.

The session generator rejects nonintegral contact minutes,
invalid credit values and incompatible session patterns.

## Backward compatibility

Existing CSV files retain their original meaning.
Half-credit values are multiplied by two during import.

New CSV files can explicitly use quarter-credit columns.
Mixed credit-unit headers are rejected.

## Verification

Implementation commit: 87c42a8.

- Previous regression tests: 275 passed.
- New quarter-credit tests: 14 passed.
- Total: 289 passing tests on GCC and Windows.
- GUI accurately displays 0.75 credits.
- Legacy datasets remain compatible.

## Viva questions

Q: Why use integer quarter-credit units?
A: To represent fractional credits exactly without rounding errors.

Q: Are older datasets still supported?
A: Yes. Legacy half-credit values are converted during import.

Q: Can the system now reproduce the complete IIT-DU routine?
A: Not yet. Configurable periods, multiple instructors and
batch subdivisions still need implementation.

## Limitations

The existing academic calendar and demonstration contact-hour
policies remain unchanged. The synthetic 90-minute laboratory
example is not an official IIT-DU requirement.
