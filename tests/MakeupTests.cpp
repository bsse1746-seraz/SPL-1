#include "MakeupTests.hpp"
#include "timetablex/app/MakeupService.hpp"
#include "timetablex/core/Validator.hpp"
#include "timetablex/core/SchedulingRules.hpp"
#include "timetablex/io/TimetableCsv.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace timetablex
{
int runMakeupTests()
{
    int count = 0;
    auto check = [&](bool ok, const std::string &name) {
        if (!ok) throw std::runtime_error("FAILED: " + name);
        std::cout << "PASS: " << name << '\n';
        ++count;
    };
    auto rejects = [](auto action) {
        try { action(); }
        catch (const std::invalid_argument &) { return true; }
        return false;
    };
    Problem p;
    p.teacherNames = {"A", "B"};
    p.groups = {{"G1", 60}, {"G2", 30}};
    p.rooms = {{"R1", 70, RoomType::Classroom}, {"Lab", 65, RoomType::ComputerLab},
               {"Small", 40, RoomType::Classroom}};
    p.sessions = {{"Math",0,0,2,false},{"Other",0,1,2,false},
                  {"Group",1,0,2,false},{"Practical",0,0,4,true}};
    p.available.assign(2,std::vector<bool>(SLOTS_PER_WEEK,true));
    p.available[0][UNITS_PER_DAY+1]=false;
    p.preferences.resize(2);
    p.preferences[0].preferredDays={2};
    const std::vector<Placement> published={{0,0},{2,0},{4,0},{10,1}};
    const MakeupService service;
    const auto options=service.suggest(p,published,0);
    check(validate(p,published)&&!options.empty(),"make-up begins from a valid published timetable");
    bool allValid=true, ordered=true, later=true, spacious=true;
    for (std::size_t i=0;i<options.size();++i)
    {
        auto revised=service.confirm(p,published,0,options[i].replacement);
        allValid=allValid&&validate(p,revised);
        later=later&&options[i].replacement.slot>=2;
        spacious=spacious&&options[i].replacement.room!=2;
        if(i) ordered=ordered&&!options[i].penalty.betterThan(options[i-1].penalty);
    }
    check(allValid,"every make-up suggestion independently validates");
    check(later,"make-up cannot start before cancelled occurrence ends");
    check(spacious,"undersized rooms excluded from make-up");
    check(ordered&&options.front().replacement.slot/UNITS_PER_DAY==2,"make-up options ranked by preference");
    const auto revised=service.confirm(p,published,0,options.front().replacement);
    bool unchanged=published[0].slot==0&&published[0].room==0;
    for(std::size_t i=1;i<published.size();++i)
        unchanged=unchanged&&revised[i].slot==published[i].slot&&revised[i].room==published[i].room;
    check(unchanged&&revised.size()==published.size(),"confirmation changes only selected session and preserves input");
    check(rejects([&]{service.confirm(p,published,0,{2,1});}),"make-up rejects shared teacher clash");
    check(rejects([&]{service.confirm(p,published,0,{4,1});}),"make-up rejects shared group clash");
    check(rejects([&]{service.confirm(p,published,0,{16,0});}),"make-up rejects interior teacher unavailability");
    check(rejects([&]{service.confirm(p,published,0,{7,0});}),"make-up rejects lunch overlap");
    check(rejects([&]{service.confirm(p,published,0,{0,1});}),"make-up rejects original occurrence time");
    check(rejects([&]{service.confirm(p,published,3,{26,0});}),"make-up rejects lab in classroom");
    auto lab=service.confirm(p,published,3,{26,1});
    check(validate(p,lab),"make-up preserves two-hour lab requirement");
    check(rejects([&]{service.suggest(p,published,99);}),"make-up rejects invalid session selection");
    auto bad=published;bad[0].slot=-1;
    check(rejects([&]{service.suggest(p,bad,0);}),"make-up rejects invalid published schedule");
    Problem independent=p;
    independent.sessions[2].batch=1;
    check(validate(independent,published) &&
          rejects([&]{service.confirm(independent,published,0,{4,0});}) &&
          validate(independent,service.confirm(independent,published,0,{4,1})),
          "make-up rejects independent room clash but permits a free suitable room");
    check(rejects([&]{service.confirm(p,published,0,{SLOTS_PER_WEEK,0});}),
          "make-up rejects out-of-week start");
    check(rejects([&]{service.confirm(p,published,0,{32,99});}),
          "make-up rejects unknown room index");
    auto late=published;late[3].slot=4*UNITS_PER_DAY+12;
    check(service.suggest(p,late,3).empty(),"no later slot in week is reported without moving other classes");

    const std::string header="Day,Start,End,Course,Type,Teacher,Batch,Room\n";
    const std::string rows=
        "\"Sunday\",\"09:00\",\"10:00\",\"Math\",\"Theory\",\"A\",\"G1\",\"R1\"\n"
        "\"Sunday\",\"10:00\",\"11:00\",\"Other\",\"Theory\",\"A\",\"G2\",\"R1\"\n"
        "\"Sunday\",\"11:00\",\"12:00\",\"Group\",\"Theory\",\"B\",\"G1\",\"R1\"\n"
        "\"Sunday\",\"14:00\",\"16:00\",\"Practical\",\"Lab\",\"A\",\"G1\",\"Lab\"\n";
    std::istringstream input(header+rows);
    auto loaded=loadTimetableCSV(p,input);
    check(validate(p,loaded)&&loaded[0].slot==0&&loaded[3].slot==10,"published CSV maps to required session indices");
    std::string crlf;for(char c:header+rows){if(c=='\n')crlf+='\r';crlf+=c;}
    std::istringstream windows("\xEF\xBB\xBF"+crlf);
    check(validate(p,loadTimetableCSV(p,windows)),"published CSV accepts Windows CRLF and BOM");
    auto badCsv=[&](const std::string &s){return rejects([&]{std::istringstream in(s);loadTimetableCSV(p,in);});};
    check(badCsv(header),"published CSV rejects missing occurrences");
    check(badCsv(header+rows+rows),"published CSV rejects duplicate occurrences");
    check(badCsv("wrong\n"+rows),"published CSV rejects wrong schema");
    auto changed=rows;changed.replace(changed.find("Math"),4,"Unknown");
    check(badCsv(header+changed),"published CSV rejects mismatched course");
    changed=rows;changed.replace(changed.find("10:00"),5,"10:30");
    check(badCsv(header+changed),"published CSV rejects changed duration");
    changed=rows;changed.replace(changed.find("\"R1\""),4,"\"Small\"");
    check(badCsv(header+changed),"published CSV rejects capacity violation");
    check(badCsv(header+rows+"oops\n"),"published CSV rejects malformed quoting");
    Problem duplicate=p;
    duplicate.sessions.push_back(p.sessions[0]);
    std::istringstream repeated(header+rows+
        "\"Tuesday\",\"09:00\",\"10:00\",\"Math\",\"Theory\",\"A\",\"G1\",\"R1\"\n");
    const auto occurrences=loadTimetableCSV(duplicate,repeated);
    check(occurrences[0].slot==0 && occurrences[4].slot==32 && validate(duplicate,occurrences),
          "identical course requirements match distinct published occurrences");
    return count;
}
}
