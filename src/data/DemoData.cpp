#include "timetablex/data/DemoData.hpp"

#include "timetablex/core/SchedulingRules.hpp"
#include "timetablex/core/SessionGenerator.hpp"
#include "timetablex/io/TimetableCsv.hpp"

#include <fstream>
#include <stdexcept>

namespace timetablex
{

Problem makeDemoResources()
{
    Problem problem;
    problem.teacherNames = {"Teacher A", "Teacher B", "Teacher C"};
    problem.rooms = {
        {"Room-101", 40, RoomType::ComputerLab},
        {"Room-102", 30, RoomType::Classroom}
    };
    problem.groups = {
        {"BSSE-17", 32},
        {"BSSE-18", 26}
    };
    problem.available.assign(problem.teacherNames.size(), std::vector<bool>(SLOTS_PER_WEEK, true));
    return problem;
}

Problem makeDemoProblem()
{
    Problem p = makeDemoResources();
    // Same nine sessions as M1, now DERIVED from course requirements.
    // Each vector contains approved per-session lengths, in minutes.
    p.courses = {
        {"C++", 0, 0, 4, 2, {60, 60}, {120}},
        {"Math", 1, 0, 4, 0, {60, 60}, {}},
        {"Algorithms", 0, 1, 4, 0, {60, 60}, {}},
        {"English", 2, 1, 4, 0, {60, 60}, {}}
    };
    p.sessions = generateRequiredSessions(p);
    p.available[0][0] = false; // Teacher A unavailable Sunday 09:00-09:30.
    p.preferences.resize(p.teacherNames.size());
    // Illustrative designations, not actual IIT-DU faculty data.
    p.preferences[0].designation = TeacherDesignation::Professor;
    p.preferences[1].designation = TeacherDesignation::AssistantProfessor;
    p.preferences[2].designation = TeacherDesignation::Lecturer;
    p.preferences[0].preferredDays = {1, 3}; // Monday and Wednesday.
    p.preferences[0].preferredTimeRanges = {{0, 4}}; // 09:00-11:00.
    p.preferences[0].requestedDaysOff = {4}; // Thursday.
    return p;
}

// Synthetic constrained-order fixture: three flexible sessions precede three
// restricted sessions. Every session shares one batch and one room.
Problem makeSearchStressProblem()
{
    Problem p;
    p.rooms = {{"Stress classroom", 40, RoomType::Classroom}};
    p.groups = {{"Stress batch", 30}};
    const std::vector<int> starts = {0, 2, 4, 6, UNITS_PER_DAY, UNITS_PER_DAY + 2};
    for (int i = 0; i < 6; ++i)
    {
        p.teacherNames.push_back("Stress teacher " + std::to_string(i + 1));
        p.sessions.push_back({"Stress course " + std::to_string(i + 1), i, 0, 2, false});
        p.available.emplace_back(SLOTS_PER_WEEK, false);
        if (i < 3)
        {
            for (int start : starts)
                p.available[i][start] = p.available[i][start + 1] = true;
        }
        else
        {
            const int start = starts[i - 3];
            p.available[i][start] = p.available[i][start + 1] = true;
        }
    }
    return p;
}

// External courses use the SAME fixed-teacher CSP solver as built-in courses.
// Teacher availability is all true for now; an availability input file is a later milestone.
Problem loadDemoProblem(const std::string &path)
{
    std::ifstream input(path);
    if (!input)
        throw std::runtime_error("Cannot open course CSV: " + path);
    Problem p = makeDemoResources();
    p.courses = loadCoursesCSV(input);
    p.sessions = generateRequiredSessions(p);
    return p;
}

} // namespace timetablex
