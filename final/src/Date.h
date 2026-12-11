#pragma once

// ============================================================================
//  Date.h  --  Date 类的声明
//  虚拟日期类型：系统维护一个"当前日期"，借书/还书都以它为准，不使用系统时钟。
//  这样既方便演示逾期，也让罚款逻辑可以重复验证。
// ============================================================================

#include <string>
#include <iosfwd>

class Date
{
public:
    Date();                                     // 默认 2026-01-01
    Date(int year, int month, int day);         // 非法的日期会被修正为默认值
    void set(int year, int month, int day);

    int year() const { return year_; }
    int month() const { return month_; }
    int day() const { return day_; }

    static bool isLeapYear(int year);
    static int daysInMonth(int year, int month);
    static bool isValid(int year, int month, int day);

    // 把日期映射成一个整数日序号，用于做减法和加天数
    long long toDayNumber() const;
    static Date fromDayNumber(long long number);

    Date operator+(int days) const;
    Date operator-(int days) const;
    Date& operator+=(int days);
    int operator-(const Date& other) const;     // 两个日期相差多少天

    bool operator<(const Date& other) const { return toDayNumber() < other.toDayNumber(); }
    bool operator>(const Date& other) const { return other < *this; }
    bool operator<=(const Date& other) const { return !(other < *this); }
    bool operator>=(const Date& other) const { return !(*this < other); }
    bool operator==(const Date& other) const { return toDayNumber() == other.toDayNumber(); }
    bool operator!=(const Date& other) const { return !(*this == other); }

    std::string toString() const;               // 返回 "YYYY-MM-DD"
    static bool parse(const std::string& text, Date& out);  // 支持 - 与 / 两种分隔符

private:
    int year_;
    int month_;
    int day_;
};

std::ostream& operator<<(std::ostream& os, const Date& date);
