# Synthetic scalability fixtures (M6.1)

Each department is represented by one 60-student cohort using the existing group model. No department schema is added. Course names, faculty IDs and room names are fictional.

| Directory | Groups | Students | Teachers | Rooms | Courses | Sessions |
|---|---:|---:|---:|---:|---:|---:|
| 01-departments | 1 | 60 | 6 | 3 | 6 | 18 |
| 02-departments | 2 | 120 | 10 | 3 | 12 | 36 |
| 04-departments | 4 | 240 | 20 | 5 | 24 | 72 |
| 08-departments | 8 | 480 | 40 | 9 | 48 | 144 |

Each cohort has four 3-credit theory courses, and two combined courses (2 theory credits + 1 lab credit each). That gives 16 one-hour theory sessions and two two-hour labs per cohort: exactly 20 contact hours. TimeTableX applies the existing 60/120-minute policy. Each pair of cohorts shares Mathematics and English teachers identified by the same teacher ID. Faculty have synthetic preferences and blocked times. Every room is available across cohorts; there is no room ownership. A 40-seat classroom is deliberately inadequate. The other classrooms seat 70 and computer labs seat 65. Resources grow with group count, except the shared undersized room.

The 01-undersized-lab and 04-undersized-lab cases reproduce the corresponding positive inputs except that all labs seat only 40 and lab-containing courses are placed first in the CSV to expose failure quickly. They are intentionally infeasible, not malformed. This tests capacity/suitability and clean failure, not worst-case infeasible-search complexity.

These fixtures assume whole-cohort lab teaching. Actual departments may have several batches, elective groups, lab sections, different teacher availability or different room policies. Those require additional input modeling or policy changes. No real faculty information is included.
