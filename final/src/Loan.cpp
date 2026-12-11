#include "Loan.h"

#include <ostream>
#include <string>
#include <vector>

#include "TextUtil.h"

Loan::Loan()
    : resourceId_(0), returned_(false), finePaid_(false)
{
}

Loan::Loan(const std::string& readerId, int resourceId, const Date& borrowDate, const Date& dueDate)
    : readerId_(readerId), resourceId_(resourceId),
      borrowDate_(borrowDate), dueDate_(dueDate),
      returned_(false), finePaid_(false)
{
}

void Loan::markReturned(const Date& returnDate)
{
    returned_ = true;
    returnDate_ = returnDate;
}

bool Loan::isOverdue(const Date& today) const
{
    return overdueDays(today) > 0;
}

int Loan::overdueDays(const Date& today) const
{
    const Date endDate = returned_ ? returnDate_ : today;
    if (endDate <= dueDate_)
    {
        return 0;   // 到期日当天归还不算逾期
    }
    return endDate - dueDate_;
}

void Loan::display(std::ostream& os, const Date& today) const
{
    const int days = overdueDays(today);
    os << "  资源编号 " << resourceId_
       << " | 借出 " << borrowDate_
       << " | 应还 " << dueDate_;
    if (returned_)
    {
        os << " | 已还 " << returnDate_;
    }
    else
    {
        if (days > 0)
        {
            os << " | 逾期 " << days << " 天";
        }
        else
        {
            os << " | 剩余 " << (dueDate_ - today) << " 天";
        }
    }
    if (finePaid_)
    {
        os << " | 罚款已缴";
    }
}

std::string Loan::toLine() const
{
    std::string line;
    line += readerId_;
    line += '|';
    line += std::to_string(resourceId_);
    line += '|';
    line += borrowDate_.toString();
    line += '|';
    line += dueDate_.toString();
    line += '|';
    line += (returned_ ? '1' : '0');
    line += '|';
    if (returned_)
    {
        line += returnDate_.toString();
    }
    line += '|';
    line += (finePaid_ ? '1' : '0');
    return line;
}

bool Loan::parseLine(const std::string& line, Loan& out)
{
    const std::vector<std::string> fields = splitFields(line);
    if (fields.size() < 7)
    {
        return false;
    }

    const std::string readerId = trimText(fields[0]);
    const int resourceId = toIntOrDefault(fields[1], -1);
    Date borrowDate;
    Date dueDate;
    if (readerId.empty() || resourceId < 0)
    {
        return false;
    }
    if (!Date::parse(fields[2], borrowDate) || !Date::parse(fields[3], dueDate))
    {
        return false;
    }

    Loan loan(readerId, resourceId, borrowDate, dueDate);
    if (trimText(fields[4]) == "1")
    {
        Date returnDate;
        if (Date::parse(fields[5], returnDate))
        {
            loan.markReturned(returnDate);
        }
    }
    if (trimText(fields[6]) == "1")
    {
        loan.markFinePaid();
    }
    out = loan;
    return true;
}
