#include "timetablex/app/SchedulingService.hpp"

#include "timetablex/core/Scheduler.hpp"
#include "timetablex/core/Validator.hpp"

#include <stdexcept>

namespace timetablex
{

ScheduleResult SchedulingService::generate(const Problem &problem, SearchMode mode) const
{
    validateProblem(problem);
    validateTeacherPreferences(problem);
    Scheduler scheduler(problem);
    if (!scheduler.generate(mode))
        return {false, {}, scheduler.attemptCount(), scheduler.backtrackCount(), {}, {},
                scheduler.searchStatistics()};

    if (!validate(problem, scheduler.placements()))
        throw std::runtime_error("Internal validation failed.");

    return {true, scheduler.placements(), scheduler.attemptCount(), scheduler.backtrackCount(),
            scoreTimetable(problem, scheduler.placements()), {}, scheduler.searchStatistics()};
}

ScheduleResult SchedulingService::optimize(const Problem &problem,
                                           long long maxImprovementAttempts, SearchMode mode) const
{
    Scheduler scheduler(problem);
    const OptimizationReport report = scheduler.generateOptimized(maxImprovementAttempts, mode);
    if (report.status == OptimizationStatus::Infeasible)
        return {false, {}, scheduler.attemptCount(), scheduler.backtrackCount(), {}, report, scheduler.searchStatistics()};

    if (!validate(problem, scheduler.placements()))
        throw std::runtime_error("Internal validation failed after optimization.");
    const PreferencePenalty finalPenalty = scoreTimetable(problem, scheduler.placements());
    if (report.firstPenalty.betterThan(finalPenalty))
        throw std::runtime_error("Optimization returned a worse hierarchy score.");

    return {true, scheduler.placements(), scheduler.attemptCount(), scheduler.backtrackCount(),
            finalPenalty, report, scheduler.searchStatistics()};
}

} // namespace timetablex
