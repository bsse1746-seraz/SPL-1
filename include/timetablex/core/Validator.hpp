#pragma once

#include "timetablex/models/Problem.hpp"

namespace timetablex
{

// Throws invalid_argument for malformed hard-constraint input. Does not judge
// feasibility or soft preferences. A prepared problem must contain sessions.
void validateProblem(const Problem &problem);

// False for malformed input or any missing, invalid or conflicting assignment.
bool validate(const Problem &p, const std::vector<Placement> &placements);

} // namespace timetablex
