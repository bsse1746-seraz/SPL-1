#include "timetablex/core/PreferenceScorer.hpp"

#include "timetablex/core/SchedulingRules.hpp"
#include "timetablex/core/Validator.hpp"

#include <cstddef>
#include <stdexcept>

namespace timetablex
{
namespace
{

bool containsDay(const std::vector<int> &days, int day)
{
    for (int candidate : days)
        if (candidate == day)
            return true;
    return false;
}

bool isPreferredUnit(const TeacherPreference &preference, int unit)
{
    for (const PreferredTimeRange &range : preference.preferredTimeRanges)
        if (unit >= range.startUnit && unit < range.endUnit)
            return true;
    return false;
}

} // namespace

long long PreferencePenalty::total() const
{
    return nonpreferredDays + nonpreferredTime + requestedDaysOff;
}

void validateTeacherPreferences(const Problem &problem)
{
    const PenaltyWeights &weights = problem.penaltyWeights;
    if (weights.nonpreferredDay < 0 || weights.nonpreferredUnit < 0 ||
        weights.requestedDayOff < 0)
        throw std::invalid_argument("Preference penalty weights must be nonnegative");

    if (!problem.preferences.empty() &&
        problem.preferences.size() != problem.teacherNames.size())
        throw std::invalid_argument("Expected one preference record per teacher");

    for (const TeacherPreference &preference : problem.preferences)
    {
        for (int day : preference.preferredDays)
            if (day < 0 || day >= DAYS_PER_WEEK)
                throw std::invalid_argument("Invalid preferred teaching day");
        for (int day : preference.requestedDaysOff)
            if (day < 0 || day >= DAYS_PER_WEEK)
                throw std::invalid_argument("Invalid requested day off");
        for (const PreferredTimeRange &range : preference.preferredTimeRanges)
            if (range.startUnit < 0 || range.endUnit > UNITS_PER_DAY ||
                range.startUnit >= range.endUnit)
                throw std::invalid_argument("Invalid preferred time range");
    }
}

PreferencePenalty scoreTimetable(const Problem &problem,
                                 const std::vector<Placement> &placements)
{
    validateTeacherPreferences(problem);
    if (!validate(problem, placements))
        throw std::invalid_argument("Cannot score an invalid or incomplete timetable");

    PreferencePenalty penalty;
    const PenaltyWeights &weights = problem.penaltyWeights;
    for (std::size_t i = 0; i < placements.size(); ++i)
    {
        const Session &session = problem.sessions[i];
        if (session.teacher < 0 ||
            session.teacher >= static_cast<int>(problem.teacherNames.size()))
            throw std::invalid_argument("Session references an unknown teacher");
        if (problem.preferences.empty())
            continue;

        const TeacherPreference &preference = problem.preferences[session.teacher];
        const int day = placements[i].slot / UNITS_PER_DAY;
        const int start = placements[i].slot % UNITS_PER_DAY;
        if (!preference.preferredDays.empty() &&
            !containsDay(preference.preferredDays, day))
            penalty.nonpreferredDays += weights.nonpreferredDay;
        if (containsDay(preference.requestedDaysOff, day))
            penalty.requestedDaysOff += weights.requestedDayOff;

        if (!preference.preferredTimeRanges.empty())
            for (int offset = 0; offset < session.durationUnits; ++offset)
                if (!isPreferredUnit(preference, start + offset))
                    penalty.nonpreferredTime += weights.nonpreferredUnit;
    }
    return penalty;
}

} // namespace timetablex
