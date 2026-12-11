#pragma once

// ============================================================================
//  Loan.h  --  借阅记录（值对象）
//  罚款金额不存进记录里：未还的按"当前虚拟日期"现算，已还的按"归还日"现算，
//  落盘的只有归还日和"是否已缴纳"这个标志，所以永远不会出现金额与日期打架。
// ============================================================================

#include <iosfwd>
#include <string>

#include "Date.h"

class Loan
{
public:
    Loan();
    Loan(const std::string& readerId, int resourceId, const Date& borrowDate, const Date& dueDate);

    const std::string& readerId() const { return readerId_; }
    int resourceId() const { return resourceId_; }
    const Date& borrowDate() const { return borrowDate_; }
    const Date& dueDate() const { return dueDate_; }
    bool isReturned() const { return returned_; }
    const Date& returnDate() const { return returnDate_; }
    bool isFinePaid() const { return finePaid_; }

    void markReturned(const Date& returnDate);
    void markFinePaid() { finePaid_ = true; }
    void setDueDate(const Date& dueDate) { dueDate_ = dueDate; }

    // 逾期判断：已还的书以归还日为终点，未还的书以"当前日期"为终点
    bool isOverdue(const Date& today) const;
    int overdueDays(const Date& today) const;

    void display(std::ostream& os, const Date& today) const;

    std::string toLine() const;
    static bool parseLine(const std::string& line, Loan& out);

private:
    std::string readerId_;    // 只存账号编号来关联借阅人，不持有 Reader 对象
    int resourceId_;
    Date borrowDate_;
    Date dueDate_;
    bool returned_;
    Date returnDate_;
    bool finePaid_;
};
