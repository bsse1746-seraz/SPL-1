#include "DepartmentTests.hpp"

#include "timetablex/app/SchedulingService.hpp"
#include "timetablex/core/SchedulingRules.hpp"
#include "timetablex/core/Validator.hpp"
#include "timetablex/io/DepartmentCsv.hpp"
#include "timetablex/io/TimetableCsv.hpp"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace timetablex
{
namespace
{

const std::string teacherHeader =
    "teacher_id,name,designation,preferred_days,preferred_times,requested_days_off,unavailable\n";
const std::string roomHeader = "room_id,name,type,capacity\n";
const std::string groupHeader = "batch_id,name,size\n";
const std::string courseHeader =
    "course,teacher_id,batch_id,theory_half_credits,lab_half_credits,"
    "theory_pattern_minutes,lab_pattern_minutes\n";

struct Fixture
{
    std::string teachers =
        teacherHeader +
        "T20,Demo Lecturer,Lecturer,Sunday,09:00-10:00,,\n"
        "T05,Demo Professor,Professor,Monday;Wednesday,09:00-11:00;14:00-16:00,"
        "Thursday,Sunday@09:00-09:30;Thursday@14:00-17:00\n"
        "T99,Demo Associate,Associate Professor,,,,\n"
        "T07,Demo Assistant,Assistant Professor,Tuesday,,,\n";
    std::string rooms = roomHeader + "R8,Lab,computer_lab,40\nR3,Classroom,classroom,30\n";
    std::string groups = groupHeader + "B18,Batch 18,32\nB19,Batch 19,26\nB20,Batch 20,25\n";
    std::string courses =
        courseHeader + "Programming,T05,B18,4,2,60;60,120\n"
        "Math,T20,B19,3,0,90,\nEnglish,T99,B20,2,0,60,\n"
        "Algorithms,T07,B20,2,0,60,\n";

    DepartmentDataset load() const
    {
        std::istringstream t(teachers), r(rooms), g(groups), c(courses);
        return loadDepartmentCSV(t, r, g, c);
    }
};

} // namespace

int runDepartmentTests()
{
    int count = 0;
    auto check = [&](bool passed, const std::string &name)
    {
        if (!passed)
            throw std::runtime_error("FAILED: " + name);
        std::cout << "PASS: " << name << '\n';
        ++count;
    };

    const Fixture fixture;
    const DepartmentDataset dataset = fixture.load();
    const Problem &p = dataset.problem;
    check(p.teacherNames.size() == 4 && p.groups.size() == 3 && p.rooms.size() == 2 &&
              p.courses.size() == 4 && p.sessions.size() == 6,
          "department loads arbitrary inventories and credit-derived sessions");
    check(dataset.teacherIds == std::vector<std::string>{"T20", "T05", "T99", "T07"} &&
              dataset.roomIds == std::vector<std::string>{"R8", "R3"} &&
              dataset.batchIds == std::vector<std::string>{"B18", "B19", "B20"},
          "external IDs remain aligned with internal resource indices");
    check(p.courses[0].teacher == 1 && p.courses[0].batch == 0 && p.courses[1].teacher == 0 &&
              p.sessions[2].isLab && p.sessions[2].durationUnits == 4,
          "external ID mapping preserves fixed instructors and two-hour lab credit");
    check(p.preferences[0].designation == TeacherDesignation::Lecturer &&
              p.preferences[1].designation == TeacherDesignation::Professor &&
              p.preferences[2].designation == TeacherDesignation::AssociateProfessor &&
              p.preferences[3].designation == TeacherDesignation::AssistantProfessor,
          "all four department designations are correctly imported");
    check(p.preferences[1].preferredDays == std::vector<int>{1, 3} &&
              p.preferences[1].preferredTimeRanges.size() == 2 &&
              p.preferences[1].preferredTimeRanges[1].startUnit == LAB_START_UNIT &&
              p.preferences[1].preferredTimeRanges[1].endUnit == 14 &&
              p.preferences[1].requestedDaysOff == std::vector<int>{4},
          "human-readable day and time preferences convert to model units");
    check(!p.available[1][0] && p.available[1][1] &&
              !p.available[1][4 * UNITS_PER_DAY + LAB_START_UNIT] &&
              !p.available[1][SLOTS_PER_WEEK - 1] &&
              p.available[1][4 * UNITS_PER_DAY + LAB_START_UNIT - 1] &&
              p.available[1].size() == SLOTS_PER_WEEK,
          "hard availability blocks apply to every occupied half hour only");
    check(p.available[2][0] && p.available[2][SLOTS_PER_WEEK - 1] &&
              p.preferences[2].preferredDays.empty() &&
              p.preferences[2].preferredTimeRanges.empty(),
          "empty optional preference and unavailability fields are unrestricted");
    const SchedulingService service;
    const ScheduleResult baseline = service.generate(p);
    const ScheduleResult result = service.optimize(p);
    check(result.found && validate(p, result.placements) &&
              result.preferencePenalty.betterThan(baseline.preferencePenalty),
          "department data drives hierarchy-aware optimization");
    check(p.rooms[result.placements[2].room].type == RoomType::ComputerLab &&
              p.rooms[result.placements[2].room].capacity >= p.groups[0].size,
          "department lab allocation preserves room suitability and capacity");

    Fixture reordered = fixture;
    reordered.teachers = teacherHeader +
        "T05,Demo Professor,Professor,,,,\n"
        "T07,Demo Assistant,Assistant Professor,,,,\n"
        "T99,Demo Associate,Associate Professor,,,,\n"
        "T20,Demo Lecturer,Lecturer,,,,\n";
    reordered.groups = groupHeader + "B20,Batch 20,25\nB19,Batch 19,26\nB18,Batch 18,32\n";
    const auto reorder = reordered.load();
    check(reorder.problem.teacherNames[reorder.problem.courses[0].teacher] == "Demo Professor" &&
              reorder.problem.groups[reorder.problem.courses[0].batch].name == "Batch 18" &&
              reorder.problem.teacherNames[reorder.problem.courses[1].teacher] == "Demo Lecturer",
          "reordering inventory rows does not change assigned teacher or batch");

    Fixture windows = fixture;
    auto windowsText = [](const std::string &text)
    {
        std::string converted = "\xEF\xBB\xBF";
        for (char c : text)
        {
            if (c == '\n')
                converted += '\r';
            converted += c;
        }
        return converted;
    };
    windows.teachers = windowsText(windows.teachers);
    windows.rooms = windowsText(windows.rooms);
    windows.groups = windowsText(windows.groups);
    windows.courses = windowsText(windows.courses);
    check(windows.load().problem.sessions.size() == p.sessions.size(),
          "department CSV accepts UTF-8 BOM and Windows CRLF");
    std::istringstream legacy(windowsText(courseHeader + "A,0,0,2,0,60,\n"));
    check(loadCoursesCSV(legacy).size() == 1, "legacy course CSV accepts UTF-8 BOM");

    auto rejects = [&](const Fixture &bad, const std::string &name, const std::string &diagnostic)
    {
        bool rejected = false;
        try { (void)bad.load(); }
        catch (const std::invalid_argument &e)
        {
            rejected = std::string(e.what()).find(diagnostic) != std::string::npos;
        }
        check(rejected, name);
    };

    Fixture bad = fixture;
    bad.teachers = "";
    rejects(bad, "missing teacher header rejected", "teachers.csv");
    bad = fixture; bad.rooms = roomHeader;
    rejects(bad, "empty room table rejected", "rooms.csv: no data rows");
    bad = fixture; bad.groups = "wrong,header\n";
    rejects(bad, "incorrect group header rejected", "groups.csv");
    bad = fixture; bad.courses = courseHeader;
    rejects(bad, "empty department course table rejected", "courses.csv");
    bad = fixture; bad.teachers += "T20,Other Teacher,Lecturer,,,,\n";
    rejects(bad, "duplicate teacher ID rejected", "Duplicate external ID");
    bad = fixture; bad.rooms += "R8,New Room,classroom,30\n";
    rejects(bad, "duplicate room ID rejected", "Duplicate external ID");
    bad = fixture; bad.groups += "B18,Another Batch,20\n";
    rejects(bad, "duplicate group ID rejected", "Duplicate external ID");
    bad = fixture; bad.teachers += "T88,Demo Lecturer,Lecturer,,,,\n";
    rejects(bad, "duplicate display name rejected", "Duplicate display name");
    bad = fixture; bad.rooms += "R4,Lab,classroom,35\n";
    rejects(bad, "duplicate room name rejected", "Duplicate display name");
    bad = fixture; bad.groups += "B88,Batch 18,40\n";
    rejects(bad, "duplicate batch name rejected", "Duplicate display name");
    bad = fixture; bad.teachers += "bad id,Teacher,Lecturer,,,,\n";
    rejects(bad, "invalid ID characters rejected", "Invalid external ID");
    bad = fixture; bad.teachers += ",Teacher,Lecturer,,,,\n";
    rejects(bad, "missing ID rejected", "Missing external ID");
    bad = fixture; bad.teachers += "T88,Teacher,Unknown,,,,\n";
    rejects(bad, "unknown designation rejected", "Unknown designation");
    bad = fixture; bad.teachers += "T88,Teacher,Lecturer,Friday,,,\n";
    rejects(bad, "nonacademic weekday rejected", "Unknown weekday");
    bad = fixture; bad.teachers += "T88,Teacher,Lecturer,,09:15-10:00,,\n";
    rejects(bad, "non-grid preferred time rejected", "half-hour grid");
    bad = fixture; bad.teachers += "T88,Teacher,Lecturer,,10:00-09:00,,\n";
    rejects(bad, "reversed preferred range rejected", "positive length");
    bad = fixture; bad.teachers += "T88,Teacher,Lecturer,,,,Monday@16:30-17:30\n";
    rejects(bad, "out-of-window hard block rejected", "half-hour grid");
    bad = fixture; bad.teachers += "T88,Teacher,Lecturer,,,,Sunday09:00-10:00\n";
    rejects(bad, "malformed hard block rejected", "blocked range");
    bad = fixture; bad.teachers += "T88,Teacher,Lecturer,Sunday;,,,\n";
    rejects(bad, "trailing empty weekday token rejected", "Unknown weekday");
    bad = fixture; bad.teachers += "T88,Teacher,Lecturer,,,,Monday@09:00-09:00\n";
    rejects(bad, "zero-length hard block rejected", "positive length");
    bad = fixture; bad.teachers += "T88,\"Teacher\",Lecturer,,,,\n";
    rejects(bad, "quoted input fields rejected explicitly", "Quoted fields");
    bad = fixture; bad.teachers += "T88,Teacher,Lecturer,,,\n";
    rejects(bad, "missing optional column still rejected with line diagnostic", "teachers.csv line 6");
    bad = fixture; bad.rooms += "R4,New Room,lecture_hall,40\n";
    rejects(bad, "unsupported room type rejected", "Unknown room type");
    bad = fixture; bad.rooms += "R4,New Room,classroom,0\n";
    rejects(bad, "zero room capacity rejected", "capacity must be positive");
    bad = fixture; bad.groups += "B88,Other Batch,-5\n";
    rejects(bad, "negative batch size rejected", "Invalid nonnegative integer");
    bad = fixture; bad.groups += "B88,Other Batch,99999999999999999\n";
    rejects(bad, "overflowing batch size rejected", "Integer out of range");
    bad = fixture; bad.courses += "Physics,T999,B18,2,0,60,\n";
    rejects(bad, "unknown course teacher rejected", "Unknown teacher ID");
    bad = fixture; bad.courses += "Physics,T20,B99,2,0,60,\n";
    rejects(bad, "unknown course batch rejected", "Unknown batch ID");
    bad = fixture; bad.courses += "Programming,T20,B18,2,0,60,\n";
    rejects(bad, "duplicate course in a given batch rejected", "Duplicate course");
    bad = fixture; bad.courses += "Physics,T20,B18,4,0,60,\n";
    rejects(bad, "contact-hour mismatch rejected through shared generator", "Department validation");
    bad = fixture; bad.courses += "Physics,T20,B18,0,2,,180\n";
    rejects(bad, "one lab credit cannot become three hours", "Department validation");

    const std::string quarterHeader =
        "course,teacher_id,batch_id,theory_quarter_credits,lab_quarter_credits,"
        "theory_pattern_minutes,lab_pattern_minutes\n";
    Fixture quarter = fixture;
    quarter.courses = quarterHeader + "CN,T05,B18,0,3,,90\n";
    const auto quarterData = quarter.load();
    const auto quarterSchedule = service.generate(quarterData.problem);
    check(quarterData.problem.courses[0].labQuarterCredits == 3 &&
              quarterData.problem.sessions.size() == 1 &&
              quarterData.problem.sessions[0].durationUnits == 3 &&
              quarterSchedule.found && validate(quarterData.problem, quarterSchedule.placements),
          "department quarter-credit schema generates a validated 90-minute lab");
    bad = quarter; bad.courses = quarterHeader + "CN,T05,B18,0,3,,120\n";
    rejects(bad, "department quarter-credit mismatch rejected", "Department validation");
    bad = quarter; bad.courses = quarterHeader + "CN,T05,B18,0,201,,90\n";
    rejects(bad, "department out-of-range quarter credit rejected", "Credit value out of range");
    quarter.courses = windowsText(quarter.courses);
    check(quarter.load().problem.courses[0].labQuarterCredits == 3,
          "quarter-credit department CSV accepts UTF-8 BOM and CRLF");

    Fixture repeatedCourse = fixture;
    repeatedCourse.courses += "Math,T20,B20,2,0,60,\n";
    check(repeatedCourse.load().problem.courses.size() == 5,
          "same course label may occur in different batches");

    Fixture impossible = fixture;
    impossible.rooms = roomHeader + "R3,Classroom,classroom,100\n";
    const auto wellFormed = impossible.load();
    const auto infeasible = service.optimize(wellFormed.problem);
    check(!infeasible.found && infeasible.optimization.status == OptimizationStatus::Infeasible,
          "well-formed department data with no lab is infeasible rather than malformed");

    return count;
}

} // namespace timetablex
