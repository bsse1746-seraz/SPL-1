#include "Console.hpp"

#include "SelfTests.hpp"

#include "timetablex/app/SchedulingService.hpp"
#include "timetablex/core/SchedulingRules.hpp"
#include "timetablex/data/DemoData.hpp"
#include "timetablex/io/TimetableCsv.hpp"
#include "timetablex/io/DepartmentCsv.hpp"

#include <cstddef>
#include <exception>
#include <iomanip>
#include <iostream>
#include <string>
#include <stdexcept>
#include <vector>

namespace timetablex
{

using std::cerr;
using std::cin;
using std::cout;
using std::exception;
using std::getline;
using std::left;
using std::setw;
using std::size_t;
using std::string;
using std::to_string;
using std::vector;

namespace
{

string creditLabel(int halfCredits)
{
    return to_string(halfCredits / 2) + (halfCredits % 2 ? ".5" : ".0");
}

void showInput(const Problem &p, bool externalData = false, bool department = false)
{
    cout << "\nINPUT: " << p.sessions.size() << " sessions, "
         << p.teacherNames.size() << " teachers, " << p.groups.size()
         << " groups, " << p.rooms.size() << " rooms.\n";
    cout << "Room inventory (capacity and lab suitability enforced):\n";
    for (const Room &r : p.rooms)
        cout << "  " << r.name << " | " << roomTypeName(r.type)
             << " | capacity " << r.capacity << "\n";
    cout << "Student group sizes:\n";
    for (const StudentGroup &g : p.groups)
        cout << "  " << g.name << " | " << g.size << " students\n";
    cout << "Theory 09:00-13:00 | Break 13:00-14:00 | Lab 14:00-17:00.\n";
    if (!p.courses.empty())
    {
        cout << "Credit policy (DEMO): theory " << p.policy.theoryMinutesPerCredit
             << " min/credit; lab " << p.policy.labMinutesPerCredit << " min/credit.\n";
        cout << "Course requirements (teacher assignments are fixed):\n";
        for (const CourseRequirement &c : p.courses)
            cout << "  " << c.course << ": theory " << creditLabel(c.theoryHalfCredits)
                 << " + lab " << creditLabel(c.labHalfCredits)
                 << " credits | " << p.teacherNames[c.teacher] << " | " << p.groups[c.batch].name << '\n';
        cout << "Generated weekly sessions:\n";
    }
    for (size_t i = 0; i < p.sessions.size(); ++i)
    {
        const Session &s = p.sessions[i];
        cout << i + 1 << ". " << s.course
             << " | " << p.teacherNames[s.teacher]
             << " | " << p.groups[s.batch].name
             << " | " << (s.isLab ? "Lab" : "Theory")
             << " | " << s.durationUnits * MINUTES_PER_UNIT << " min\n";
    }
    if (department)
    {
        cout << "Department dataset: teacher availability and preferences loaded from CSV.\n";
        cout << "Soft weights: day " << p.penaltyWeights.nonpreferredDay
             << "/session, time " << p.penaltyWeights.nonpreferredUnit
             << "/half-hour, day off " << p.penaltyWeights.requestedDayOff << "/session.\n";
    }
    else if (externalData)
        cout << "File demo: teacher availability is unrestricted; no preferences supplied.\n";
    else
    {
        cout << "Teacher A unavailable Sunday 09:00-09:30.\n";
        cout << "Teacher A prefers Monday/Wednesday 09:00-11:00 and requests Thursday off.\n";
        cout << "Soft weights: day 5/session, time 2/half-hour, day off 15/session.\n";
    }
}

enum class View { All, Batch, Teacher, Room };

void show(const Problem &p, const vector<Placement> &a, View view = View::All,
          int index = -1)
{
    // Add enough space for names in arbitrary departmental input.
    int courseWidth = 15, teacherWidth = 13, batchWidth = 12;
    for (const Session &session : p.sessions)
        if (session.course.size() + 2 > static_cast<size_t>(courseWidth))
            courseWidth = static_cast<int>(session.course.size() + 2);
    for (const string &name : p.teacherNames)
        if (name.size() + 2 > static_cast<size_t>(teacherWidth))
            teacherWidth = static_cast<int>(name.size() + 2);
    for (const StudentGroup &group : p.groups)
        if (group.name.size() + 2 > static_cast<size_t>(batchWidth))
            batchWidth = static_cast<int>(group.name.size() + 2);

    cout << '\n' << left << setw(12) << "Day"
         << setw(15) << "Time" << setw(courseWidth) << "Course"
         << setw(10) << "Type" << setw(teacherWidth) << "Teacher"
         << setw(batchWidth) << "Batch" << "Room\n";

    for (int slot = 0; slot < SLOTS_PER_WEEK; ++slot)
        for (size_t i = 0; i < a.size(); ++i)
        {
            const Session &s = p.sessions[i];
            if (a[i].slot != slot ||
                (view == View::Batch && s.batch != index) ||
                (view == View::Teacher && s.teacher != index) ||
                (view == View::Room && a[i].room != index))
                continue;

            int start = slot % UNITS_PER_DAY;
            string timeRange = clockTime(start) + "-" + clockTime(start + s.durationUnits);
            cout << setw(12) << DAY_NAMES[slot / UNITS_PER_DAY]
                 << setw(15) << timeRange
                 << setw(courseWidth) << s.course
                 << setw(10) << (s.isLab ? "Lab" : "Theory")
                 << setw(teacherWidth) << p.teacherNames[s.teacher]
                 << setw(batchWidth) << p.groups[s.batch].name
                 << p.rooms[a[i].room].name << '\n';
        }
}

bool runSchedule(const Problem &p, bool optimize, long long improvementLimit,
                 bool department = false)
{
    const SchedulingService service;
    const ScheduleResult result = optimize ? service.optimize(p, improvementLimit)
                                           : service.generate(p);
    if (!result.found)
    {
        cout << "No valid timetable exists for these rules (search exhausted).\n";
        return false;
    }

    cout << "\nSUCCESS: all sessions assigned. Hard-constraint violations: 0.\n";
    show(p, result.placements);
    for (size_t i = 0; i < p.groups.size(); ++i)
    {
        cout << "\n" << p.groups[i].name << " view:\n";
        show(p, result.placements, View::Batch, static_cast<int>(i));
    }
    if (department)
    {
        for (size_t i = 0; i < p.teacherNames.size(); ++i)
        {
            cout << "\nTeacher view: " << p.teacherNames[i] << '\n';
            show(p, result.placements, View::Teacher, static_cast<int>(i));
        }
        for (size_t i = 0; i < p.rooms.size(); ++i)
        {
            cout << "\nRoom view: " << p.rooms[i].name << '\n';
            show(p, result.placements, View::Room, static_cast<int>(i));
        }
    }
    cout << "\nCandidate attempts: " << result.attempts
         << "; backtracks: " << result.backtracks << '\n';
    cout << "Soft preference penalty: " << result.preferencePenalty.total()
         << " (day " << result.preferencePenalty.nonpreferredDays
         << ", time " << result.preferencePenalty.nonpreferredTime
         << ", day off " << result.preferencePenalty.requestedDaysOff << ").\n";
    if (!p.preferences.empty())
    {
        cout << "Teacher designations:\n";
        for (size_t i = 0; i < p.teacherNames.size(); ++i)
            cout << "  " << p.teacherNames[i] << " | "
                 << designationName(p.preferences[i].designation) << '\n';
    }
    cout << "Designation penalties (highest to lowest priority):\n";
    for (size_t rank = 0; rank < DESIGNATION_COUNT; ++rank)
        cout << "  " << designationName(static_cast<TeacherDesignation>(rank))
             << ": " << result.preferencePenalty.byDesignation[rank] << '\n';
    if (optimize)
    {
        cout << "First valid penalty: " << result.optimization.firstPenalty.total() << '\n';
        cout << "Rank comparison (first -> selected):\n";
        for (size_t rank = 0; rank < DESIGNATION_COUNT; ++rank)
            cout << "  " << designationName(static_cast<TeacherDesignation>(rank))
                 << ": " << result.optimization.firstPenalty.byDesignation[rank]
                 << " -> " << result.preferencePenalty.byDesignation[rank] << '\n';
        cout << "Improvement attempts: " << result.optimization.attempts << " / "
             << improvementLimit << "; backtracks: " << result.optimization.backtracks << '\n';
        cout << "Optimization status: "
             << (result.optimization.status == OptimizationStatus::Optimal
                     ? "proven optimal hierarchy score."
                     : "attempt limit reached; best valid timetable retained, optimality unproven.")
             << '\n';
        cout << (result.preferencePenalty.betterThan(result.optimization.firstPenalty)
                     ? "Hierarchy score improved.\n"
                     : "First valid hierarchy score retained.\n");
    }
    else
        cout << "First valid timetable scored. Use --optimize to search for a better schedule.\n";
    cout << "Room capacity and computer-lab suitability are enforced.\n";
    // Keep the legacy export filename. Department mode has a separate output.
    const string path = department ? "department_timetable.csv" : "timetable.csv";
    const bool saved = exportCSV(p, result.placements, path);
    cout << (saved ? "Saved " + path + " in the working folder.\n"
                   : "Could not save " + path + ".\n");
    return saved;
}

void demo(bool impossible, const string &csvPath = "", bool optimize = false,
          long long improvementLimit = DEFAULT_IMPROVEMENT_ATTEMPTS)
{
    Problem p = csvPath.empty() ? makeDemoProblem() : loadDemoProblem(csvPath);
    showInput(p, !csvPath.empty());
    if (impossible)
    {
        p.available[0].assign(SLOTS_PER_WEEK, false);
        cout << "\nIMPOSSIBLE CASE: Teacher A is unavailable all week.\n";
    }
    (void)runSchedule(p, optimize, improvementLimit);
}

long long parseAttemptLimit(const string &token)
{
    if (token.empty() || token.find_first_not_of("0123456789") != string::npos)
        throw std::invalid_argument("Expected a nonnegative integer attempt limit");
    return std::stoll(token);
}

bool runDepartment(const string &directory, long long limit)
{
    const DepartmentDataset dataset = loadDepartmentDirectory(directory);
    showInput(dataset.problem, false, true);
    return runSchedule(dataset.problem, true, limit, true);
}

} // namespace

int runConsole(int argc, char *argv[])
{
    try
    {
        cout << "TIMETABLEX MINI | C++17 | SPL-1 prototype\n";
        if (argc > 1)
        {
            string arg = argv[1];
            if (arg == "--demo")
                demo(false);
            else if (arg == "--optimize" && (argc == 2 || argc == 3))
            {
                long long limit = DEFAULT_IMPROVEMENT_ATTEMPTS;
                if (argc == 3)
                    limit = parseAttemptLimit(argv[2]);
                demo(false, "", true, limit);
            }
            else if (arg == "--department" && (argc == 3 || argc == 4))
                return runDepartment(argv[2], argc == 4 ? parseAttemptLimit(argv[3])
                                                        : DEFAULT_IMPROVEMENT_ATTEMPTS) ? 0 : 1;
            else if (arg == "--impossible")
                demo(true);
            else if (arg == "--test")
                runSelfTests();
            else if (arg == "--demo-file" && argc == 3)
                demo(false, argv[2]);
            else
            {
                cerr << "Use --demo, --optimize [attempt-limit], --impossible, --test, or --demo-file <courses.csv>, or --department <directory> [attempt-limit].\n";
                return 1;
            }
            return 0;
        }
        string input;
        while (true)
        {
            cout << "\n1. Generate sample timetable\n2. Try impossible case\n3. Run checks\n4. Optimize sample timetable\n5. Load department dataset\n0. Exit\nChoice: ";
            if (!getline(cin, input) || input == "0")
                break;
            if (input == "1")
                demo(false);
            else if (input == "2")
                demo(true);
            else if (input == "3")
                runSelfTests();
            else if (input == "4")
                demo(false, "", true);
            else if (input == "5")
            {
                cout << "Dataset directory [data/department]: ";
                string path;
                if (!getline(cin, path))
                    break;
                (void)runDepartment(path.empty() ? "data/department" : path,
                                    DEFAULT_IMPROVEMENT_ATTEMPTS);
            }
            else
                cout << "Enter 0, 1, 2, 3, 4 or 5.\n";
        }
    }
    catch (const exception &e)
    {
        cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}

} // namespace timetablex
