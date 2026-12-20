#pragma once

#include "timetablex/models/Problem.hpp"
#include "timetablex/core/Scheduler.hpp"

namespace timetablex
{

struct ScheduleResult
{
    bool found = false;
    std::vector<Placement> placements;
    long long attempts = 0;
    long long backtracks = 0;
    PreferencePenalty preferencePenalty{};
    OptimizationReport optimization{};
    SearchStatistics search{};
};

class SchedulingService
{
public:
    // Requires a prepared problem. A successful result has passed independent validation.
    ScheduleResult generate(const Problem &problem, SearchMode mode = SearchMode::InputOrder) const;
    ScheduleResult optimize(const Problem &problem,
                            long long maxImprovementAttempts = DEFAULT_IMPROVEMENT_ATTEMPTS,
                            SearchMode mode = SearchMode::InputOrder) const;
};

} // namespace timetablex
