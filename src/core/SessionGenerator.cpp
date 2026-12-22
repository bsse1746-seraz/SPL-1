#include "timetablex/core/SessionGenerator.hpp"

#include "timetablex/core/SchedulingRules.hpp"

#include <stdexcept>

namespace timetablex
{

using std::invalid_argument;
using std::vector;

namespace
{

int requiredMinutes(int quarterCredits, int minutesPerCredit)
{
    if (quarterCredits < 0 || minutesPerCredit <= 0 ||
        quarterCredits > 200 || minutesPerCredit > 1000 ||
        (quarterCredits * minutesPerCredit) % 4 != 0)
        throw invalid_argument("Invalid credit value or credit conversion policy");
    return quarterCredits * minutesPerCredit / 4;
}

void appendComponentSessions(vector<Session> &sessions,
                             const CourseRequirement &c,
                             const vector<int> &patternMinutes,
                             int expectedMinutes, bool isLab)
{
    int total = 0;
    for (int minutes : patternMinutes)
    {
        if (minutes <= 0 || minutes % MINUTES_PER_UNIT != 0 ||
            !fitsAcademicWindow(isLab ? LAB_START_UNIT : THEORY_START_UNIT,
                                minutes / MINUTES_PER_UNIT, isLab))
            throw invalid_argument("Invalid theory/lab session duration for " + c.course);
        if (minutes > expectedMinutes - total)
            throw invalid_argument("Session pattern exceeds credits for " + c.course);
        total += minutes;
    }
    if (total != expectedMinutes)
        throw invalid_argument("Session pattern does not match credits for " + c.course);

    for (int minutes : patternMinutes)
        sessions.push_back({c.course + (isLab ? " Lab" : ""),
                            c.teacher, c.batch, minutes / MINUTES_PER_UNIT, isLab});
}

} // namespace

vector<Session> generateRequiredSessions(const Problem &problem)
{
    vector<Session> sessions;
    for (const CourseRequirement &c : problem.courses)
    {
        if (c.course.empty() || c.teacher < 0 ||
            c.teacher >= static_cast<int>(problem.teacherNames.size()) ||
            c.batch < 0 || c.batch >= static_cast<int>(problem.groups.size()) ||
            (c.theoryQuarterCredits == 0 && c.labQuarterCredits == 0))
            throw invalid_argument("Invalid course, assigned teacher, or student group");

        int theoryMinutes = requiredMinutes(c.theoryQuarterCredits, problem.policy.theoryMinutesPerCredit);
        int labMinutes = requiredMinutes(c.labQuarterCredits, problem.policy.labMinutesPerCredit);
        appendComponentSessions(sessions, c, c.theoryPatternMinutes, theoryMinutes, false);
        appendComponentSessions(sessions, c, c.labPatternMinutes, labMinutes, true);
    }
    return sessions;
}

} // namespace timetablex
