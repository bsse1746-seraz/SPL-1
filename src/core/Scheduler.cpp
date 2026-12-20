#include "timetablex/core/Scheduler.hpp"

#include "timetablex/core/SchedulingRules.hpp"
#include "timetablex/core/Validator.hpp"

#include <stdexcept>

#include <cstddef>
#include <utility>

namespace timetablex
{

// Shared pairwise hard conflict predicate used by both search modes.
bool Scheduler::compatible(int first, Placement a, int second, Placement b) const
{
    if (a.slot / UNITS_PER_DAY != b.slot / UNITS_PER_DAY)
        return true;
    const Session &x = problem_.sessions[first];
    const Session &y = problem_.sessions[second];
    return !intervalsOverlap(a.slot % UNITS_PER_DAY, x.durationUnits,
                             b.slot % UNITS_PER_DAY, y.durationUnits) ||
           (x.teacher != y.teacher && x.batch != y.batch && a.room != b.room);
}

bool Scheduler::canPlace(int i, int slot, int room) const
{
    const Session &s = problem_.sessions[i];
    if (s.teacher < 0 || s.teacher >= static_cast<int>(problem_.available.size()) ||
        s.batch < 0 || s.batch >= static_cast<int>(problem_.groups.size()) ||
        room < 0 || room >= static_cast<int>(problem_.rooms.size()) ||
        slot < 0 || slot >= SLOTS_PER_WEEK)
        return false;

    // HARD: correct room type AND enough seats for the entire group.
    if (!roomSupportsSession(problem_.rooms[room], s) ||
        problem_.groups[s.batch].size <= 0 || problem_.rooms[room].capacity <= 0 ||
        problem_.groups[s.batch].size > problem_.rooms[room].capacity)
        return false;

    int day = slot / UNITS_PER_DAY;
    int start = slot % UNITS_PER_DAY;
    if (day < 0 || day >= DAYS_PER_WEEK ||
        !fitsAcademicWindow(start, s.durationUnits, s.isLab))
        return false;

    // Check the teacher's availability at every occupied half-hour unit.
    if (problem_.available[s.teacher].size() < static_cast<std::size_t>(SLOTS_PER_WEEK))
        return false;
    for (int u = 0; u < s.durationUnits; ++u)
        if (!problem_.available[s.teacher][slot + u])
            return false;

    // Compare intervals, not just their starting times.
    for (int j = 0; j < i; ++j)
    {
        if (placements_[j].slot < 0 || placements_[j].slot / UNITS_PER_DAY != day)
            continue;

        if (!compatible(i, {slot, room}, j, placements_[j]))
            return false;
    }
    return true;
}

bool Scheduler::search(int i)
{
    if (i == static_cast<int>(problem_.sessions.size()))
        return true;

    for (int slot = 0; slot < SLOTS_PER_WEEK; ++slot)
    {
        for (int room = 0; room < static_cast<int>(problem_.rooms.size()); ++room)
        {
            ++attempts_;
            if (!canPlace(i, slot, room))
                continue;

            ++statistics_.placementsTried;
            placements_[i] = {slot, room}; // Choose a placement.
            if (search(i + 1))
                return true;
            placements_[i] = {-1, -1}; // Undo and try another placement.
            ++backtracks_;
        }
    }
    return false;
}

// Static legal domains, dynamic active values, and a trail of removals.
// A value is deactivated only while it conflicts with an assigned session.
struct Scheduler::DomainSearch
{
    std::vector<std::vector<Placement>> domains;
    std::vector<std::vector<bool>> active;
    std::vector<std::size_t> remaining;
    std::vector<std::pair<int, std::size_t>> trail;
};

bool Scheduler::searchMRV(DomainSearch &state, std::size_t assigned)
{
    if (assigned == problem_.sessions.size())
        return true;

    // Minimum Remaining Values, with original session index as a stable tie-break.
    int chosen = -1;
    for (int i = 0; i < static_cast<int>(problem_.sessions.size()); ++i)
    {
        if (placements_[i].slot >= 0)
            continue;
        if (state.remaining[i] == 0)
        {
            ++statistics_.emptyDomains;
            return false;
        }
        if (chosen < 0 || state.remaining[i] < state.remaining[chosen])
            chosen = i;
    }

    for (std::size_t value = 0; value < state.domains[chosen].size(); ++value)
    {
        if (!state.active[chosen][value])
            continue;

        ++statistics_.placementsTried;
        const Placement choice = state.domains[chosen][value];
        placements_[chosen] = choice;
        const std::size_t checkpoint = state.trail.size();
        bool possible = true;

        // Forward checking removes values incompatible with this new assignment.
        // Earlier compatibility removals remain inactive until their own undo.
        for (int other = 0; other < static_cast<int>(problem_.sessions.size()); ++other)
        {
            if (placements_[other].slot >= 0)
                continue;
            for (std::size_t j = 0; j < state.domains[other].size(); ++j)
            {
                if (!state.active[other][j])
                    continue;
                ++attempts_;
                ++statistics_.forwardChecks;
                if (!compatible(chosen, choice, other, state.domains[other][j]))
                {
                    state.active[other][j] = false;
                    --state.remaining[other];
                    state.trail.emplace_back(other, j);
                    ++statistics_.prunedValues;
                }
            }
            if (state.remaining[other] == 0)
            {
                ++statistics_.emptyDomains;
                possible = false;
                break;
            }
        }
        if (possible && searchMRV(state, assigned + 1))
            return true;

        // Restore only values removed by this branch, not earlier assignments.
        while (state.trail.size() > checkpoint)
        {
            const auto removed = state.trail.back();
            state.trail.pop_back();
            state.active[removed.first][removed.second] = true;
            ++state.remaining[removed.first];
        }
        placements_[chosen] = Placement{};
        ++backtracks_;
    }
    return false;
}

bool Scheduler::generateMRV()
{
    DomainSearch state;
    const std::size_t n = problem_.sessions.size();
    state.domains.resize(n);
    state.active.resize(n);
    state.remaining.resize(n);

    // No sessions are assigned yet. canPlace therefore checks only unary rules.
    for (std::size_t i = 0; i < n; ++i)
    {
        for (int slot = 0; slot < SLOTS_PER_WEEK; ++slot)
            for (int room = 0; room < static_cast<int>(problem_.rooms.size()); ++room)
            {
                ++attempts_;
                ++statistics_.initialDomainChecks;
                if (canPlace(static_cast<int>(i), slot, room))
                    state.domains[i].push_back({slot, room});
            }
        state.remaining[i] = state.domains[i].size();
        state.active[i].assign(state.remaining[i], true);
        if (state.remaining[i] == 0)
        {
            ++statistics_.emptyDomains;
            return false;
        }
    }
    return searchMRV(state, 0);
}

bool Scheduler::generate(SearchMode mode)
{
    placements_.assign(problem_.sessions.size(), Placement{});
    attempts_ = backtracks_ = 0;
    statistics_ = SearchStatistics{};
    statistics_.mode = mode;
    if (mode != SearchMode::InputOrder && mode != SearchMode::MRVForwardChecking)
        throw std::invalid_argument("Unknown search mode");
    try
    {
        validateProblem(problem_);
    }
    catch (const std::invalid_argument &)
    {
        return false; // Legacy boolean API: malformed input cannot yield a timetable.
    }
    return mode == SearchMode::MRVForwardChecking ? generateMRV() : search(0);
}

// Candidate scores are independent of room and conflicts. The minimum for each
// remaining session is an optimistic lower bound, never an overestimate.
struct Scheduler::ImprovementSearch
{
    struct RankedSlot
    {
        int slot;
        PreferencePenalty penalty;
    };

