#include "Resource.h"

#include <ostream>
#include <string>
#include <vector>

#include "TextUtil.h"

// ===========================================================================
//  Resource 基类
// ===========================================================================

Resource::Resource()
    : id_(0), price_(0.0), year_(0), totalCopies_(0), availableCopies_(0)
{
}

Resource::Resource(int id, const std::string& isbn, const std::string& title,
                   const std::string& author, const std::string& publisher,
                   double price, int year, int totalCopies)
    : id_(id), isbn_(isbn), title_(title), author_(author), publisher_(publisher),
      price_(price), year_(year),
      totalCopies_(totalCopies < 0 ? 0 : totalCopies),
      availableCopies_(totalCopies < 0 ? 0 : totalCopies)
{
}

// 拷贝构造：逐成员复制，基类没有裸指针成员，所以这是一次真正的深拷贝
Resource::Resource(const Resource& other)
    : id_(other.id_), isbn_(other.isbn_), title_(other.title_),
      author_(other.author_), publisher_(other.publisher_),
      price_(other.price_), year_(other.year_),
      totalCopies_(other.totalCopies_), availableCopies_(other.availableCopies_)
{
}

Resource& Resource::operator=(const Resource& other)
{
    if (this != &other)
    {
        id_ = other.id_;
        isbn_ = other.isbn_;
        title_ = other.title_;
        author_ = other.author_;
        publisher_ = other.publisher_;
        price_ = other.price_;
        year_ = other.year_;
        totalCopies_ = other.totalCopies_;
        availableCopies_ = other.availableCopies_;
    }
    return *this;
}

// 虚析构：只有这样用基类指针 delete 派生对象时，派生类的析构函数才会被调用
Resource::~Resource()
{
}

void Resource::setTotalCopies(int totalCopies)
{
    totalCopies_ = (totalCopies < 0) ? 0 : totalCopies;
    if (availableCopies_ > totalCopies_)
    {
        availableCopies_ = totalCopies_;
    }
}

void Resource::setAvailableCopies(int availableCopies)
{
    if (availableCopies < 0)
    {
        availableCopies = 0;
    }
    if (availableCopies > totalCopies_)
    {
        availableCopies = totalCopies_;
    }
    availableCopies_ = availableCopies;
}

double Resource::fineRatePerDay() const    // 基类默认费率，一般图书直接沿用
{
    return 0.5;     // 一般图书：0.5 元/天
}

bool Resource::countsTowardQuota() const
{
    return true;
}

bool Resource::canBeBorrowed() const
{
    return availableCopies_ > 0;
}

bool Resource::takeOneCopy()
{
    if (!countsTowardQuota())
    {
        return true;    // 电子资源不限份数，不改册数
    }
    if (availableCopies_ <= 0)
    {
        return false;
    }
    --availableCopies_;
    return true;
}

void Resource::returnOneCopy()
{
    if (!countsTowardQuota())
    {
        return;
    }
    if (availableCopies_ < totalCopies_)
    {
        ++availableCopies_;
    }
}

void Resource::display(std::ostream& os) const
{
    os << "  资源编号 : " << id_ << "\n";
    os << "  类    型 : " << typeName() << "\n";
    os << "  书    名 : " << title_ << "\n";
    os << "  ISBN     : " << isbn_ << "\n";
    os << "  作    者 : " << author_ << "\n";
    os << "  出 版 社 : " << publisher_ << "\n";
    os << "  出版年份 : " << year_ << "\n";
    os << "  价    格 : " << price_ << " 元\n";
    os << "  馆藏册数 : " << totalCopies_ << " 册，可借 " << availableCopies_ << " 册\n";
    os << "  借    期 : " << borrowDays() << " 天"
       << "，日罚金 " << fineRatePerDay() << " 元/天\n";
}

void Resource::displayBrief(std::ostream& os) const
{
    os << "  [" << id_ << "] " << typeName() << " | " << title_
       << " | " << author_
       << " | 可借 " << availableCopies_ << "/" << totalCopies_;
}

