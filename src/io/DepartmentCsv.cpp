#include "timetablex/io/DepartmentCsv.hpp"

#include "CsvFields.hpp"
#include "timetablex/core/PreferenceScorer.hpp"
#include "timetablex/core/SchedulingRules.hpp"
#include "timetablex/core/SessionGenerator.hpp"
#include "timetablex/core/Validator.hpp"

#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <stdexcept>
#include <utility>

namespace timetablex
{
namespace
{

using std::string;
using std::vector;
using std::invalid_argument;
using csv_detail::trim;
using csv_detail::splitFields;
using csv_detail::parseNonnegativeInt;
using csv_detail::parseMinutesPattern;

using IdMap = std::map<string, int>;

template <typename ReadRow>
void readTable(std::istream &input, const string &file, const string &header,
               std::size_t columns, ReadRow readRow,
               const string &alternateHeader = {}, bool *usedAlternate = nullptr)
{
    string line;
    if (!std::getline(input, line))
        throw invalid_argument(file + ": missing or incorrect header");
    const string actualHeader = csv_detail::cleanHeader(line);
    const bool alternate = !alternateHeader.empty() && actualHeader == alternateHeader;
    if (actualHeader != header && !alternate)
        throw invalid_argument(file + ": missing or incorrect header");
    if (usedAlternate)
        *usedAlternate = alternate;

    std::size_t lineNumber = 1;
    std::size_t rows = 0;
    while (std::getline(input, line))
    {
        ++lineNumber;
        if (trim(line).empty())
            continue;
        try
        {
            if (line.find('"') != string::npos)
                throw invalid_argument("Quoted fields are not supported");
            const vector<string> fields = splitFields(line, ',');
            if (fields.size() != columns)
                throw invalid_argument("Expected " + std::to_string(columns) + " columns");
            readRow(fields);
            ++rows;
        }
        catch (const invalid_argument &e)
        {
            throw invalid_argument(file + " line " + std::to_string(lineNumber) + ": " + e.what());
        }
    }
    if (input.bad() || (input.fail() && !input.eof()))
        throw invalid_argument(file + ": read failed");
    if (rows == 0)
        throw invalid_argument(file + ": no data rows");
}

int registerId(IdMap &ids, const string &id)
{
    if (id.empty())
        throw invalid_argument("Missing external ID");
    for (char c : id)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '-' || c == '_'))
            throw invalid_argument("Invalid external ID: " + id);
    if (ids.size() >= static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw invalid_argument("Too many resources");
    const int index = static_cast<int>(ids.size());
    if (!ids.emplace(id, index).second)
        throw invalid_argument("Duplicate external ID: " + id);
    return index;
}

int lookup(const IdMap &ids, const string &id, const string &kind)
{
    const auto it = ids.find(id);
    if (it == ids.end())
        throw invalid_argument("Unknown " + kind + " ID: " + id);
    return it->second;
}

void requireName(const string &name)
{
    if (name.empty())
        throw invalid_argument("Missing display name");
    for (unsigned char c : name)
        if (c < 32 || c == 127)
            throw invalid_argument("Control character in display name");
}

void uniqueName(IdMap &names, const string &name)
{
    requireName(name);
    if (!names.emplace(name, 0).second)
        throw invalid_argument("Duplicate display name: " + name);
}

TeacherDesignation parseDesignation(const string &value)
{
    for (std::size_t rank = 0; rank < DESIGNATION_COUNT; ++rank)
    {
        const auto designation = static_cast<TeacherDesignation>(rank);
        if (value == designationName(designation))
            return designation;
    }
    throw invalid_argument("Unknown designation: " + value);
}

int parseDay(const string &value)
{
    for (int day = 0; day < DAYS_PER_WEEK; ++day)
        if (value == DAY_NAMES[day])
            return day;
    throw invalid_argument("Unknown weekday: " + value);
}

vector<int> parseDays(const string &value)
{
    vector<int> days;
    if (!value.empty())
        for (const string &day : splitFields(value, ';'))
            days.push_back(parseDay(day));
    return days;
}

// Convert the clock to the existing 30-minute units relative to 09:00.
int parseTime(const string &value)
{
    if (value.size() != 5 || value[2] != ':')
        throw invalid_argument("Expected HH:MM time: " + value);
    int hour = parseNonnegativeInt(value.substr(0, 2), "hour");
    int minute = parseNonnegativeInt(value.substr(3, 2), "minute");
    if (hour < 9 || hour > 17 || (minute != 0 && minute != 30) ||
        (hour == 17 && minute != 0))
        throw invalid_argument("Time must be on the 09:00-17:00 half-hour grid: " + value);
    return (hour - 9) * 2 + minute / 30;
}

PreferredTimeRange parseRange(const string &value)
{
    const auto parts = splitFields(value, '-');
    if (parts.size() != 2)
        throw invalid_argument("Expected HH:MM-HH:MM range: " + value);
    PreferredTimeRange range{parseTime(parts[0]), parseTime(parts[1])};
    if (range.startUnit >= range.endUnit)
        throw invalid_argument("Time range must have positive length: " + value);
    return range;
}

TeacherPreference parsePreference(const vector<string> &row)
{
    TeacherPreference preference;
    preference.designation = parseDesignation(row[2]);
    preference.preferredDays = parseDays(row[3]);
    if (!row[4].empty())
        for (const string &range : splitFields(row[4], ';'))
            preference.preferredTimeRanges.push_back(parseRange(range));
    preference.requestedDaysOff = parseDays(row[5]);
    return preference;
}

vector<bool> parseAvailability(const string &value)
{
    vector<bool> availability(SLOTS_PER_WEEK, true);
    if (!value.empty())
        for (const string &block : splitFields(value, ';'))
        {
            const auto parts = splitFields(block, '@');
            if (parts.size() != 2)
                throw invalid_argument("Expected Day@HH:MM-HH:MM blocked range: " + block);
            const int day = parseDay(parts[0]);
            const auto range = parseRange(parts[1]);
            for (int unit = range.startUnit; unit < range.endUnit; ++unit)
                availability[day * UNITS_PER_DAY + unit] = false;
        }
    return availability;
}

RoomType parseRoomType(const string &value)
{
    if (value == "classroom")
        return RoomType::Classroom;
    if (value == "computer_lab")
        return RoomType::ComputerLab;
    throw invalid_argument("Unknown room type: " + value);
}

int positiveInt(const string &value, const string &field)
{
    const int number = parseNonnegativeInt(value, field);
    if (number == 0)
        throw invalid_argument(field + " must be positive");
    return number;
}

std::ifstream openInput(const std::filesystem::path &path)
{
    std::ifstream input(path);
    if (!input)
        throw std::invalid_argument("Cannot open department file: " + path.string());
    return input;
}

} // namespace

