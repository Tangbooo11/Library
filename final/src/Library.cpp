// Library.cpp —— 组合类实现：容器生命周期 / 借还业务 / 罚款计算 / 存档读写
// （成员函数的声明都在 Library.h，这里只放定义）
#include "Library.h"

#include <filesystem>
#include <fstream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

#include "Reader.h"
#include "Resource.h"
#include "TextUtil.h"



Library::Library(const std::string& dataDir) : dataDir_(dataDir)
{
    if (dataDir_.empty())
    {
        dataDir_ = "data";
    }
}

Library::Library(const Library& other)
{
    copyFrom(other);
}

Library& Library::operator=(const Library& other)
{
    if (this != &other)
    {
        clearAll();
        copyFrom(other);
    }
    return *this;
}

Library::~Library()
{
    clearAll();
}

void Library::clearAll()    // 析构时逐个释放，依赖 Resource 的虚析构
{
    for (Resource* resource : resources_)
    {
        delete resource;        // 依赖 Resource 的虚析构函数
    }
    resources_.clear();

    for (Reader* reader : readers_)
    {
        delete reader;          // 依赖 Reader 的虚析构函数
    }
    readers_.clear();

    loans_.clear();
    today_ = Date();
}

void Library::copyFrom(const Library& other)
{
    dataDir_ = other.dataDir_;
    today_ = other.today_;
    loans_ = other.loans_;
    // 基类指针无法直接复制所指对象，必须借助虚函数 clone() 才知道该 new 哪个派生类
    for (const Resource* resource : other.resources_)
    {
        resources_.push_back(resource->clone());
    }
    for (const Reader* reader : other.readers_)
    {
        readers_.push_back(reader->clone());
    }
}

// ===========================================================================
//  存档读写
// ===========================================================================

std::string Library::pathOf(const std::string& fileName) const
{
    return dataDir_ + "/" + fileName;
}

bool Library::dataExists() const
{
    std::ifstream in(pathOf("resources.txt"));
    return in.is_open();
}

bool Library::readLines(const std::string& fileName, std::vector<std::string>& lines) const
{
    lines.clear();
    std::ifstream in(pathOf(fileName));
    if (!in.is_open())
    {
        return false;
    }
    std::string line;
    while (std::getline(in, line))
    {
        if (trimText(line).empty())
        {
            continue;
        }
        if (line[0] == '#')
        {
            continue;
        }
        lines.push_back(line);
    }
    return true;
}

bool Library::loadAll(std::string& error)    // 读档：四个文件依次读，交给工厂还原，最后重算可借册数
{
    error.clear();
    if (!dataExists())
    {
        error = "存档文件不存在：" + pathOf("resources.txt");
        return false;
    }

    clearAll();
    today_ = Date(2026, 1, 1);

    std::vector<std::string> lines;
    int badLines = 0;

    if (!readLines("resources.txt", lines))
    {
        error = "无法读取 " + pathOf("resources.txt");
        return false;
    }
    for (const std::string& line : lines)
    {
        Resource* resource = Resource::createFromLine(line);
        if (resource == nullptr)
        {
            ++badLines;
            continue;
        }
        resources_.push_back(resource);
    }

    if (!readLines("readers.txt", lines))
    {
        clearAll();
        error = "无法读取 " + pathOf("readers.txt");
        return false;
    }
    for (const std::string& line : lines)
    {
        Reader* reader = Reader::createFromLine(line);
        if (reader == nullptr)
        {
            ++badLines;
            continue;
        }
        readers_.push_back(reader);
    }

    if (readLines("loans.txt", lines))
    {
        for (const std::string& line : lines)
        {
            Loan loan;
            if (Loan::parseLine(line, loan))
            {
                loans_.push_back(loan);
            }
            else
            {
                ++badLines;
            }
        }
    }

    if (readLines("config.txt", lines))
    {
        for (const std::string& line : lines)
        {
            const std::string::size_type pos = line.find('=');
            if (pos == std::string::npos)
            {
                continue;
            }
            const std::string key = trimText(line.substr(0, pos));
            const std::string value = trimText(line.substr(pos + 1));
            if (key == "today")
            {
                Date date;
                if (Date::parse(value, date))
                {
                    today_ = date;
                }
            }
        }
    }

    recalculateAvailability();

    if (badLines > 0)
    {
        error = "有 " + std::to_string(badLines) + " 行存档数据格式不正确，已跳过";
    }
    return true;
}

