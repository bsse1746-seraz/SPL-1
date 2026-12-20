#include "timetablex/app/MakeupService.hpp"

#include "timetablex/core/SchedulingRules.hpp"
#include "timetablex/core/Validator.hpp"

#include <stdexcept>

namespace timetablex
{
namespace
{
void checkRequest(const Problem &p, const std::vector<Placement> &published,
                  std::size_t index)
{
    if (!validate(p, published))
        throw std::invalid_argument("Published timetable is invalid.");
    validateTeacherPreferences(p);
    if (index >= p.sessions.size())
        throw std::invalid_argument("Unknown session index.");
}
}

std::vector<MakeupOption> MakeupService::suggest(const Problem &p,
                                               const std::vector<Placement> &published,
                                               std::size_t index) const
{
    checkRequest(p, published, index);
    std::vector<MakeupOption> options;
    std::vector<Placement> candidate = published;
    const Session &s = p.sessions[index];
    // No earlier or overlapping occurrence can compensate for a cancelled class.
    for (int slot = published[index].slot + s.durationUnits; slot < SLOTS_PER_WEEK; ++slot)
    {
        if (!fitsAcademicWindow(slot % UNITS_PER_DAY, s.durationUnits, s.isLab))
            continue;
        for (int room = 0; room < static_cast<int>(p.rooms.size()); ++room)
        {
            candidate[index] = {slot, room};
            if (!validate(p, candidate))
                continue;
            MakeupOption option{{slot, room}, scoreSessionPreference(p, s, slot)};
            // Stable insertion: lower preference cost first, then earlier slot/room.
            std::size_t pos = options.size();
            options.push_back(option);
            while (pos > 0 && option.penalty.betterThan(options[pos - 1].penalty))
            {
                options[pos] = options[pos - 1];
                --pos;
            }
            options[pos] = option;
        }
    }
    return options;
}

std::vector<Placement> MakeupService::confirm(const Problem &p,
                                              const std::vector<Placement> &published,
                                              std::size_t index, Placement replacement) const
{
    checkRequest(p, published, index);
    if (replacement.slot < published[index].slot + p.sessions[index].durationUnits)
        throw std::invalid_argument("Make-up must start after the cancelled occurrence ends.");
    auto revised = published;
    revised[index] = replacement;
    if (!validate(p, revised))
        throw std::invalid_argument("Make-up placement violates a hard constraint.");
    return revised;
}

} // namespace timetablex
