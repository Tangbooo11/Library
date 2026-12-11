#pragma once

// ============================================================================
//  TextUtil.h  --  存档文本处理的几个小工具（纯 inline，不需要 .cpp）
//  存档格式：一行一记录，字段用 '|' 分隔，首字段为类型标签。
// ============================================================================

#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

// 按分隔符切分；顺带吃掉 Windows 换行残留的 '\r'
inline std::vector<std::string> splitFields(const std::string& line, char sep = '|')
{
    std::vector<std::string> fields;
    std::string current;
    for (std::size_t i = 0; i < line.size(); ++i)
    {
        const char ch = line[i];
        if (ch == sep)
        {
            fields.push_back(current);
            current.clear();
        }
        else if (ch != '\r' && ch != '\n')
        {
            current.push_back(ch);
        }
    }
    fields.push_back(current);
    return fields;
}

inline std::string trimText(const std::string& text)
{
    std::string::size_type begin = 0;
    while (begin < text.size() && (text[begin] == ' ' || text[begin] == '\t'))
    {
        ++begin;
    }
    std::string::size_type end = text.size();
    while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t'))
    {
        --end;
    }
    return text.substr(begin, end - begin);
}

inline int toIntOrDefault(const std::string& text, int defaultValue)
{
    const std::string s = trimText(text);
    if (s.empty())
    {
        return defaultValue;
    }
    char* endPos = nullptr;
    const long value = std::strtol(s.c_str(), &endPos, 10);
    if (endPos == s.c_str())
    {
        return defaultValue;
    }
    return static_cast<int>(value);
}

inline double toDoubleOrDefault(const std::string& text, double defaultValue)
{
    const std::string s = trimText(text);
    if (s.empty())
    {
        return defaultValue;
    }
    char* endPos = nullptr;
    const double value = std::strtod(s.c_str(), &endPos);
    if (endPos == s.c_str())
    {
        return defaultValue;
    }
    return value;
}

// 金额统一保留两位小数，避免 0.30000000000000004 这种输出
inline std::string formatMoney(double value)
{
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << value;
    return oss.str();
}