bool Library::saveAll(std::string& error) const    // 写档：四个 ofstream 各写一个文件，出作用域自动关闭
{
    error.clear();

    std::error_code ec;
    std::filesystem::create_directories(dataDir_, ec);

    {
        std::ofstream out(pathOf("resources.txt"));    // 资源文件：循环里调虚函数 writeTo，各写各的列
        if (!out.is_open())
        {
            error = "无法写入 " + pathOf("resources.txt");
            return false;
        }
        for (const Resource* resource : resources_)
        {
            resource->writeTo(out);     // 虚函数：各派生类写自己的字段
            out << '\n';
        }
    }

    {
        std::ofstream out(pathOf("readers.txt"));
        if (!out.is_open())
        {
            error = "无法写入 " + pathOf("readers.txt");
            return false;
        }
        for (const Reader* reader : readers_)
        {
            reader->writeTo(out);
            out << '\n';
        }
    }

    {
        std::ofstream out(pathOf("loans.txt"));
        if (!out.is_open())
        {
            error = "无法写入 " + pathOf("loans.txt");
            return false;
        }
        for (const Loan& loan : loans_)
        {
            out << loan.toLine() << '\n';
        }
    }

    {
        std::ofstream out(pathOf("config.txt"));
        if (!out.is_open())
        {
            error = "无法写入 " + pathOf("config.txt");
            return false;
        }
        out << "today=" << today_.toString() << '\n';
    }

    return true;
}

void Library::persistQuietly() const    // 数据变更后立即落盘
{
    std::string ignored;
    saveAll(ignored);
}

void Library::recalculateAvailability()    // 可借册数不落库，启动时按未归还记录重算
{
    for (Resource* resource : resources_)
    {
        if (!resource->countsTowardQuota())
        {
            resource->setAvailableCopies(resource->totalCopies());
            continue;
        }
        int borrowed = 0;
        for (const Loan& loan : loans_)
        {
            if (!loan.isReturned() && loan.resourceId() == resource->id())
            {
                ++borrowed;
            }
        }
        int available = resource->totalCopies() - borrowed;
        if (available < 0)
        {
            available = 0;
        }
        resource->setAvailableCopies(available);
    }
}

// ===========================================================================
//  样例数据
// ===========================================================================

void Library::seedSampleData()
{
    clearAll();
    today_ = Date(2026, 1, 1);

    resources_.push_back(new Book(1, "9787115428028", "C++ Primer（第5版）",
                                  "Stanley B. Lippman", "电子工业出版社", 128.0, 2016, 3));
    resources_.push_back(new Book(2, "9787111213826", "C++程序设计语言",
                                  "Bjarne Stroustrup", "机械工业出版社", 108.0, 2010, 2));
    resources_.push_back(new Book(3, "9787302423287", "算法导论（第3版）",
                                  "Thomas H. Cormen", "清华大学出版社", 128.0, 2013, 2));
    resources_.push_back(new Book(4, "9787111544937", "现代操作系统（第4版）",
                                  "Andrew S. Tanenbaum", "机械工业出版社", 89.0, 2017, 2));
    resources_.push_back(new Book(5, "9787121305987", "计算机网络（第7版）",
                                  "谢希仁", "电子工业出版社", 45.0, 2017, 4));
    resources_.push_back(new Book(6, "9787111544938", "深入理解计算机系统（第3版）",
                                  "Randal E. Bryant", "机械工业出版社", 139.0, 2016, 2));
    resources_.push_back(new Book(7, "9787121356392", "设计模式：可复用面向对象软件的基础",
                                  "Erich Gamma", "电子工业出版社", 79.0, 2019, 1));
    resources_.push_back(new Book(8, "9787111407010", "数据库系统概念（第6版）",
                                  "Abraham Silberschatz", "机械工业出版社", 99.0, 2012, 3));
    resources_.push_back(new Magazine(9, "9771000000001", "程序员",
                                      "程序员编辑部", "程序员杂志社", 20.0, 2025, 5, 12));
    resources_.push_back(new Magazine(10, "9771000000002", "中国国家地理",
                                      "中国国家地理编辑部", "中国国家地理杂志社", 30.0, 2025, 3, 6));
    resources_.push_back(new EBook(11, "9787115428029", "C++ Primer（第5版）电子版",
                                   "Stanley B. Lippman", "电子工业出版社", 0.0, 2016, 1, "PDF"));
    resources_.push_back(new EBook(12, "9787111544939", "现代操作系统（第4版）电子版",
                                   "Andrew S. Tanenbaum", "机械工业出版社", 0.0, 2017, 1, "EPUB"));

    readers_.push_back(new Admin("admin", "amdin", "图书馆", "123456"));
    readers_.push_back(new Student("2024001", "张伟", "计算机学院", "123456"));
    readers_.push_back(new Student("2024002", "李娜", "软件学院", "123456"));
    readers_.push_back(new Teacher("T1001", "王强", "计算机学院", "123456"));
}

