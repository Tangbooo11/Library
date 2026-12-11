#include "Date.h"

#include <iomanip>
#include <sstream>
#include <ostream>

namespace
{
// 公历日期 <-> 整数日序号（以 1970-01-01 为 0），避免自己写闰年累加循环。
long long daysFromCivil(int y, unsigned m, unsigned d)
{
    y -= (m <= 2) ? 1 : 0;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned mp = (m > 2) ? (m - 3u) : (m + 9u);   // 把 1、2 月挪到上一年末尾
    const unsigned doy = (153u * mp + 2u) / 5u + d - 1u;
    const unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    return era * 146097LL + static_cast<long long>(doe) - 719468LL;
}

void civilFromDays(long long z, int& y, unsigned& m, unsigned& d)
{
    z += 719468LL;
    const long long era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
    y = static_cast<int>(yoe) + static_cast<int>(era) * 400;
    const unsigned doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
    const unsigned mp = (5u * doy + 2u) / 153u;
    d = doy - (153u * mp + 2u) / 5u + 1u;
    m = mp + (mp < 10u ? 3u : static_cast<unsigned>(-9));
    y += (m <= 2) ? 1 : 0;
}
}  // namespace

Date::Date() : year_(2026), month_(1), day_(1)
{
}

Date::Date(int year, int month, int day) : year_(2026), month_(1), day_(1)
{
    if (isValid(year, month, day))
    {
        year_ = year;
        month_ = month;
        day_ = day;
    }
}

void Date::set(int year, int month, int day)
{
    *this = Date(year, month, day);
}

bool Date::isLeapYear(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int Date::daysInMonth(int year, int month)
{
    static const int table[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (month < 1 || month > 12)
    {
        return 0;
    }
    if (month == 2 && isLeapYear(year))
    {
        return 29;
    }
    return table[month - 1];
}

bool Date::isValid(int year, int month, int day)
{
    if (year < 1900 || year > 2999)
    {
        return false;
    }
    if (month < 1 || month > 12)
    {
        return false;
    }
    if (day < 1 || day > daysInMonth(year, month))
    {
        return false;
    }
    return true;
}

long long Date::toDayNumber() const
{
    return daysFromCivil(year_, static_cast<unsigned>(month_), static_cast<unsigned>(day_));
}

Date Date::fromDayNumber(long long number)
{
    int y = 0;
    unsigned m = 0;
    unsigned d = 0;
    civilFromDays(number, y, m, d);
    return Date(y, static_cast<int>(m), static_cast<int>(d));
}

Date Date::operator+(int days) const
{
    return fromDayNumber(toDayNumber() + days);
}

Date Date::operator-(int days) const
{
    return fromDayNumber(toDayNumber() - days);
}

Date& Date::operator+=(int days)
{
    *this = *this + days;
    return *this;
}

int Date::operator-(const Date& other) const
{
    const long long diff = toDayNumber() - other.toDayNumber();
    return static_cast<int>(diff);
}

std::string Date::toString() const
{
    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(4) << year_ << '-'
        << std::setw(2) << month_ << '-'
        << std::setw(2) << day_;
    return oss.str();
}

bool Date::parse(const std::string& text, Date& out)
{
    int y = 0;
    int m = 0;
    int d = 0;
    char sep1 = '\0';
    char sep2 = '\0';

    std::istringstream iss(text);
    if (!(iss >> y >> sep1 >> m >> sep2 >> d))
    {
        return false;
    }
    if ((sep1 != '-' && sep1 != '/') || sep2 != sep1)
    {
        return false;
    }
    if (!isValid(y, m, d))
    {
        return false;
    }
    out = Date(y, m, d);
    return true;
}

std::ostream& operator<<(std::ostream& os, const Date& date)
{
    return os << date.toString();
}