DepartmentDataset loadDepartmentCSV(std::istream &teachers, std::istream &rooms,
                                    std::istream &groups, std::istream &courses)
{
    DepartmentDataset dataset;
    Problem &p = dataset.problem;
    IdMap teacherIndex, roomIndex, batchIndex;
    IdMap teacherNames, roomNames, batchNames;

    readTable(teachers, "teachers.csv",
              "teacher_id,name,designation,preferred_days,preferred_times,requested_days_off,unavailable",
              7, [&](const vector<string> &row)
    {
        registerId(teacherIndex, row[0]);
        uniqueName(teacherNames, row[1]);
        p.preferences.push_back(parsePreference(row));
        p.available.push_back(parseAvailability(row[6]));
        p.teacherNames.push_back(row[1]);
        dataset.teacherIds.push_back(row[0]);
    });

    readTable(rooms, "rooms.csv", "room_id,name,type,capacity", 4,
              [&](const vector<string> &row)
    {
        registerId(roomIndex, row[0]);
        uniqueName(roomNames, row[1]);
        p.rooms.push_back({row[1], positiveInt(row[3], "capacity"), parseRoomType(row[2])});
        dataset.roomIds.push_back(row[0]);
    });

    readTable(groups, "groups.csv", "batch_id,name,size", 3,
              [&](const vector<string> &row)
    {
        registerId(batchIndex, row[0]);
        uniqueName(batchNames, row[1]);
        p.groups.push_back({row[1], positiveInt(row[2], "size")});
        dataset.batchIds.push_back(row[0]);
    });

    std::map<std::pair<string, int>, bool> courseBatch;
    bool quarterSchema = false;
    readTable(courses, "courses.csv", csv_detail::halfCreditHeader, 7,
              [&](const vector<string> &row)
    {
        requireName(row[0]);
        CourseRequirement course;
        course.course = row[0];
        course.teacher = lookup(teacherIndex, row[1], "teacher");
        course.batch = lookup(batchIndex, row[2], "batch");
        course.theoryQuarterCredits = csv_detail::parseQuarterCredits(row[3], quarterSchema, "theory");
        course.labQuarterCredits = csv_detail::parseQuarterCredits(row[4], quarterSchema, "lab");
        course.theoryPatternMinutes = parseMinutesPattern(row[5], "theory_pattern_minutes");
        course.labPatternMinutes = parseMinutesPattern(row[6], "lab_pattern_minutes");
        if (!courseBatch.emplace(std::make_pair(course.course, course.batch), true).second)
            throw invalid_argument("Duplicate course for the same batch: " + course.course);
        p.courses.push_back(course);
    }, csv_detail::quarterCreditHeader, &quarterSchema);

    // M2 credit/session generator and M5 validation are reused, not reimplemented.
    try
    {
        p.sessions = generateRequiredSessions(p);
        validateProblem(p);
        validateTeacherPreferences(p);
    }
    catch (const invalid_argument &e)
    {
        throw invalid_argument(string("Department validation: ") + e.what());
    }
    return dataset;
}

DepartmentDataset loadDepartmentDirectory(const std::string &directory)
{
    const std::filesystem::path root(directory);
    auto teachers = openInput(root / "teachers.csv");
    auto rooms = openInput(root / "rooms.csv");
    auto groups = openInput(root / "groups.csv");
    auto courses = openInput(root / "courses.csv");
    return loadDepartmentCSV(teachers, rooms, groups, courses);
}

} // namespace timetablex