    std::vector<std::vector<RankedSlot>> candidates;
    std::vector<PreferencePenalty> suffixMinimum;
    std::vector<Placement> bestPlacements;
    PreferencePenalty bestPenalty;
    long long limit;
    OptimizationReport report;
};

void Scheduler::improve(int i, const PreferencePenalty &partial, ImprovementSearch &state)
{
    PreferencePenalty bound = partial;
    bound += state.suffixMinimum[i];
    if (!bound.betterThan(state.bestPenalty))
        return; // This branch cannot strictly improve the incumbent.

    if (i == static_cast<int>(problem_.sessions.size()))
    {
        state.bestPlacements = placements_;
        state.bestPenalty = partial;
        return;
    }

    for (const ImprovementSearch::RankedSlot &candidate : state.candidates[i])
    {
        PreferencePenalty next = partial;
        next += candidate.penalty;
        PreferencePenalty nextBound = next;
        nextBound += state.suffixMinimum[i + 1];
        if (!nextBound.betterThan(state.bestPenalty))
            continue;

        for (int room = 0; room < static_cast<int>(problem_.rooms.size()); ++room)
        {
            // A new incumbent may already meet the node's lower bound.
            if (!bound.betterThan(state.bestPenalty))
                return;
            if (!nextBound.betterThan(state.bestPenalty))
                break;
            if (state.report.attempts >= state.limit)
            {
                state.report.status = OptimizationStatus::AttemptLimit;
                return;
            }
            ++state.report.attempts;
            if (!canPlace(i, candidate.slot, room))
                continue;
            placements_[i] = {candidate.slot, room};
            improve(i + 1, next, state);
            placements_[i] = Placement{};
            ++state.report.backtracks;
            if (state.report.status == OptimizationStatus::AttemptLimit)
                return;
        }
    }
}

OptimizationReport Scheduler::generateOptimized(long long maxImprovementAttempts, SearchMode mode)
{
    if (maxImprovementAttempts < 0)
        throw std::invalid_argument("Improvement attempt limit must be nonnegative");
    validateProblem(problem_);
    validateTeacherPreferences(problem_);
    if (!generate(mode))
    {
        OptimizationReport report;
        report.status = OptimizationStatus::Infeasible;
        return report;
    }

    ImprovementSearch state;
    state.bestPlacements = placements_;
    state.bestPenalty = scoreTimetable(problem_, placements_);
    state.limit = maxImprovementAttempts;
    state.report.firstPenalty = state.bestPenalty;
    state.report.status = OptimizationStatus::Optimal;
    // All penalties are nonnegative. Zero is already globally optimal.
    if (state.bestPenalty.total() == 0)
        return state.report;

    state.candidates.resize(problem_.sessions.size());
    state.suffixMinimum.resize(problem_.sessions.size() + 1);
    for (std::size_t i = 0; i < problem_.sessions.size(); ++i)
    {
        const Session &session = problem_.sessions[i];
        auto &slots = state.candidates[i];
        for (int slot = 0; slot < SLOTS_PER_WEEK; ++slot)
        {
            if (!fitsAcademicWindow(slot % UNITS_PER_DAY, session.durationUnits, session.isLab))
                continue;
            ImprovementSearch::RankedSlot candidate{
                slot, scoreSessionPreference(problem_, session, slot)};
            // Handwritten stable insertion: try cheaper slots first, retain time order on ties.
            slots.push_back(candidate);
            std::size_t j = slots.size() - 1;
            while (j > 0 && candidate.penalty.betterThan(slots[j - 1].penalty))
            {
                slots[j] = slots[j - 1];
                --j;
            }
            slots[j] = candidate;
        }
        // Feasibility already succeeded, so each session has at least one academic slot.
    }
    for (std::size_t i = problem_.sessions.size(); i > 0; --i)
    {
        state.suffixMinimum[i - 1] = state.suffixMinimum[i];
        state.suffixMinimum[i - 1] += state.candidates[i - 1].front().penalty;
    }

    placements_.assign(problem_.sessions.size(), Placement{});
    improve(0, PreferencePenalty{}, state);
    placements_ = state.bestPlacements;
    return state.report;
}

} // namespace timetablex