bool Library::resetToSampleData(std::string& error)
{
    seedSampleData();
    return saveAll(error);
}

// ===========================================================================
//  登录与借阅人管理
// ===========================================================================

Reader* Library::findReader(const std::string& id) const
{
    const std::string key = trimText(id);
    for (Reader* reader : readers_)
    {
        if (reader->id() == key)
        {
            return reader;
        }
    }
    return nullptr;
}

Reader* Library::login(const std::string& id, const std::string& password) const
{
    Reader* reader = findReader(id);
    if (reader == nullptr)
    {
        return nullptr;
    }
    if (!reader->checkPassword(trimText(password)))
    {
        return nullptr;
    }
    return reader;
}

bool Library::addReader(Reader* reader, std::string& error)
{
    if (reader == nullptr)
    {
        error = "借阅人对象为空";
        return false;
    }
    const std::string id = trimText(reader->id());
    if (id.empty())
    {
        delete reader;
        error = "账号不能为空";
        return false;
    }
    if (findReader(id) != nullptr)
    {
        delete reader;
        error = "账号 " + id + " 已存在";
        return false;
    }
    readers_.push_back(reader);
    persistQuietly();
    return true;
}

bool Library::removeReader(const std::string& id, std::string& error)
{
    const std::string key = trimText(id);
    Reader* reader = findReader(key);
    if (reader == nullptr)
    {
        error = "借阅人不存在";
        return false;
    }
    if (reader->isAdmin() && key == "admin")
    {
        error = "内置管理员账号不能删除";
        return false;
    }
    for (const Loan& loan : loans_)
    {
        if (!loan.isReturned() && loan.readerId() == key)
        {
            error = "该借阅人还有未归还的资源，不能删除";
            return false;
        }
    }
    for (auto it = readers_.begin(); it != readers_.end(); ++it)
    {
        if ((*it)->id() == key)
        {
            delete *it;
            readers_.erase(it);
            break;
        }
    }
    persistQuietly();
    return true;
}

// ===========================================================================
//  馆藏资源管理
// ===========================================================================

Resource* Library::findResource(int id) const
{
    for (Resource* resource : resources_)
    {
        if (resource->id() == id)
        {
            return resource;
        }
    }
    return nullptr;
}

int Library::nextResourceId() const
{
    int maxId = 0;
    for (const Resource* resource : resources_)
    {
        if (resource->id() > maxId)
        {
            maxId = resource->id();
        }
    }
    return maxId + 1;
}

std::vector<Resource*> Library::searchResources(const std::string& keyword) const
{
    std::vector<Resource*> result;
    const std::string key = trimText(keyword);
    if (key.empty())
    {
        return result;
    }
    const int keyId = toIntOrDefault(key, 0);
    for (Resource* resource : resources_)
    {
        bool hit = false;
        if (keyId > 0 && resource->id() == keyId)
        {
            hit = true;
        }
        if (!hit && resource->isbn() == key)
        {
            hit = true;
        }
        if (!hit && resource->title().find(key) != std::string::npos)
        {
            hit = true;
        }
        if (hit)
        {
            result.push_back(resource);
        }
    }
    return result;
}

bool Library::addResource(Resource* resource, std::string& error)
{
    if (resource == nullptr)
    {
        error = "资源对象为空";
        return false;
    }
    if (resource->id() <= 0)
    {
        delete resource;
        error = "资源编号必须是正整数";
        return false;
    }
    if (findResource(resource->id()) != nullptr)
    {
        const std::string idText = std::to_string(resource->id());
        delete resource;
        error = "资源编号 " + idText + " 已存在";
        return false;
    }
    resources_.push_back(resource);
    persistQuietly();
    return true;
}

