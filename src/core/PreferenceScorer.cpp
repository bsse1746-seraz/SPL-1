#include "timetablex/core/PreferenceScorer.hpp"

#include "timetablex/core/SchedulingRules.hpp"
#include "timetablex/core/Validator.hpp"

#include <cstddef>
#include <stdexcept>

namespace timetablex
{
namespace
{

std::size_t designationIndex(TeacherDesignation designation)
{
    switch (designation)
    {
        case TeacherDesignation::Professor: return 0;
        case TeacherDesignation::AssociateProfessor: return 1;
        case TeacherDesignation::AssistantProfessor: return 2;
        case TeacherDesignation::Lecturer: return 3;
    }
    throw std::invalid_argument("Invalid teacher designation");
}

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

const char *designationName(TeacherDesignation designation)
{
    switch (designation)
    {
        case TeacherDesignation::Professor: return "Professor";
        case TeacherDesignation::AssociateProfessor: return "Associate Professor";
        case TeacherDesignation::AssistantProfessor: return "Assistant Professor";
        case TeacherDesignation::Lecturer: return "Lecturer";
    }
    throw std::invalid_argument("Invalid teacher designation");
}

bool PreferencePenalty::betterThan(const PreferencePenalty &other) const
{
    for (std::size_t i = 0; i < byDesignation.size(); ++i)
    {
        if (byDesignation[i] != other.byDesignation[i])
            return byDesignation[i] < other.byDesignation[i];
    }
    return false; // Equal rank totals imply equal priority scores.
}

long long PreferencePenalty::total() const
{
    return nonpreferredDays + nonpreferredTime + requestedDaysOff;
}

PreferencePenalty &PreferencePenalty::operator+=(const PreferencePenalty &other)
{
    nonpreferredDays += other.nonpreferredDays;
    nonpreferredTime += other.nonpreferredTime;
    requestedDaysOff += other.requestedDaysOff;
    for (std::size_t rank = 0; rank < byDesignation.size(); ++rank)
        byDesignation[rank] += other.byDesignation[rank];
    return *this;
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
        (void)designationIndex(preference.designation);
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

PreferencePenalty scoreSessionPreference(const Problem &problem, const Session &session,
                                         int slot)
{
    if (session.teacher < 0 ||
        session.teacher >= static_cast<int>(problem.teacherNames.size()))
        throw std::invalid_argument("Session references an unknown teacher");
    if (slot < 0 || slot >= SLOTS_PER_WEEK ||
        !fitsAcademicWindow(slot % UNITS_PER_DAY, session.durationUnits, session.isLab))
        throw std::invalid_argument("Cannot score a session outside its academic window");

    PreferencePenalty penalty;
    if (problem.preferences.empty())
        return penalty;

    const PenaltyWeights &weights = problem.penaltyWeights;
    const TeacherPreference &preference = problem.preferences.at(session.teacher);
    const int day = slot / UNITS_PER_DAY;
    const int start = slot % UNITS_PER_DAY;
    if (!preference.preferredDays.empty() &&
        !containsDay(preference.preferredDays, day))
        penalty.nonpreferredDays = weights.nonpreferredDay;
    if (containsDay(preference.requestedDaysOff, day))
        penalty.requestedDaysOff = weights.requestedDayOff;
    if (!preference.preferredTimeRanges.empty())
        for (int offset = 0; offset < session.durationUnits; ++offset)
            if (!isPreferredUnit(preference, start + offset))
                penalty.nonpreferredTime += weights.nonpreferredUnit;

    penalty.byDesignation[designationIndex(preference.designation)] = penalty.total();
    return penalty;
}

PreferencePenalty scoreTimetable(const Problem &problem,
                                 const std::vector<Placement> &placements)
{
    validateTeacherPreferences(problem);
    if (!validate(problem, placements))
        throw std::invalid_argument("Cannot score an invalid or incomplete timetable");

    PreferencePenalty penalty;
    for (std::size_t i = 0; i < placements.size(); ++i)
        penalty += scoreSessionPreference(problem, problem.sessions[i], placements[i].slot);
    return penalty;
}

} // namespace timetablex
