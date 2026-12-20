#pragma once

#include "timetablex/models/Problem.hpp"

#include <iosfwd>

namespace timetablex
{

std::vector<CourseRequirement> loadCoursesCSV(std::istream &input);

// Reads the exact exported timetable schema and matches each required session.
// Throws invalid_argument for malformed, incomplete or conflicting schedules.
std::vector<Placement> loadTimetableCSV(const Problem &problem, std::istream &input);

// Rejects invalid schedules before opening the output; false on validation or I/O failure.
bool exportCSV(const Problem &problem, const std::vector<Placement> &placements,
               const std::string &path);

} // namespace timetablex
