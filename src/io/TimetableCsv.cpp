#include "timetablex/io/TimetableCsv.hpp"

#include "timetablex/core/SchedulingRules.hpp"
#include "timetablex/core/Validator.hpp"
#include "CsvFields.hpp"

#include <cstddef>
#include <fstream>
#include <stdexcept>

namespace timetablex
{

using std::getline;
using std::invalid_argument;
using std::istream;
using std::ofstream;
using std::size_t;
using std::string;
using std::to_string;
using std::vector;
using csv_detail::trim;
using csv_detail::splitFields;
using csv_detail::parseNonnegativeInt;
using csv_detail::parseMinutesPattern;

namespace
{

// M2 Step 2: deliberately limited CSV format (no quoted/comma-containing fields).
// Columns: course,teacher_id,batch_id,theory_half_credits,lab_half_credits,
//          theory_pattern_minutes,lab_pattern_minutes
// Durations within a pattern are separated by semicolons, e.g. 60;60;60.
// This parser does not silently guess missing or invalid values.
string csvCell(const string &value)
{
    string out = "\"";
    for (char c : value)
    {
        if (c == '"')
            out += '"';
        out += c;
    }
    return out + "\"";
}

} // namespace

vector<CourseRequirement> loadCoursesCSV(istream &input)
{
    string line;
    if (!getline(input, line))
        throw invalid_argument("Course CSV is empty");
    // Accept files with Windows CRLF line endings and standard whitespace.
    const string header = csv_detail::cleanHeader(line);
    const bool quarterSchema = header == csv_detail::quarterCreditHeader;
    if (!quarterSchema && header != csv_detail::halfCreditHeader)
        throw invalid_argument("Incorrect course CSV header");

    vector<CourseRequirement> courses;
    int lineNumber = 1;
    while (getline(input, line))
    {
        ++lineNumber;
        if (trim(line).empty())
            continue;
        vector<string> fields = splitFields(line, ',');
        if (fields.size() != 7)
            throw invalid_argument("CSV line " + to_string(lineNumber) +
                                   " must contain exactly 7 columns");
        try
        {
            CourseRequirement c;
            c.course = fields[0];
            if (c.course.empty() || c.course.find('"') != string::npos)
                throw invalid_argument("Invalid course name");
            c.teacher = parseNonnegativeInt(fields[1], "teacher_id");
            c.batch = parseNonnegativeInt(fields[2], "batch_id");
            c.theoryQuarterCredits = csv_detail::parseQuarterCredits(fields[3], quarterSchema, "theory");
            c.labQuarterCredits = csv_detail::parseQuarterCredits(fields[4], quarterSchema, "lab");
            c.theoryPatternMinutes = parseMinutesPattern(fields[5], "theory_pattern_minutes");
            c.labPatternMinutes = parseMinutesPattern(fields[6], "lab_pattern_minutes");
            courses.push_back(c);
        }
        catch (const invalid_argument &e)
        {
            throw invalid_argument("CSV line " + to_string(lineNumber) + ": " + e.what());
        }
    }
    if (input.bad() || (input.fail() && !input.eof()))
        throw invalid_argument("Course CSV read failed");
    if (courses.empty())
        throw invalid_argument("Course CSV contains no course rows");
    return courses;
}

// Exported rows have eight quoted fields. Decode doubled quotes without
// guessing or accepting a malformed field boundary.
static vector<string> readExportRow(string line)
{
    if (!line.empty() && line.back() == '\r')
        line.pop_back();
    vector<string> fields;
    size_t i = 0;
    while (i < line.size())
    {
        if (line[i++] != '"')
            throw invalid_argument("Expected quoted timetable field");
        string value;
        bool closed = false;
        while (i < line.size())
        {
            char c = line[i++];
            if (c != '"')
                value += c;
            else if (i < line.size() && line[i] == '"')
            {
                value += '"';
                ++i;
            }
            else
            {
                closed = true;
                break;
            }
        }
        if (!closed)
            throw invalid_argument("Unclosed timetable field");
        fields.push_back(value);
        if (i == line.size())
            break;
        if (line[i++] != ',' || i == line.size())
            throw invalid_argument("Malformed timetable field separator");
    }
    if (fields.size() != 8)
        throw invalid_argument("Expected eight timetable fields");
    return fields;
}

vector<Placement> loadTimetableCSV(const Problem &p, istream &input)
{
    validateProblem(p);
    string line;
    if (!getline(input, line) ||
        csv_detail::cleanHeader(line) != "Day,Start,End,Course,Type,Teacher,Batch,Room")
        throw invalid_argument("Incorrect timetable CSV header");
    vector<Placement> placements(p.sessions.size());
    size_t lineNumber = 1;
    while (getline(input, line))
    {
        ++lineNumber;
        try
        {
            auto f = readExportRow(line);
            int day = -1, start = -1, room = -1;
            for (int d = 0; d < DAYS_PER_WEEK; ++d)
                if (f[0] == DAY_NAMES[d]) day = d;
            for (int u = 0; u < UNITS_PER_DAY; ++u)
                if (f[1] == clockTime(u)) start = u;
            for (size_t r = 0; r < p.rooms.size(); ++r)
                if (f[7] == p.rooms[r].name) room = static_cast<int>(r);
            if (day < 0 || start < 0 || room < 0)
                throw invalid_argument("Unknown day, time or room");
            bool matched = false;
            for (size_t i = 0; i < p.sessions.size(); ++i)
            {
                const Session &s = p.sessions[i];
                if (placements[i].slot >= 0 || f[3] != s.course ||
                    f[4] != (s.isLab ? "Lab" : "Theory") ||
                    f[5] != p.teacherNames[s.teacher] ||
                    f[6] != p.groups[s.batch].name ||
                    !fitsAcademicWindow(start, s.durationUnits, s.isLab) ||
                    f[2] != clockTime(start + s.durationUnits))
                    continue;
                placements[i] = {day * UNITS_PER_DAY + start, room};
                matched = true;
                break;
            }
            if (!matched)
                throw invalid_argument("No matching unassigned required session");
        }
        catch (const invalid_argument &e)
        {
            throw invalid_argument("Timetable line " + to_string(lineNumber) + ": " + e.what());
        }
    }
    if (input.bad() || (input.fail() && !input.eof()) || !validate(p, placements))
        throw invalid_argument("Timetable is incomplete, conflicting or unreadable");
    return placements;
}

bool exportCSV(const Problem &p, const vector<Placement> &a, const string &path)
{
    // Reject invalid assignments before opening/truncating the destination.
    if (!validate(p, a))
        return false;
    ofstream f(path);
    if (!f)
        return false;

    f << "Day,Start,End,Course,Type,Teacher,Batch,Room\n";
    for (int slot = 0; slot < SLOTS_PER_WEEK; ++slot)
        for (size_t i = 0; i < a.size(); ++i)
            if (a[i].slot == slot)
            {
                const Session &s = p.sessions[i];
                int start = slot % UNITS_PER_DAY;
                f << csvCell(DAY_NAMES[slot / UNITS_PER_DAY]) << ','
                  << csvCell(clockTime(start)) << ','
                  << csvCell(clockTime(start + s.durationUnits)) << ','
                  << csvCell(s.course) << ','
                  << csvCell(s.isLab ? "Lab" : "Theory") << ','
                  << csvCell(p.teacherNames[s.teacher]) << ','
                  << csvCell(p.groups[s.batch].name) << ','
                  << csvCell(p.rooms[a[i].room].name) << '\n';
            }
    f.close();
    return !f.fail();
}

} // namespace timetablex
