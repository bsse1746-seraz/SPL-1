#include "PreferenceTests.hpp"

#include "timetablex/app/SchedulingService.hpp"
#include "timetablex/core/PreferenceScorer.hpp"
#include "timetablex/core/Scheduler.hpp"
#include "timetablex/core/SchedulingRules.hpp"
#include "timetablex/core/Validator.hpp"
#include "timetablex/data/DemoData.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

namespace timetablex
{

int runPreferenceTests()
{
    int count = 0;
    auto check = [&](bool passed, const std::string &description)
    {
        if (!passed)
            throw std::runtime_error("FAILED: " + description);
        std::cout << "PASS: " << description << '\n';
        ++count;
    };

    Problem original = makeDemoResources();
    original.sessions = {{"Theory", 0, 0, 2, false}};
    const std::vector<Placement> sunday = {{0, 0}};
    const std::vector<Placement> thursday = {{4 * UNITS_PER_DAY, 0}};
    check(scoreTimetable(original, sunday).total() == 0,
          "earlier problems without preference records score zero");

    Problem preferred = original;
    preferred.preferences.resize(preferred.teacherNames.size());
    preferred.preferences[0].preferredDays = {0};
    preferred.preferences[0].preferredTimeRanges = {{0, 2}};
    check(scoreTimetable(preferred, sunday).total() == 0,
          "full preferred day and time satisfaction scores zero");
    const PreferencePenalty wrongDay = scoreTimetable(preferred, {{UNITS_PER_DAY, 0}});
    check(wrongDay.total() == 5 && wrongDay.nonpreferredDays == 5 &&
              wrongDay.nonpreferredTime == 0 && wrongDay.requestedDaysOff == 0,
          "nonpreferred day adds a per-session penalty");

    Problem dayOff = original;
    dayOff.preferences.resize(dayOff.teacherNames.size());
    dayOff.preferences[0].requestedDaysOff = {4};
    check(validate(dayOff, thursday) && scoreTimetable(dayOff, thursday).total() == 15,
          "a requested day off adds a soft penalty to a valid timetable");

    Problem time = original;
    time.preferences.resize(time.teacherNames.size());
    time.preferences[0].preferredTimeRanges = {{2, 4}};
    check(scoreTimetable(time, sunday).nonpreferredTime == 4,
          "one hour entirely outside preferred time costs four");
    time.preferences[0].preferredTimeRanges = {{0, 1}};
    check(scoreTimetable(time, sunday).nonpreferredTime == 2,
          "only the nonpreferred part of a session is penalized");
    time.preferences[0].preferredTimeRanges = {{0, 1}, {1, 2}};
    check(scoreTimetable(time, sunday).total() == 0,
          "adjacent preferred ranges cover the full session");
    time.preferences[0].preferredTimeRanges = {{0, 2}, {0, 2}};
    check(scoreTimetable(time, sunday).total() == 0,
          "overlapping preferred ranges do not change the score");
    time.preferences[0].preferredTimeRanges = {{0, 1}, {2, 3}};
    check(scoreTimetable(time, sunday).nonpreferredTime == 2,
          "a gap between preferred ranges is penalized");

    Problem lab = original;
    lab.sessions = {{"Lab", 0, 0, 6, true}};
    lab.preferences.resize(lab.teacherNames.size());
    lab.preferences[0].preferredTimeRanges = {{10, 13}};
    check(scoreTimetable(lab, {{LAB_START_UNIT, 0}}).nonpreferredTime == 6,
          "lab scoring checks all six occupied half-hours");
    lab.preferences[0].preferredTimeRanges = {{10, 16}};
    check(scoreTimetable(lab, {{LAB_START_UNIT, 0}}).total() == 0,
          "preferred range may end at 17:00");

    Problem combined = preferred;
    combined.preferences[0].preferredTimeRanges = {{0, 1}};
    combined.preferences[0].requestedDaysOff = {4};
    const PreferencePenalty costs = scoreTimetable(combined, thursday);
    check(costs.nonpreferredDays == 5 && costs.nonpreferredTime == 2 &&
              costs.requestedDaysOff == 15 && costs.total() == 22,
          "day, time and requested-day-off costs add to twenty-two");
    combined.penaltyWeights = {7, 3, 20};
    check(scoreTimetable(combined, thursday).total() == 30,
          "problem data can configure all three penalty weights");
    combined.penaltyWeights = {0, 0, 0};
    check(validate(combined, thursday) && scoreTimetable(combined, thursday).total() == 0,
          "zero weights disable soft costs while the timetable remains valid");

    Problem multiple = original;
    multiple.sessions.push_back({"Other", 1, 1, 2, false});
    multiple.preferences.resize(multiple.teacherNames.size());
    multiple.preferences[0].requestedDaysOff = {0};
    multiple.preferences[1].preferredTimeRanges = {{2, 4}};
    check(scoreTimetable(multiple, {{0, 0}, {0, 1}}).total() == 19,
          "costs accumulate across sessions and teachers");

    auto rejectsScore = [&](const Problem &problem,
                            const std::vector<Placement> &placements)
    {
        try
        {
            (void)scoreTimetable(problem, placements);
        }
        catch (const std::invalid_argument &)
        {
            return true;
        }
        return false;
    };
    check(rejectsScore(original, {}), "scoring rejects missing assignments");
    Problem blocked = preferred;
    blocked.available[0][1] = false;
    check(!validate(blocked, sunday) && rejectsScore(blocked, sunday),
          "preferred time cannot override hard teacher unavailability");

    Problem invalid = preferred;
    invalid.preferences.pop_back();
    check(rejectsScore(invalid, sunday), "partial teacher preference records are rejected");
    invalid = preferred;
    invalid.preferences[0].preferredDays = {5};
    check(rejectsScore(invalid, sunday), "out-of-range preferred weekday is rejected");
    invalid = preferred;
    invalid.preferences[0].requestedDaysOff = {-1};
    check(rejectsScore(invalid, sunday), "negative requested day off is rejected");
    for (const PreferredTimeRange &range : std::vector<PreferredTimeRange>{
             {-1, 2}, {0, 17}, {2, 2}, {3, 2}})
    {
        invalid = preferred;
        invalid.preferences[0].preferredTimeRanges = {range};
        check(rejectsScore(invalid, sunday),
              "invalid preferred range rejected: " + std::to_string(range.startUnit) +
                  " to " + std::to_string(range.endUnit));
    }
    for (const PenaltyWeights &weights : std::vector<PenaltyWeights>{
             {-1, 2, 15}, {5, -1, 15}, {5, 2, -1}})
    {
        invalid = preferred;
        invalid.penaltyWeights = weights;
        check(rejectsScore(invalid, sunday),
              "negative penalty weight rejected: " + std::to_string(weights.nonpreferredDay) +
                  ", " + std::to_string(weights.nonpreferredUnit) +
                  ", " + std::to_string(weights.requestedDayOff));
    }

    Problem firstValid = preferred;
    firstValid.preferences[0].preferredDays = {1};
    const ScheduleResult scored = SchedulingService{}.generate(firstValid);
    check(scored.found && scored.placements[0].slot == 0 &&
              scored.preferencePenalty.total() == 5 && validate(firstValid, scored.placements),
          "service scores the first valid timetable even when it violates a preference");
    Scheduler earlierSolver(original);
    check(earlierSolver.generate() &&
              scored.placements[0].slot == earlierSolver.placements()[0].slot &&
              scored.placements[0].room == earlierSolver.placements()[0].room &&
              scored.attempts == earlierSolver.attemptCount(),
          "scoring preserves first-valid placements and search attempts");
    check(SchedulingService{}.generate(original).preferencePenalty.total() == 0,
          "service accepts existing callers with no preference data");

    invalid = preferred;
    invalid.penaltyWeights.nonpreferredDay = -1;
    bool rejectedByService = false;
    try
    {
        (void)SchedulingService{}.generate(invalid);
    }
    catch (const std::invalid_argument &)
    {
        rejectedByService = true;
    }
    check(rejectedByService, "service rejects invalid preference configuration before searching");

    // Four ranks, with an additional teacher of the same designation.
    Problem ranks = makeDemoResources();
    ranks.teacherNames.push_back("Teacher D");
    ranks.teacherNames.push_back("Teacher E");
    ranks.available.resize(ranks.teacherNames.size(),
                           std::vector<bool>(SLOTS_PER_WEEK, true));
    ranks.preferences.resize(ranks.teacherNames.size());
    const std::array<TeacherDesignation, 5> designations = {
        TeacherDesignation::Professor, TeacherDesignation::AssociateProfessor,
        TeacherDesignation::AssistantProfessor, TeacherDesignation::Lecturer,
        TeacherDesignation::Professor
    };
    for (std::size_t i = 0; i < designations.size(); ++i)
    {
        ranks.preferences[i].designation = designations[i];
        ranks.preferences[i].preferredDays = {1};
        ranks.preferences[i].preferredTimeRanges = {{0, 1}};
        ranks.preferences[i].requestedDaysOff = {0};
        ranks.sessions.push_back({"Course " + std::to_string(i), static_cast<int>(i), 0, 2, false});
    }
    const std::vector<Placement> rankPlacements = {
        {0, 0}, {2, 0}, {4, 0}, {6, 0}, {UNITS_PER_DAY, 0}
    };
    const PreferencePenalty ranked = scoreTimetable(ranks, rankPlacements);
    check(ranked.byDesignation == std::array<long long, DESIGNATION_COUNT>{24, 24, 24, 24},
          "each of the four designations accumulates its own session penalties");
    check(ranked.total() == 96 && ranked.nonpreferredDays == 20 &&
              ranked.nonpreferredTime == 16 && ranked.requestedDaysOff == 60,
          "designation totals preserve the original day, time and day-off costs");
    check(wrongDay.byDesignation == std::array<long long, DESIGNATION_COUNT>{0, 0, 0, 5},
          "legacy preference records share the same default priority");
    check(scoreTimetable(original, sunday).byDesignation ==
              std::array<long long, DESIGNATION_COUNT>{},
          "no preferences produce zero penalties for all designations");

    // Both teachers compete for the same group and room. Swapping slots swaps
    // whose time preference is missed, while the hard constraints still hold.
    Problem competition = original;
    competition.sessions.push_back({"Other", 1, 0, 2, false});
    competition.preferences.resize(competition.teacherNames.size());
    for (int teacher = 0; teacher < 2; ++teacher)
        competition.preferences[teacher].preferredTimeRanges = {{0, 2}};
    const std::vector<Placement> firstTeacher = {{0, 0}, {2, 0}};
    const std::vector<Placement> secondTeacher = {{2, 0}, {0, 0}};
    competition.preferences[0].designation = TeacherDesignation::Professor;
    competition.preferences[1].designation = TeacherDesignation::Professor;
    const PreferencePenalty equalA = scoreTimetable(competition, firstTeacher);
    const PreferencePenalty equalB = scoreTimetable(competition, secondTeacher);
    check(equalA.byDesignation == equalB.byDesignation && equalA.total() == 4 &&
              !equalA.betterThan(equalB) && !equalB.betterThan(equalA),
          "teachers of the same designation have equal priority regardless of order");
    competition.preferences[1].designation = TeacherDesignation::Lecturer;
    const PreferencePenalty professorPreferred = scoreTimetable(competition, firstTeacher);
    const PreferencePenalty lecturerPreferred = scoreTimetable(competition, secondTeacher);
    check(professorPreferred.total() == lecturerPreferred.total() &&
              professorPreferred.betterThan(lecturerPreferred) &&
              !lecturerPreferred.betterThan(professorPreferred),
          "score comparison favors professor over lecturer for conflicting preferences");

    // A higher rank cannot be outweighed by arbitrarily large lower-rank costs.
    for (std::size_t rank = 0; rank + 1 < DESIGNATION_COUNT; ++rank)
    {
        PreferencePenalty better;
        PreferencePenalty worse;
        better.byDesignation[rank + 1] = 1000000;
        better.nonpreferredDays = 1000000;
        worse.byDesignation[rank] = 1;
        worse.nonpreferredDays = 1;
        check(better.total() > worse.total() && better.betterThan(worse) &&
                  !worse.betterThan(better),
              "strict priority holds between adjacent ranks " + std::to_string(rank + 1) +
                  " and " + std::to_string(rank + 2));
    }
    PreferencePenalty lowerRankA;
    PreferencePenalty lowerRankB;
    lowerRankA.byDesignation = {5, 5, 5, 0};
    lowerRankB.byDesignation = {5, 5, 5, 1};
    check(lowerRankA.betterThan(lowerRankB) && !lowerRankB.betterThan(lowerRankA),
          "lecturer score decides when all higher designation scores are equal");
    check(!ranked.betterThan(ranked), "equal hierarchy scores never count as strictly better");

    invalid = preferred;
    invalid.preferences[0].designation = static_cast<TeacherDesignation>(99);
    check(rejectsScore(invalid, sunday), "unknown teacher designation is rejected");
    blocked.preferences[0].designation = TeacherDesignation::Professor;
    check(!validate(blocked, sunday) && rejectsScore(blocked, sunday),
          "professor priority cannot override hard teacher unavailability");
    check(rejectsScore(competition, {{0, 0}, {0, 0}}),
          "designation priority cannot legitimize a room or group clash");

    const ScheduleResult rankScored = SchedulingService{}.generate(competition);
    check(rankScored.found && validate(competition, rankScored.placements) &&
              rankScored.placements[0].slot == 0 &&
              rankScored.preferencePenalty.byDesignation ==
                  scoreTimetable(competition, rankScored.placements).byDesignation,
          "service returns designation scores without changing first-valid search");

    return count;
}

} // namespace timetablex
