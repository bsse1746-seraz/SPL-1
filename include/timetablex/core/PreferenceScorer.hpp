#pragma once

#include "timetablex/models/Problem.hpp"

namespace timetablex
{

struct PreferencePenalty
{
    long long nonpreferredDays = 0;
    long long nonpreferredTime = 0;
    long long requestedDaysOff = 0;

    long long total() const;
};

// Throws invalid_argument for malformed preferences or negative weights.
void validateTeacherPreferences(const Problem &problem);

// Requires a complete timetable that passes the independent hard validator.
PreferencePenalty scoreTimetable(const Problem &problem,
                                 const std::vector<Placement> &placements);

} // namespace timetablex