bool Library::removeResource(int id, std::string& error)
{
    Resource* resource = findResource(id);
    if (resource == nullptr)
    {
        error = "资源不存在";
        return false;
    }
    for (const Loan& loan : loans_)
    {
        if (!loan.isReturned() && loan.resourceId() == id)
        {
            error = "该资源还有未归还的借阅记录，不能删除";
            return false;
        }
    }
    for (auto it = resources_.begin(); it != resources_.end(); ++it)
    {
        if ((*it)->id() == id)
        {
            delete *it;
            resources_.erase(it);
            break;
        }
    }
    persistQuietly();
    return true;
}

bool Library::updateResource(int id, const std::string& title, const std::string& author,
                             double price, int totalCopies, std::string& error)
{
    Resource* resource = findResource(id);
    if (resource == nullptr)
    {
        error = "资源不存在";
        return false;
    }
    int borrowed = 0;
    for (const Loan& loan : loans_)
    {
        if (!loan.isReturned() && loan.resourceId() == id)
        {
            ++borrowed;
        }
    }
    if (totalCopies < borrowed)
    {
        error = "总册数不能小于当前在借册数（在借 " + std::to_string(borrowed) + " 册）";
        return false;
    }
    resource->setTitle(title);
    resource->setAuthor(author);
    resource->setPrice(price);
    resource->setTotalCopies(totalCopies);
    recalculateAvailability();
    persistQuietly();
    return true;
}

// ===========================================================================
//  借还业务
// ===========================================================================

bool Library::borrow(const std::string& readerId, int resourceId, std::string& error)    // 借书七道检查：人 / 管理员 / 资源 / 冻结 / 重复 / 额度 / 册数
{
    error.clear();
    Reader* reader = findReader(readerId);
    if (reader == nullptr)
    {
        error = "借阅人不存在";
        return false;
    }
    if (reader->isAdmin())
    {
        error = "管理员不参与借阅业务";
        return false;
    }

    Resource* resource = findResource(resourceId);
    if (resource == nullptr)
    {
        error = "资源编号 " + std::to_string(resourceId) + " 不存在";
        return false;
    }

    // 1) 冻结检查：有未缴罚款，或名下有逾期未还
    std::string reason;
    if (borrowBlocked(readerId, reason))
    {
        error = reason;
        return false;
    }

    // 2) 重借检查
    for (const Loan& loan : loans_)
    {
        if (!loan.isReturned() && loan.readerId() == readerId && loan.resourceId() == resourceId)
        {
            error = "该资源已在你名下，未归还前不能重复借阅";
            return false;
        }
    }

    // 3) 额度检查：只有 countsTowardQuota() 为真的资源才占额度，电子资源自动跳过
    if (resource->countsTowardQuota())
    {
        const int used = activeQuotaUsed(readerId);
        if (used >= reader->maxBooks())
        {
            error = "借阅额度已满（上限 " + std::to_string(reader->maxBooks()) +
                    " 本，当前已借 " + std::to_string(used) + " 本）";
            return false;
        }
    }

    // 4) 册数检查
    if (!resource->canBeBorrowed())
    {
        error = "该资源当前无可借册数（馆藏 " + std::to_string(resource->totalCopies()) + " 册，已全部借出）";
        return false;
    }
    if (!resource->takeOneCopy())    // 扣减的是容器里指向的真实对象
    {
        error = "该资源当前无可借册数";
        return false;
    }

    const Date borrowDate = today_;
    const Date dueDate = borrowDate + resource->borrowDays();
    loans_.push_back(Loan(readerId, resourceId, borrowDate, dueDate));
    persistQuietly();
    return true;
}

bool Library::returnResource(const std::string& readerId, int resourceId,
                             std::string& error, double& fine)
{
    error.clear();
    fine = 0.0;

    int index = -1;
    for (int i = static_cast<int>(loans_.size()) - 1; i >= 0; --i)
    {
        if (!loans_[i].isReturned() &&
            loans_[i].readerId() == readerId &&
            loans_[i].resourceId() == resourceId)
        {
            index = i;
            break;
        }
    }
    if (index < 0)
    {
        error = "没有找到该借阅人名下这笔未归还的借阅记录";
        return false;
    }

    loans_[index].markReturned(today_);
    Resource* resource = findResource(resourceId);
    if (resource != nullptr)
    {
        resource->returnOneCopy();
    }
    fine = fineOf(loans_[index]);
    persistQuietly();
    return true;
}

