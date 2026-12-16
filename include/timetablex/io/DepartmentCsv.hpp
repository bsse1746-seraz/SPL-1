#pragma once

#include "timetablex/models/Problem.hpp"

#include <iosfwd>
#include <string>
#include <vector>

namespace timetablex
{

// External identifiers remain aligned with the corresponding internal vector indices.
// The scheduling engine still consumes only Problem, with fixed instructor indices.
struct DepartmentDataset
{
    Problem problem;
    std::vector<std::string> teacherIds;
    std::vector<std::string> roomIds;
    std::vector<std::string> batchIds;
};

// All four streams are required; returns a fully generated, validated Problem.
// Throws invalid_argument for malformed records; no partially loaded data is returned.
DepartmentDataset loadDepartmentCSV(std::istream &teachers, std::istream &rooms,
                                    std::istream &groups, std::istream &courses);

// Opens teachers.csv, rooms.csv, groups.csv and courses.csv in the chosen directory.
DepartmentDataset loadDepartmentDirectory(const std::string &directory);

} // namespace timetablex
