#pragma once

#include <cctype>
#include <cstddef>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace timetablex::csv_detail
{
using std::string;
using std::vector;
using std::size_t;
using std::getline;
using std::istringstream;
using std::isspace;
using std::invalid_argument;
using std::out_of_range;
using std::stoi;

inline string trim(const string &value)
{
    size_t first = 0;
    while (first < value.size() && isspace(static_cast<unsigned char>(value[first])))
        ++first;
    size_t last = value.size();
    while (last > first && isspace(static_cast<unsigned char>(value[last - 1])))
        --last;
    return value.substr(first, last - first);
}

inline vector<string> splitFields(const string &line, char separator)
{
    vector<string> fields;
    string field;
    istringstream in(line);
    while (getline(in, field, separator))
        fields.push_back(trim(field));
    // Preserve an empty final CSV field, e.g. a theory-only course ending with ','.
    if (!line.empty() && line.back() == separator)
        fields.push_back("");
    return fields;
}

inline int parseNonnegativeInt(const string &text, const string &column)
{
    if (text.empty())
        throw invalid_argument("Missing integer in " + column);
    for (char c : text)
        if (c < '0' || c > '9')
            throw invalid_argument("Invalid nonnegative integer in " + column + ": " + text);
    try
    {
        size_t used = 0;
        int n = stoi(text, &used);
        if (used != text.size())
            throw invalid_argument("Invalid integer in " + column);
        return n;
    }
    catch (const out_of_range &)
    {
        throw invalid_argument("Integer out of range in " + column);
    }
}

inline constexpr char halfCreditHeader[] =
    "course,teacher_id,batch_id,theory_half_credits,lab_half_credits,"
    "theory_pattern_minutes,lab_pattern_minutes";
inline constexpr char quarterCreditHeader[] =
    "course,teacher_id,batch_id,theory_quarter_credits,lab_quarter_credits,"
    "theory_pattern_minutes,lab_pattern_minutes";

inline int parseQuarterCredits(const string &value, bool quarterSchema, const string &component)
{
    const string column = component + (quarterSchema ? "_quarter_credits" : "_half_credits");
    const int units = parseNonnegativeInt(value, column);
    // Same 50-credit maximum as the original generator; check before multiplying.
    if (units > (quarterSchema ? 200 : 100))
        throw invalid_argument("Credit value out of range in " + column);
    return quarterSchema ? units : units * 2;
}

inline vector<int> parseMinutesPattern(const string &value, const string &column)
{
    if (value.empty())
        return {};
    vector<int> minutes;
    for (const string &part : splitFields(value, ';'))
        minutes.push_back(parseNonnegativeInt(part, column));
    return minutes;
}

// Allow an optional UTF-8 BOM at the beginning of a CSV header.
inline string cleanHeader(string line)
{
    if (line.compare(0, 3, "\xEF\xBB\xBF") == 0)
        line.erase(0, 3);
    return trim(line);
}

} // namespace timetablex::csv_detail
