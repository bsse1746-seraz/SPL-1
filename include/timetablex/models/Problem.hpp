#pragma once

#include <string>
#include <vector>

namespace timetablex
{

// A lab session requires a computer laboratory, not an ordinary classroom.
enum class RoomType { Classroom, ComputerLab };

struct Room
{
    std::string name;
    int capacity;
    RoomType type;
};

struct StudentGroup
{
    std::string name;
    int size;
};

struct Session
{
    std::string course;
    int teacher, batch;
    int durationUnits = 2; // Two 30-minute units = one hour by default.
    bool isLab = false;
};

struct Placement
{
    int slot = -1; // Weekly index: day * 16 + starting half-hour unit.
    int room = -1;
};

// Credits use integer QUARTER-CREDIT units, avoiding floating-point rounding.
// Examples: 3.0 => 12, 1.5 => 6, 0.75 => 3. Legacy CSV values are converted
// from half-credit units at the input boundary.
struct CourseRequirement
{
    std::string course;
    int teacher, batch; // Teacher is ASSIGNED by the department, never selected by solver.
    int theoryQuarterCredits = 0;
    int labQuarterCredits = 0;
    std::vector<int> theoryPatternMinutes; // Coordinator-approved session durations.
    std::vector<int> labPatternMinutes;
};

// Shared exact credit display for validated nonnegative credit values.
inline std::string formatCredits(int quarterCredits)
{
    static const char *const fractions[] = {".0", ".25", ".5", ".75"};
    return std::to_string(quarterCredits / 4) + fractions[quarterCredits % 4];
}

// Defaults are a demonstration policy, NOT verified IIT-DU regulations.
// The coordinator can change either conversion rule in future data input.
struct CreditPolicy
{
    int theoryMinutesPerCredit = 60;
    int labMinutesPerCredit = 120;
};

// Time units are relative to 09:00. The end is exclusive.
// For example, {0, 4} represents 09:00-11:00 every teaching day.
struct PreferredTimeRange
{
    int startUnit;
    int endUnit;
};

// Declaration order is the department's preference hierarchy.
enum class TeacherDesignation
{
    Professor,
    AssociateProfessor,
    AssistantProfessor,
    Lecturer
};

struct TeacherPreference
{
    std::vector<int> preferredDays; // Sunday = 0, Thursday = 4. Empty accepts any day.
    std::vector<PreferredTimeRange> preferredTimeRanges; // Empty accepts any time.
    std::vector<int> requestedDaysOff; // Soft requests, separate from hard availability.
    // Legacy preference records without a rank share the same default priority.
    TeacherDesignation designation = TeacherDesignation::Lecturer;
};

struct PenaltyWeights
{
    int nonpreferredDay = 5; // Per session.
    int nonpreferredUnit = 2; // Per occupied 30-minute unit.
    int requestedDayOff = 15; // Per session. Zero disables a penalty.
};

struct Problem
{
    std::vector<CourseRequirement> courses;
    CreditPolicy policy;
    std::vector<Session> sessions;
    std::vector<std::string> teacherNames;
    std::vector<Room> rooms;
    std::vector<StudentGroup> groups;
    // A teacher must be free for EVERY half-hour unit of a session.
    std::vector<std::vector<bool>> available;
    // Empty keeps earlier problem data valid. Otherwise, one record per teacher.
    std::vector<TeacherPreference> preferences;
    PenaltyWeights penaltyWeights;
};

} // namespace timetablex