std::vector<Loan> Library::loansOf(const std::string& readerId) const    // 按账号过滤，记录集中存放在 Library
{
    std::vector<Loan> result;
    const std::string key = trimText(readerId);
    for (const Loan& loan : loans_)
    {
        if (loan.readerId() == key)
        {
            result.push_back(loan);
        }
    }
    return result;
}

std::vector<Loan> Library::activeLoansOf(const std::string& readerId) const
{
    std::vector<Loan> result;
    const std::string key = trimText(readerId);
    for (const Loan& loan : loans_)
    {
        if (!loan.isReturned() && loan.readerId() == key)
        {
            result.push_back(loan);
        }
    }
    return result;
}

int Library::activeQuotaUsed(const std::string& readerId) const
{
    int used = 0;
    const std::string key = trimText(readerId);
    for (const Loan& loan : loans_)
    {
        if (loan.isReturned() || loan.readerId() != key)
        {
            continue;
        }
        const Resource* resource = findResource(loan.resourceId());
        if (resource != nullptr && resource->countsTowardQuota())
        {
            ++used;
        }
    }
    return used;
}

// ===========================================================================
//  罚款（全部现算，不落库）
// ===========================================================================

double Library::fineFor(const Resource* resource, int overdueDays)
{
    if (resource == nullptr || overdueDays <= 0)
    {
        return 0.0;
    }
    const double rate = resource->fineRatePerDay();    // 多态：图书 0.5、杂志 1.0、电子资源 0.0
    if (rate <= 0.0)
    {
        return 0.0;     // 电子资源：费率为 0，直接返回，不需要额外的类型判断
    }
    double amount = rate * overdueDays;
    double cap = resource->price();
    if (cap > 50.0)
    {
        cap = 50.0;
    }
    if (cap < 0.0)
    {
        cap = 0.0;
    }
    if (amount > cap)
    {
        amount = cap;   // 单本封顶
    }
    return amount;
}

double Library::fineOf(const Loan& loan) const
{
    const Resource* resource = findResource(loan.resourceId());
    return fineFor(resource, loan.overdueDays(today_));
}

double Library::unpaidFineOf(const std::string& readerId) const
{
    double total = 0.0;
    const std::string key = trimText(readerId);
    for (const Loan& loan : loans_)
    {
        if (loan.readerId() == key && loan.isReturned() && !loan.isFinePaid())
        {
            total += fineOf(loan);
        }
    }
    return total;
}

double Library::accruingFineOf(const std::string& readerId) const
{
    double total = 0.0;
    const std::string key = trimText(readerId);
    for (const Loan& loan : loans_)
    {
        if (loan.readerId() == key && !loan.isReturned())
        {
            total += fineOf(loan);
        }
    }
    return total;
}

bool Library::hasOverdueBooks(const std::string& readerId) const
{
    const std::string key = trimText(readerId);
    for (const Loan& loan : loans_)
    {
        if (loan.readerId() == key && !loan.isReturned() && loan.isOverdue(today_))
        {
            return true;
        }
    }
    return false;
}

bool Library::borrowBlocked(const std::string& readerId, std::string& reason) const
{
    const double unpaid = unpaidFineOf(readerId);
    if (unpaid > 0.0)
    {
        reason = "有未缴纳的罚款 " + formatMoney(unpaid) + " 元，请先到管理员处缴清";
        return true;
    }
    if (hasOverdueBooks(readerId))
    {
        reason = "名下有逾期未归还的资源，请先归还后再借阅";
        return true;
    }
    return false;
}

bool Library::payFine(const std::string& readerId, double& paid, std::string& error)
{
    error.clear();
    paid = 0.0;

    Reader* reader = findReader(readerId);
    if (reader == nullptr)
    {
        error = "借阅人不存在";
        return false;
    }

    const std::string key = trimText(readerId);
    double total = 0.0;
    for (Loan& loan : loans_)
    {
        if (loan.readerId() == key && loan.isReturned() && !loan.isFinePaid())
        {
            total += fineOf(loan);
            loan.markFinePaid();
        }
    }

    if (total <= 0.0)
    {
        error = "该借阅人当前没有待缴纳的罚款";
        return false;
    }
    paid = total;
    persistQuietly();
    return true;
}

// ===========================================================================
//  虚拟日期
// ===========================================================================

bool Library::setToday(const Date& date, std::string& error)
{
    error.clear();
    today_ = date;
    persistQuietly();
    return true;
}

void Library::advanceDays(int days)
{
    if (days <= 0)
    {
        return;
    }
    today_ += days;
    persistQuietly();
}
