#include "Reader.h"

#include <ostream>
#include <string>
#include <vector>

#include "TextUtil.h"

// ===========================================================================
//  Reader 基类
// ===========================================================================

Reader::Reader() : maxBooks_(0), borrowDays_(0)
{
}

Reader::Reader(const std::string& id, const std::string& name, const std::string& department,
               const std::string& password, int maxBooks, int borrowDays)
    : id_(id), name_(name), department_(department), password_(password),
      maxBooks_(maxBooks < 0 ? 0 : maxBooks),
      borrowDays_(borrowDays < 0 ? 0 : borrowDays)
{
}

Reader::Reader(const Reader& other)
    : id_(other.id_), name_(other.name_), department_(other.department_),
      password_(other.password_), maxBooks_(other.maxBooks_), borrowDays_(other.borrowDays_)
{
}

Reader& Reader::operator=(const Reader& other)
{
    if (this != &other)
    {
        id_ = other.id_;
        name_ = other.name_;
        department_ = other.department_;
        password_ = other.password_;
        maxBooks_ = other.maxBooks_;
        borrowDays_ = other.borrowDays_;
    }
    return *this;
}

Reader::~Reader()
{
}

void Reader::setMaxBooks(int maxBooks)
{
    maxBooks_ = (maxBooks < 0) ? 0 : maxBooks;
}

void Reader::setBorrowDays(int borrowDays)
{
    borrowDays_ = (borrowDays < 0) ? 0 : borrowDays;
}

bool Reader::isAdmin() const
{
    return false;
}

void Reader::display(std::ostream& os) const
{
    os << "  身    份 : " << roleName() << "\n";
    os << "  账    号 : " << id_ << "\n";
    os << "  姓    名 : " << name_ << "\n";
    os << "  院    系 : " << department_ << "\n";
    if (isAdmin())
    {
        os << "  权    限 : 管理系统，不参与借阅\n";
    }
    else
    {
        os << "  借阅权限 : 最多 " << maxBooks_ << " 本，借期 " << borrowDays_ << " 天\n";
    }
}

void Reader::writeTo(std::ostream& os) const
{
    os << typeTag() << '|' << id_ << '|' << name_ << '|' << department_ << '|'
       << password_ << '|' << maxBooks_ << '|' << borrowDays_;
}

Reader* Reader::createFromLine(const std::string& line)
{
    const std::vector<std::string> fields = splitFields(line);
    if (fields.size() < 7)
    {
        return nullptr;
    }

    const std::string tag = trimText(fields[0]);
    const std::string id = trimText(fields[1]);
    const std::string name = trimText(fields[2]);
    const std::string department = trimText(fields[3]);
    const std::string password = trimText(fields[4]);
    const int maxBooks = toIntOrDefault(fields[5], 0);
    const int borrowDays = toIntOrDefault(fields[6], 0);
    if (id.empty())
    {
        return nullptr;
    }

    if (tag == "STUDENT")
    {
        return new Student(id, name, department, password, maxBooks, borrowDays);
    }
    if (tag == "TEACHER")
    {
        return new Teacher(id, name, department, password, maxBooks, borrowDays);
    }
    if (tag == "ADMIN")
    {
        return new Admin(id, name, department, password);
    }
    return nullptr;
}

std::ostream& operator<<(std::ostream& os, const Reader& reader)
{
    reader.display(os);
    return os;
}

// ===========================================================================
//  Student 学生
// ===========================================================================

Student::Student()
    : Reader("", "", "", "", 5, 30)
{
}

Student::Student(const std::string& id, const std::string& name, const std::string& department,
                 const std::string& password, int maxBooks, int borrowDays)
    : Reader(id, name, department, password, maxBooks, borrowDays)
{
}

std::string Student::roleName() const { return "学生"; }
std::string Student::typeTag() const { return "STUDENT"; }
Reader* Student::clone() const { return new Student(*this); }

// ===========================================================================
//  Teacher 教师
// ===========================================================================

Teacher::Teacher()
    : Reader("", "", "", "", 10, 60)
{
}

Teacher::Teacher(const std::string& id, const std::string& name, const std::string& department,
                 const std::string& password, int maxBooks, int borrowDays)
    : Reader(id, name, department, password, maxBooks, borrowDays)
{
}

std::string Teacher::roleName() const { return "教师"; }
std::string Teacher::typeTag() const { return "TEACHER"; }
Reader* Teacher::clone() const { return new Teacher(*this); }

// ===========================================================================
//  Admin 管理员
// ===========================================================================

Admin::Admin()
    : Reader("", "", "", "", 0, 0)
{
}

Admin::Admin(const std::string& id, const std::string& name, const std::string& department,
             const std::string& password)
    : Reader(id, name, department, password, 0, 0)
{
}

std::string Admin::roleName() const { return "管理员"; }
std::string Admin::typeTag() const { return "ADMIN"; }
bool Admin::isAdmin() const { return true; }
Reader* Admin::clone() const { return new Admin(*this); }
