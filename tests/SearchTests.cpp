#include "SearchTests.hpp"

#include "timetablex/app/SchedulingService.hpp"
#include "timetablex/core/SchedulingRules.hpp"
#include "timetablex/core/Validator.hpp"
#include "timetablex/data/DemoData.hpp"

#include <iostream>
#include <stdexcept>

namespace timetablex
{
namespace
{

Problem domainFixture()
{
    Problem p;
    p.rooms = {{"Test room", 40, RoomType::Classroom}};
    p.groups = {{"Test batch", 30}};
    p.teacherNames = {"A", "B", "C"};
    p.sessions = {{"A", 0, 0, 2, false}, {"B", 1, 0, 2, false}, {"C", 2, 0, 2, false}};
    p.available.assign(3, std::vector<bool>(SLOTS_PER_WEEK, false));
    return p;
}

void allow(Problem &p, int teacher, int slot)
{
    p.available[teacher][slot] = p.available[teacher][slot + 1] = true;
}

} // namespace

int runSearchTests()
{
    int count = 0;
    auto check = [&](bool passed, const std::string &name)
    {
        if (!passed)
            throw std::runtime_error("FAILED: " + name);
        std::cout << "PASS: " << name << '\n';
        ++count;
    };
    constexpr auto heuristic = SearchMode::MRVForwardChecking;
    const SchedulingService service;
    const Problem stress = makeSearchStressProblem();
    const auto plain = service.generate(stress);
    const auto fast = service.generate(stress, heuristic);
    check(plain.found && fast.found && validate(stress, plain.placements) &&
              validate(stress, fast.placements),
          "both feasibility search modes return independently valid schedules");
    check(plain.backtracks > 0 && fast.backtracks == 0 &&
              fast.search.placementsTried < plain.search.placementsTried,
          "MRV selects constrained sessions before flexible sessions");
    check(fast.attempts == fast.search.initialDomainChecks + fast.search.forwardChecks &&
              fast.search.initialDomainChecks == 6 * SLOTS_PER_WEEK &&
              fast.search.prunedValues > 0 && fast.attempts < plain.attempts,
          "constrained-order fixture reduces checks including all domain work");
    check(plain.search.mode == SearchMode::InputOrder &&
              plain.search.initialDomainChecks == 0 && plain.search.forwardChecks == 0,
          "baseline mode retains original counter semantics");

    // All three domains initially have two values. The first choice for A
    // forces B and C into the same slot. Failure must undo every deletion
    // on that branch so A can move and B/C can use their original values.
    Problem restore = domainFixture();
    allow(restore, 0, 0); allow(restore, 0, 4);
    allow(restore, 1, 0); allow(restore, 1, UNITS_PER_DAY);
    allow(restore, 2, 0); allow(restore, 2, UNITS_PER_DAY);
    const auto recovered = service.generate(restore, heuristic);
    check(recovered.found && validate(restore, recovered.placements) &&
              recovered.placements[0].slot == 4 && recovered.backtracks > 0 &&
              recovered.search.emptyDomains > 0,
          "forward checking restores pruned values after a failed branch");
    check(recovered.placements[1].slot != recovered.placements[2].slot,
          "restored domains never permit overlapping group assignments");

    Problem impossible = restore;
    impossible.available[0].assign(SLOTS_PER_WEEK, false);
    allow(impossible, 0, 0); allow(impossible, 0, UNITS_PER_DAY);
    const auto dead = service.generate(impossible, heuristic);
    check(!dead.found && dead.search.emptyDomains > 0 && dead.backtracks > 0,
          "jointly infeasible domains detected without false success");
    impossible.available[2].assign(SLOTS_PER_WEEK, false);
    const auto empty = service.generate(impossible, heuristic);
    check(!empty.found && empty.search.placementsTried == 0 && empty.search.emptyDomains == 1,
          "initial empty domain rejects infeasibility before recursion");

    // Isolate each shared resource rather than relying only on the group clash.
    Problem isolated = domainFixture();
    isolated.sessions.resize(2);
    isolated.groups.push_back({"Second batch", 20});
    isolated.sessions[1].batch = 1;
    allow(isolated, 0, 0); allow(isolated, 1, 0);
    check(!service.generate(isolated, heuristic).found,
          "forward checking detects a room clash across independent batches and teachers");
    isolated.rooms.push_back({"Second room", 30, RoomType::Classroom});
    const auto parallel = service.generate(isolated, heuristic);
    check(parallel.found && validate(isolated, parallel.placements) &&
              parallel.placements[0].room != parallel.placements[1].room,
          "MRV permits simultaneous independent sessions in separate rooms");
    isolated.sessions[1].teacher = 0;
    check(!service.generate(isolated, heuristic).found,
          "forward checking detects a shared teacher across different batches and rooms");
    isolated.sessions[1].teacher = 1;
    isolated.sessions[0].durationUnits = 3;
    isolated.available[0][2] = true;
    isolated.available[1].assign(SLOTS_PER_WEEK, false);
    allow(isolated, 1, 2);
    isolated.rooms.resize(1);
    check(!service.generate(isolated, heuristic).found,
          "forward checking detects partial overlap of variable-duration sessions");

    Problem malformed = restore;
    malformed.available.pop_back();
    bool rejected = false;
    try { (void)service.generate(malformed, heuristic); }
    catch (const std::invalid_argument &) { rejected = true; }
    check(rejected, "MRV service rejects malformed problem before searching");

    Problem demo = makeDemoProblem();
    const auto originalBest = service.optimize(demo);
    const auto mrvBest = service.optimize(demo, DEFAULT_IMPROVEMENT_ATTEMPTS, heuristic);
    check(mrvBest.found && validate(demo, mrvBest.placements) &&
              mrvBest.optimization.status == OptimizationStatus::Optimal &&
              mrvBest.preferencePenalty.byDesignation == originalBest.preferencePenalty.byDesignation,
          "heuristic feasibility integrates with unchanged hierarchy optimizer");
    check(!mrvBest.optimization.firstPenalty.betterThan(mrvBest.preferencePenalty) &&
              mrvBest.search.mode == heuristic,
          "heuristic optimization never worsens its initial hierarchy score");
    const auto limited = service.optimize(demo, 0, heuristic);
    check(limited.found && validate(demo, limited.placements) &&
              limited.optimization.attempts == 0 &&
              limited.preferencePenalty.byDesignation == limited.optimization.firstPenalty.byDesignation,
          "zero optimization budget retains the valid MRV incumbent");

    // Enumerate 343 nonempty availability-mask combinations. Independent
    // exhaustive oracle tries all allowed time values, including clashes.
    const int slots[3] = {0, 4, UNITS_PER_DAY};
    int checked = 0;
    bool equivalent = true;
    for (int a = 1; a < 8; ++a)
        for (int b = 1; b < 8; ++b)
            for (int c = 1; c < 8; ++c)
            {
                Problem p = domainFixture();
                const int masks[3] = {a, b, c};
                for (int teacher = 0; teacher < 3; ++teacher)
                    for (int bit = 0; bit < 3; ++bit)
                        if (masks[teacher] & (1 << bit))
                            allow(p, teacher, slots[bit]);

                bool oracle = false;
                for (int x : slots)
                    for (int y : slots)
                        for (int z : slots)
                            if (validate(p, {{x, 0}, {y, 0}, {z, 0}}))
                                oracle = true;

                const auto baseline = service.generate(p);
                const auto mrv = service.generate(p, heuristic);
                equivalent = equivalent && baseline.found == oracle && mrv.found == oracle &&
                    (!baseline.found || validate(p, baseline.placements)) &&
                    (!mrv.found || validate(p, mrv.placements));
                ++checked;
            }
    check(checked == 343 && equivalent,
          "both modes match exhaustive oracle across 343 availability configurations");

    Scheduler reused(restore);
    check(reused.generate(heuristic) && validate(restore, reused.placements()) &&
              reused.generate() && reused.searchStatistics().forwardChecks == 0 &&
              validate(restore, reused.placements()) &&
              reused.generate(heuristic) && validate(restore, reused.placements()),
          "scheduler resets domains and statistics between repeated runs");
    return count;
}

} // namespace timetablex
