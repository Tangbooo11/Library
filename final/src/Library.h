#pragma once

// ============================================================================
//  Library.h  --  图书馆组合类
//  组合关系：Library 拥有 vector<Resource*>（基类指针数组）、vector<Reader*>、
//  以及全部借阅记录 vector<Loan>。借阅记录只由 Library 统一持有，Reader 不存
//  loan，避免两边互相引用、深拷贝时互相牵连。
//  内存管理：裸 new / delete + 完整"大三"，析构时逐个 delete 基类指针，
//  依靠 Resource / Reader 的虚析构函数正确调用派生类析构。
// ============================================================================

#include <string>
#include <vector>

#include "Date.h"
#include "Loan.h"

class Resource;
class Reader;

class Library
{
public:
    explicit Library(const std::string& dataDir = "data");
    Library(const Library& other);              // 深拷贝：用 clone() 复制多态对象
    Library& operator=(const Library& other);
    ~Library();

    // ------------------------------------------------------------------
    //  存档（对应实验六：fstream + 文件流）
    // ------------------------------------------------------------------
    bool dataExists() const;
    bool loadAll(std::string& error);
    bool saveAll(std::string& error) const;
    void seedSampleData();
    bool resetToSampleData(std::string& error);

    // ------------------------------------------------------------------
    //  登录与借阅人
    // ------------------------------------------------------------------
    Reader* login(const std::string& id, const std::string& password) const;
    Reader* findReader(const std::string& id) const;
    const std::vector<Reader*>& readers() const { return readers_; }
    // 成功与失败都由 Library 接管指针（失败时内部 delete），调用方不要再 delete
    bool addReader(Reader* reader, std::string& error);
    bool removeReader(const std::string& id, std::string& error);

    // ------------------------------------------------------------------
    //  馆藏资源
    // ------------------------------------------------------------------
    const std::vector<Resource*>& resources() const { return resources_; }
    Resource* findResource(int id) const;
    std::vector<Resource*> searchResources(const std::string& keyword) const;
    int nextResourceId() const;
    // 成功与失败都由 Library 接管指针（失败时内部 delete），调用方不要再 delete
    bool addResource(Resource* resource, std::string& error);
    bool removeResource(int id, std::string& error);
    bool updateResource(int id, const std::string& title, const std::string& author,
                        double price, int totalCopies, std::string& error);

    // ------------------------------------------------------------------
    //  借还业务
    // ------------------------------------------------------------------
    bool borrow(const std::string& readerId, int resourceId, std::string& error);    // 借书的七道检查都在实现里，失败原因通过 error 引用带回
    bool returnResource(const std::string& readerId, int resourceId,
                        std::string& error, double& fine);
    const std::vector<Loan>& loans() const { return loans_; }
    std::vector<Loan> loansOf(const std::string& readerId) const;
    std::vector<Loan> activeLoansOf(const std::string& readerId) const;
    int activeQuotaUsed(const std::string& readerId) const;

    // ------------------------------------------------------------------
    //  罚款（全部现算，不落库）
    // ------------------------------------------------------------------
    double fineOf(const Loan& loan) const;
    double unpaidFineOf(const std::string& readerId) const;     // 已归还未缴
    double accruingFineOf(const std::string& readerId) const;   // 在借且已逾期的预估
    bool hasOverdueBooks(const std::string& readerId) const;
    bool borrowBlocked(const std::string& readerId, std::string& reason) const;
    bool payFine(const std::string& readerId, double& paid, std::string& error);

    // ------------------------------------------------------------------
    //  虚拟日期
    // ------------------------------------------------------------------
    const Date& today() const { return today_; }
    bool setToday(const Date& date, std::string& error);
    void advanceDays(int days);

private:
    std::string dataDir_;
    std::vector<Resource*> resources_;    // 组合：Library 拥有资源、读者、记录；记录集中放在 loans_，不挂在 Reader 上
    std::vector<Reader*> readers_;
    std::vector<Loan> loans_;
    Date today_;

    void clearAll();
    void copyFrom(const Library& other);
    void recalculateAvailability();
    std::string pathOf(const std::string& fileName) const;
    void persistQuietly() const;
    bool readLines(const std::string& fileName, std::vector<std::string>& lines) const;
    static double fineFor(const Resource* resource, int overdueDays);
};
