#pragma once

#include "timetablex/core/PreferenceScorer.hpp"

namespace timetablex
{

enum class SearchMode { InputOrder, MRVForwardChecking };

struct SearchStatistics
{
    SearchMode mode = SearchMode::InputOrder;
    long long placementsTried = 0;
    long long initialDomainChecks = 0;
    long long forwardChecks = 0;
    long long prunedValues = 0;
    long long emptyDomains = 0;
};

enum class OptimizationStatus
{
    NotRequested,
    Optimal,       // All strictly better solutions excluded or lower bound reached.
    AttemptLimit,  // A feasible incumbent is retained, but optimality is unproven.
    Infeasible     // Original feasibility search exhausted.
};

inline constexpr long long DEFAULT_IMPROVEMENT_ATTEMPTS = 100000;

struct OptimizationReport
{
    OptimizationStatus status = OptimizationStatus::NotRequested;
    PreferencePenalty firstPenalty{};
    long long attempts = 0; // Additional candidate checks, not the baseline search.
    long long backtracks = 0; // Additional placements undone during improvement.
};

class Scheduler
{
public:
    explicit Scheduler(const Problem &problem) : problem_(problem) {}

    bool generate(SearchMode mode = SearchMode::InputOrder);
    // First run ordinary feasibility search, then bound the additional improvement search.
    // The original valid schedule is retained unless a strictly better schedule is found.
    OptimizationReport generateOptimized(long long maxImprovementAttempts,
                                         SearchMode mode = SearchMode::InputOrder);
    const std::vector<Placement> &placements() const { return placements_; }
    long long attemptCount() const { return attempts_; }
    long long backtrackCount() const { return backtracks_; }
    const SearchStatistics &searchStatistics() const { return statistics_; }

private:
    bool canPlace(int i, int slot, int room) const;
    bool search(int i);
    bool compatible(int first, Placement a, int second, Placement b) const;
    struct DomainSearch;
    bool searchMRV(DomainSearch &state, std::size_t assigned);
    bool generateMRV();
    struct ImprovementSearch;
    void improve(int i, const PreferencePenalty &partial, ImprovementSearch &state);

    const Problem &problem_;
    std::vector<Placement> placements_;
    long long attempts_ = 0;
    long long backtracks_ = 0;
    SearchStatistics statistics_{};
};

} // namespace timetablex
