#pragma once

#include "timetablex/models/Problem.hpp"

#include <array>
#include <cstddef>

namespace timetablex
{

constexpr std::size_t DESIGNATION_COUNT = 4;

// Returns the display name or throws invalid_argument for an unknown designation.
const char *designationName(TeacherDesignation designation);

struct PreferencePenalty
{
    long long nonpreferredDays = 0;
    long long nonpreferredTime = 0;
    long long requestedDaysOff = 0;

    // Indexed in priority order: Professor, Associate, Assistant, Lecturer.
    std::array<long long, DESIGNATION_COUNT> byDesignation{};

    long long total() const;
    PreferencePenalty &operator+=(const PreferencePenalty &other);

    // True only when this score is strictly better under the designation hierarchy.
    bool betterThan(const PreferencePenalty &other) const;
};

// Throws invalid_argument for malformed preferences or negative weights.
void validateTeacherPreferences(const Problem &problem);

// Score one session at a time slot, independently of room or other sessions.
// Requires previously validated preference data and a slot fitting the session window.
PreferencePenalty scoreSessionPreference(const Problem &problem, const Session &session,
                                         int slot);

// Requires a complete timetable that passes the independent hard validator.
PreferencePenalty scoreTimetable(const Problem &problem,
                                 const std::vector<Placement> &placements);

} // namespace timetablex