Resource* Resource::createFromLine(const std::string& line)    // 工厂：按首字段标签 new 出对应派生类
{
    const std::vector<std::string> fields = splitFields(line);
    if (fields.empty())
    {
        return nullptr;
    }

    const std::string tag = trimText(fields[0]);
    if (fields.size() < 9)
    {
        return nullptr;
    }

    const int id = toIntOrDefault(fields[1], -1);
    const std::string isbn = trimText(fields[2]);
    const std::string title = trimText(fields[3]);
    const std::string author = trimText(fields[4]);
    const std::string publisher = trimText(fields[5]);
    const double price = toDoubleOrDefault(fields[6], 0.0);
    const int year = toIntOrDefault(fields[7], 0);
    const int totalCopies = toIntOrDefault(fields[8], 0);
    if (id < 0)
    {
        return nullptr;
    }

    if (tag == "BOOK")
    {
        return new Book(id, isbn, title, author, publisher, price, year, totalCopies);
    }
    if (tag == "MAGAZINE")
    {
        const int issue = (fields.size() > 9) ? toIntOrDefault(fields[9], 0) : 0;
        return new Magazine(id, isbn, title, author, publisher, price, year, totalCopies, issue);
    }
    if (tag == "EBOOK")
    {
        const std::string format = (fields.size() > 9) ? trimText(fields[9]) : std::string("PDF");
        return new EBook(id, isbn, title, author, publisher, price, year, totalCopies, format);
    }
    return nullptr;
}

std::ostream& operator<<(std::ostream& os, const Resource& resource)
{
    resource.display(os);
    return os;
}

// ===========================================================================
//  Book 一般图书
// ===========================================================================

Book::Book()
{
}

Book::Book(int id, const std::string& isbn, const std::string& title,
           const std::string& author, const std::string& publisher,
           double price, int year, int totalCopies)
    : Resource(id, isbn, title, author, publisher, price, year, totalCopies)
{
}

std::string Book::typeTag() const { return "BOOK"; }
std::string Book::typeName() const { return "一般图书"; }
int Book::borrowDays() const { return 30; }
Resource* Book::clone() const { return new Book(*this); }

void Book::writeTo(std::ostream& os) const    // 各类各写自己的列，由虚函数分发
{
    os << typeTag() << '|' << id() << '|' << isbn() << '|' << title() << '|'
       << author() << '|' << publisher() << '|' << price() << '|'
       << year() << '|' << totalCopies();
}

// ===========================================================================
//  Magazine 杂志
// ===========================================================================

Magazine::Magazine() : issue_(0)
{
}

Magazine::Magazine(int id, const std::string& isbn, const std::string& title,
                   const std::string& author, const std::string& publisher,
                   double price, int year, int totalCopies, int issue)
    : Resource(id, isbn, title, author, publisher, price, year, totalCopies),
      issue_(issue)
{
}

std::string Magazine::typeTag() const { return "MAGAZINE"; }
std::string Magazine::typeName() const { return "杂志"; }
int Magazine::borrowDays() const { return 7; }
double Magazine::fineRatePerDay() const { return 1.0; }    // 杂志逾期罚金翻倍
Resource* Magazine::clone() const { return new Magazine(*this); }

void Magazine::display(std::ostream& os) const
{
    Resource::display(os);
    os << "  期    号 : " << issue_ << "\n";
}

void Magazine::writeTo(std::ostream& os) const
{
    os << typeTag() << '|' << id() << '|' << isbn() << '|' << title() << '|'
       << author() << '|' << publisher() << '|' << price() << '|'
       << year() << '|' << totalCopies() << '|' << issue_;
}

// ===========================================================================
//  EBook 电子资源
// ===========================================================================

EBook::EBook() : format_("PDF")
{
}

EBook::EBook(int id, const std::string& isbn, const std::string& title,
             const std::string& author, const std::string& publisher,
             double price, int year, int totalCopies, const std::string& format)
    : Resource(id, isbn, title, author, publisher, price, year, totalCopies),
      format_(format)
{
}

std::string EBook::typeTag() const { return "EBOOK"; }
std::string EBook::typeName() const { return "电子资源"; }
int EBook::borrowDays() const { return 3; }

// 电子资源永不罚款：罚款计算统一调用 fineRatePerDay()，不需要在调用处写 if
double EBook::fineRatePerDay() const { return 0.0; }    // 电子资源不产生罚金

// 电子资源不占借阅额度
bool EBook::countsTowardQuota() const { return false; }    // 电子资源不占借阅额度

// 电子资源不限份数：只要馆藏里有这本书就能"在线阅读"
bool EBook::canBeBorrowed() const { return totalCopies_ > 0; }

Resource* EBook::clone() const { return new EBook(*this); }

void EBook::display(std::ostream& os) const
{
    Resource::display(os);
    os << "  文件格式 : " << format_ << "\n";
    os << "  说    明 : 电子资源只能在线阅读，不占借阅额度，不产生罚款\n";
}

void EBook::writeTo(std::ostream& os) const
{
    os << typeTag() << '|' << id() << '|' << isbn() << '|' << title() << '|'
       << author() << '|' << publisher() << '|' << price() << '|'
       << year() << '|' << totalCopies() << '|' << format_;
}
