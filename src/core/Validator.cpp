#include "timetablex/core/Validator.hpp"

#include "timetablex/core/SchedulingRules.hpp"
#include "timetablex/core/SessionGenerator.hpp"

#include <cstddef>
#include <stdexcept>
#include <cctype>

namespace timetablex
{

using std::size_t;
using std::vector;

namespace
{

bool blank(const std::string &name)
{
    for (unsigned char character : name)
        if (!std::isspace(character))
            return false;
    return true;
}

bool sameSession(const Session &a, const Session &b)
{
    return a.course == b.course && a.teacher == b.teacher &&
           a.batch == b.batch && a.durationUnits == b.durationUnits &&
           a.isLab == b.isLab;
}

} // namespace

void validateProblem(const Problem &p)
{
    if (p.sessions.empty())
        throw std::invalid_argument("Problem must contain at least one session");
    if (p.teacherNames.empty() || p.rooms.empty() || p.groups.empty())
        throw std::invalid_argument("Problem requires teachers, rooms and student groups");
    if (p.available.size() != p.teacherNames.size())
        throw std::invalid_argument("Expected one availability row per teacher");

    for (size_t i = 0; i < p.teacherNames.size(); ++i)
    {
        if (blank(p.teacherNames[i]))
            throw std::invalid_argument("Teacher name is blank at index " + std::to_string(i));
        if (p.available[i].size() != static_cast<size_t>(SLOTS_PER_WEEK))
            throw std::invalid_argument("Expected exactly " + std::to_string(SLOTS_PER_WEEK) +
                                        " availability units for teacher " +
                                        p.teacherNames[i]);
    }
    for (const Room &room : p.rooms)
        if (blank(room.name) || room.capacity <= 0 ||
            (room.type != RoomType::Classroom && room.type != RoomType::ComputerLab))
            throw std::invalid_argument("Invalid room name, capacity or type: " + room.name);
    for (const StudentGroup &group : p.groups)
        if (blank(group.name) || group.size <= 0)
            throw std::invalid_argument("Invalid student group name or size: " + group.name);

    for (const Session &session : p.sessions)
    {
        if (blank(session.course) || session.teacher < 0 ||
            static_cast<size_t>(session.teacher) >= p.teacherNames.size() ||
            session.batch < 0 || static_cast<size_t>(session.batch) >= p.groups.size())
            throw std::invalid_argument("Invalid session course, teacher or batch: " + session.course);
        if (!fitsAcademicWindow(session.isLab ? LAB_START_UNIT : THEORY_START_UNIT,
                                session.durationUnits, session.isLab))
            throw std::invalid_argument("Invalid session duration: " + session.course);
    }

    // When course requirements are supplied, verify their exact session multiset.
    // Order is deliberately ignored; each expected session can be matched only once.
    // A session-only problem is still supported for tests and other prepared callers.
    if (!p.courses.empty())
    {
        for (const CourseRequirement &course : p.courses)
            if (blank(course.course))
                throw std::invalid_argument("Course requirement name is blank");
        const vector<Session> expected = generateRequiredSessions(p);
        if (expected.size() != p.sessions.size())
            throw std::invalid_argument("Session count does not match course requirements");
        vector<bool> matched(expected.size(), false);
        for (const Session &session : p.sessions)
        {
            bool found = false;
            for (size_t i = 0; i < expected.size(); ++i)
                if (!matched[i] && sameSession(session, expected[i]))
                {
                    matched[i] = true;
                    found = true;
                    break;
                }
            if (!found)
                throw std::invalid_argument("Session does not match fixed course requirements: " +
                                            session.course);
        }
    }
}

// Independent completed-schedule check: never calls Scheduler::canPlace().
bool validate(const Problem &p, const vector<Placement> &a)
{
    try
    {
        validateProblem(p);
    }
    catch (const std::invalid_argument &)
    {
        return false;
    }

    if (a.size() != p.sessions.size())
        return false;

    for (size_t i = 0; i < a.size(); ++i)
    {
        const Session &s = p.sessions[i];
        if (s.teacher < 0 || s.teacher >= static_cast<int>(p.available.size()) ||
            s.batch < 0 || s.batch >= static_cast<int>(p.groups.size()) ||
            a[i].slot < 0 || a[i].slot >= SLOTS_PER_WEEK ||
            a[i].room < 0 || a[i].room >= static_cast<int>(p.rooms.size()))
            return false;

        // Independently recheck room suitability and capacity.
        // Do not rely on Scheduler::canPlace().
        if (!roomSupportsSession(p.rooms[a[i].room], s) ||
            p.groups[s.batch].size <= 0 || p.rooms[a[i].room].capacity <= 0 ||
            p.groups[s.batch].size > p.rooms[a[i].room].capacity)
            return false;

        int day = a[i].slot / UNITS_PER_DAY;
        int start = a[i].slot % UNITS_PER_DAY;
        if (day >= DAYS_PER_WEEK ||
            !fitsAcademicWindow(start, s.durationUnits, s.isLab))
            return false;

        if (p.available[s.teacher].size() < static_cast<size_t>(SLOTS_PER_WEEK))
            return false;
        for (int u = 0; u < s.durationUnits; ++u)
            if (!p.available[s.teacher][a[i].slot + u])
                return false;

        for (size_t j = 0; j < i; ++j)
        {
            if (a[j].slot < 0 || a[j].slot / UNITS_PER_DAY != day)
                continue;

            const Session &other = p.sessions[j];
            int otherStart = a[j].slot % UNITS_PER_DAY;
            if (intervalsOverlap(start, s.durationUnits,
                                 otherStart, other.durationUnits) &&
                (a[i].room == a[j].room ||
                 s.teacher == other.teacher ||
                 s.batch == other.batch))
                return false;
        }
    }
    return true;
}

} // namespace timetablex
