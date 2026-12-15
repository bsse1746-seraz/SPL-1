#include "timetablex/core/Scheduler.hpp"

#include "timetablex/core/SchedulingRules.hpp"
#include "timetablex/core/Validator.hpp"

#include <stdexcept>

#include <cstddef>

namespace timetablex
{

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

        const Session &other = problem_.sessions[j];
        int otherStart = placements_[j].slot % UNITS_PER_DAY;
        if (intervalsOverlap(start, s.durationUnits,
                             otherStart, other.durationUnits) &&
            (s.teacher == other.teacher ||
             s.batch == other.batch ||
             room == placements_[j].room))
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

            placements_[i] = {slot, room}; // Choose a placement.
            if (search(i + 1))
                return true;
            placements_[i] = {-1, -1}; // Undo and try another placement.
            ++backtracks_;
        }
    }
    return false;
}

bool Scheduler::generate()
{
    placements_.assign(problem_.sessions.size(), Placement{});
    attempts_ = backtracks_ = 0;
    try
    {
        validateProblem(problem_);
    }
    catch (const std::invalid_argument &)
    {
        return false; // Legacy boolean API: malformed input cannot yield a timetable.
    }
    return search(0);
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

OptimizationReport Scheduler::generateOptimized(long long maxImprovementAttempts)
{
    if (maxImprovementAttempts < 0)
        throw std::invalid_argument("Improvement attempt limit must be nonnegative");
    validateProblem(problem_);
    validateTeacherPreferences(problem_);
    if (!generate())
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
