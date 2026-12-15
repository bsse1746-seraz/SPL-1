#include "ValidationTests.hpp"

#include "timetablex/app/SchedulingService.hpp"
#include "timetablex/core/SchedulingRules.hpp"
#include "timetablex/core/Validator.hpp"
#include "timetablex/data/DemoData.hpp"
#include "timetablex/io/TimetableCsv.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace timetablex
{
namespace
{

// Create our own scratch directory without overwriting any existing file.
class TestDirectory
{
public:
    TestDirectory()
    {
        const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
        for (int i = 0; i < 100; ++i)
        {
            const auto candidate = std::filesystem::temp_directory_path() /
                ("timetablex-test-" + std::to_string(nonce) + "-" + std::to_string(i));
            if (std::filesystem::create_directory(candidate))
            {
                path_ = candidate;
                return;
            }
        }
        throw std::runtime_error("Cannot create isolated export test directory");
    }

    ~TestDirectory()
    {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }

    std::string file(const std::string &name) const { return (path_ / name).string(); }

private:
    std::filesystem::path path_;
};

std::string readFile(const std::string &path)
{
    std::ifstream input(path, std::ios::binary);
    if (!input)
        throw std::runtime_error("Cannot read export test output");
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

} // namespace

int runValidationTests()
{
    int count = 0;
    auto check = [&](bool passed, const std::string &name)
    {
        if (!passed)
            throw std::runtime_error("FAILED: " + name);
        std::cout << "PASS: " << name << '\n';
        ++count;
    };

    const SchedulingService service;
    Problem base = makeDemoResources();
    base.sessions = {{"Theory", 0, 0, 2, false}};
    const std::vector<Placement> validPlacement = {{0, 0}};
    auto rejects = [](const auto &operation)
    {
        try { operation(); }
        catch (const std::invalid_argument &) { return true; }
        return false;
    };
    auto rejectedProblem = [&](const Problem &problem, const std::string &description)
    {
        Scheduler legacy(problem);
        check(rejects([&] { validateProblem(problem); }) &&
                  rejects([&] { (void)service.generate(problem); }) &&
                  rejects([&] { (void)service.optimize(problem); }) &&
                  !legacy.generate() && legacy.attemptCount() == 0 &&
                  !validate(problem, validPlacement),
              description);
    };

    Problem bad = base;
    bad.sessions.clear();
    rejectedProblem(bad, "empty problem cannot report a successful empty timetable");
    bad = base; bad.teacherNames.clear();
    rejectedProblem(bad, "missing teacher inventory rejected before search");
    bad = base; bad.groups.clear();
    rejectedProblem(bad, "missing group inventory rejected before search");
    bad = base; bad.rooms.clear();
    rejectedProblem(bad, "missing room inventory rejected before search");
    bad = base; bad.available.pop_back();
    rejectedProblem(bad, "missing availability row rejected");
    bad = base; bad.available.push_back(bad.available[0]);
    rejectedProblem(bad, "extra availability row rejected");
    bad = base; bad.available[0].pop_back();
    rejectedProblem(bad, "short availability row rejected");
    bad = base; bad.available[0].push_back(true);
    rejectedProblem(bad, "oversized availability row rejected");
    bad = base; bad.teacherNames[0] = " \t";
    rejectedProblem(bad, "blank teacher name rejected");
    bad = base; bad.rooms[0].capacity = 0;
    rejectedProblem(bad, "zero-capacity room rejected even with alternative room");
    bad = base; bad.rooms[0].type = static_cast<RoomType>(99);
    rejectedProblem(bad, "unknown room type rejected");
    bad = base; bad.rooms[0].name.clear();
    rejectedProblem(bad, "blank room name rejected");
    bad = base; bad.groups[1].size = -1;
    rejectedProblem(bad, "invalid unused group is rejected");
    bad = base; bad.groups[0].name = " ";
    rejectedProblem(bad, "blank group name rejected");
    bad = base; bad.sessions[0].teacher = -1;
    rejectedProblem(bad, "negative session teacher ID rejected");
    bad = base; bad.sessions[0].teacher = static_cast<int>(base.teacherNames.size());
    rejectedProblem(bad, "out-of-range session teacher ID rejected");
    bad = base; bad.sessions[0].batch = -1;
    rejectedProblem(bad, "negative session group ID rejected");
    bad = base; bad.sessions[0].batch = static_cast<int>(base.groups.size());
    rejectedProblem(bad, "out-of-range session group ID rejected");
    bad = base; bad.sessions[0].course = " ";
    rejectedProblem(bad, "blank session course rejected");
    bad = base; bad.sessions[0].durationUnits = 0;
    rejectedProblem(bad, "zero-length session rejected");
    bad = base; bad.sessions[0].durationUnits = std::numeric_limits<int>::max();
    rejectedProblem(bad, "extreme session duration rejected safely");

    const Problem credits = makeDemoProblem();
    const ScheduleResult complete = service.generate(credits);
    auto rejectedCredits = [&](Problem problem, const std::string &description)
    {
        check(rejects([&] { validateProblem(problem); }) &&
                  rejects([&] { (void)service.generate(problem); }) &&
                  rejects([&] { (void)service.optimize(problem); }) &&
                  !validate(problem, complete.placements),
              description);
    };
    bad = credits; bad.sessions.pop_back();
    rejectedCredits(bad, "missing required credit session rejected");
    bad = credits; bad.sessions.push_back(bad.sessions[0]);
    rejectedCredits(bad, "extra session beyond credit requirement rejected");
    bad = credits; bad.sessions.back() = bad.sessions[0];
    rejectedCredits(bad, "duplicate cannot replace a different required session");
    bad = credits; bad.sessions[0].teacher = 1;
    rejectedCredits(bad, "changing fixed course instructor is rejected");
    bad = credits; bad.sessions[0].batch = 1;
    rejectedCredits(bad, "changing required course batch is rejected");
    bad = credits; bad.sessions[0].durationUnits = 3;
    rejectedCredits(bad, "changing session duration violates course requirements");
    bad = credits; bad.sessions[0].isLab = true;
    rejectedCredits(bad, "changing session type violates course requirements");
    bad = credits; bad.courses[0].theoryPatternMinutes = {60};
    rejectedCredits(bad, "invalid credit pattern rejected at service boundary");
    bad = credits; bad.courses[0].course = " ";
    rejectedCredits(bad, "blank course requirement rejected");
    Problem reordered = credits;
    std::swap(reordered.sessions.front(), reordered.sessions.back());
    const ScheduleResult reorderedResult = service.generate(reordered);
    check(reorderedResult.found && validate(reordered, reorderedResult.placements),
          "reordering required sessions preserves the course multiset");

    for (const Placement &badPlacement : std::vector<Placement>{
             {-1, 0}, {SLOTS_PER_WEEK, 0}, {0, -1},
             {0, static_cast<int>(base.rooms.size())}})
        check(!validate(base, {badPlacement}),
              "invalid placement index rejected: slot " + std::to_string(badPlacement.slot) +
                  ", room " + std::to_string(badPlacement.room));

    Problem impossible = base;
    impossible.available[0].assign(SLOTS_PER_WEEK, false);
    const ScheduleResult blocked = service.generate(impossible);
    check(!blocked.found && blocked.attempts > 0 &&
              service.optimize(impossible).optimization.status == OptimizationStatus::Infeasible,
          "well-formed unavailable teacher is infeasible, not malformed input");

    Problem overloaded = base;
    overloaded.sessions.push_back({"Other", 1, 0, 2, false});
    for (int teacher = 0; teacher < 2; ++teacher)
    {
        overloaded.available[teacher].assign(SLOTS_PER_WEEK, false);
        overloaded.available[teacher][0] = overloaded.available[teacher][1] = true;
    }
    const ScheduleResult clash = service.optimize(overloaded);
    check(!clash.found && clash.optimization.status == OptimizationStatus::Infeasible &&
              clash.backtracks > 0,
          "individually feasible sessions can jointly be infeasible due to group clash");

    Problem contradictory = base;
    contradictory.preferences.resize(base.teacherNames.size());
    contradictory.preferences[0].preferredDays = {0};
    contradictory.preferences[0].requestedDaysOff = {0};
    contradictory.available[0].assign(SLOTS_PER_WEEK, false);
    contradictory.available[0][0] = contradictory.available[0][1] = true;
    const ScheduleResult contradiction = service.optimize(contradictory);
    check(contradiction.found && validate(contradictory, contradiction.placements) &&
              contradiction.preferencePenalty.total() == 15 &&
              contradiction.optimization.status == OptimizationStatus::Optimal,
          "contradictory soft day preferences remain feasible with additive penalty");
    contradictory.preferences[0].preferredTimeRanges = {{2, 4}};
    contradictory.penaltyWeights.requestedDayOff = std::numeric_limits<int>::max();
    contradictory.penaltyWeights.nonpreferredUnit = std::numeric_limits<int>::max();
    const ScheduleResult largeCost = service.optimize(contradictory);
    check(largeCost.found &&
              largeCost.preferencePenalty.total() == 3LL * std::numeric_limits<int>::max(),
          "large valid preference weights accumulate in wide integers");

    const std::string header =
        "course,teacher_id,batch_id,theory_half_credits,lab_half_credits,"
        "theory_pattern_minutes,lab_pattern_minutes\n";
    auto rejectsCsv = [&](const std::string &row)
    {
        std::istringstream input(header + row);
        return rejects([&] { (void)loadCoursesCSV(input); });
    };
    check(rejectsCsv("A,999999999999999999999,0,2,0,60,\n"),
          "CSV integer overflow rejected");
    check(rejectsCsv("A,-1,0,2,0,60,\n"), "negative CSV identifier rejected");
    check(rejectsCsv("A,0,0,2,0,60;;60,\n"), "empty interior pattern token rejected");
    check(rejectsCsv("A,0,0,2,0,60,extra,\n"), "extra CSV column rejected");

    TestDirectory scratch;
    const std::string output = scratch.file("export.csv");
    check(exportCSV(base, validPlacement, output), "valid timetable exports to isolated CSV");
    const std::string existing = readFile(output);
    check(existing.find("Theory") != std::string::npos,
          "CSV export contains scheduled course");
    check(!exportCSV(base, {{0, 99}}, output) && readFile(output) == existing,
          "invalid placement cannot overwrite existing CSV");
    check(!exportCSV(base, {}, output) && readFile(output) == existing,
          "incomplete timetable cannot overwrite existing CSV");
    check(!exportCSV(base, validPlacement, scratch.file("missing/export.csv")),
          "export reports unavailable output path");

    return count;
}

} // namespace timetablex
