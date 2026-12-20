#pragma once

#include "timetablex/core/PreferenceScorer.hpp"

namespace timetablex
{

struct MakeupOption
{
    Placement replacement;
    PreferencePenalty penalty;
};

// Operates on one complete, valid weekly timetable. A makeup replaces one
// occurrence, keeps every other placement fixed, and starts after its old end.
class MakeupService
{
public:
    std::vector<MakeupOption> suggest(const Problem &problem,
                                    const std::vector<Placement> &published,
                                    std::size_t sessionIndex) const;

    // Revalidates the chosen option. Returns a new timetable, never mutates input.
    std::vector<Placement> confirm(const Problem &problem,
                                   const std::vector<Placement> &published,
                                   std::size_t sessionIndex,
                                   Placement replacement) const;
};

} // namespace timetablex
