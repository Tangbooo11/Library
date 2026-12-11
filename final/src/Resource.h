#pragma once

// ============================================================================
//  Resource.h  --  馆藏资源继承线
//       Resource （抽象基类，馆藏共有属性 + 借阅策略虚函数）
//          ├── Book     一般图书
//          ├── Magazine 杂志
//          └── EBook    电子资源（只能在线阅读：不占额度、不产生罚款）
//  类声明全部写在 .h，成员函数定义全部写在 Resource.cpp。
// ============================================================================

#include <iosfwd>
#include <string>

class Resource
{
public:
    Resource();
    Resource(int id, const std::string& isbn, const std::string& title,
             const std::string& author, const std::string& publisher,
             double price, int year, int totalCopies);
    Resource(const Resource& other);
    Resource& operator=(const Resource& other);
    virtual ~Resource();    // 虚析构：delete 基类指针时能调用派生类析构

    // ---- 访问器 ----
    int id() const { return id_; }
    const std::string& isbn() const { return isbn_; }
    const std::string& title() const { return title_; }
    const std::string& author() const { return author_; }
    const std::string& publisher() const { return publisher_; }
    double price() const { return price_; }
    int year() const { return year_; }
    int totalCopies() const { return totalCopies_; }
    int availableCopies() const { return availableCopies_; }
    int borrowedCopies() const { return totalCopies_ - availableCopies_; }

    // ---- 修改器 ----
    void setTitle(const std::string& title) { title_ = title; }
    void setAuthor(const std::string& author) { author_ = author; }
    void setPublisher(const std::string& publisher) { publisher_ = publisher; }
    void setPrice(double price) { price_ = price; }
    void setYear(int year) { year_ = year; }
    void setTotalCopies(int totalCopies);
    // 加载存档后按在借记录重算可借册数
    void setAvailableCopies(int availableCopies);

    // ---- 借阅策略：由虚函数决定，调用方不写任何 if (类型) 判断 ----
    virtual std::string typeTag() const = 0;    // 纯虚：必须由派生类实现，含纯虚函数的类是抽象类
    virtual std::string typeName() const = 0;   // 界面显示用的中文类型名
    virtual int borrowDays() const = 0;         // 借期（天）
    virtual double fineRatePerDay() const;    // 普通虚函数：默认 0.5，子类可覆盖
    virtual bool countsTowardQuota() const;    // 是否占借阅额度，电子资源覆盖为 false
    virtual bool canBeBorrowed() const;         // 当前能否借出
    virtual Resource* clone() const = 0;        // 多态拷贝，供 Library 深拷贝使用

    // ---- 册数增减：借出一册 / 归还一册 ----
    bool takeOneCopy();
    void returnOneCopy();

    // ---- 显示与存档 ----
    virtual void display(std::ostream& os) const;
    void displayBrief(std::ostream& os) const;
    virtual void writeTo(std::ostream& os) const = 0;

    // 工厂函数：根据一行的类型标签创建对应的派生类对象（多态读盘）
    static Resource* createFromLine(const std::string& line);

protected:    // protected：派生类可直接访问，外部通过 getter
    int id_;
    std::string isbn_;
    std::string title_;
    std::string author_;
    std::string publisher_;
    double price_;
    int year_;
    int totalCopies_;
    int availableCopies_;
};

std::ostream& operator<<(std::ostream& os, const Resource& resource);

// ---------------------------------------------------------------------------
//  一般图书：借期 30 天，日罚金 0.5 元
// ---------------------------------------------------------------------------
class Book : public Resource    // 公有继承：Book 是一种 Resource
{
public:
    Book();
    Book(int id, const std::string& isbn, const std::string& title,
         const std::string& author, const std::string& publisher,
         double price, int year, int totalCopies);

    std::string typeTag() const override;
    std::string typeName() const override;
    int borrowDays() const override;
    Resource* clone() const override;
    void writeTo(std::ostream& os) const override;
};

// ---------------------------------------------------------------------------
//  杂志：借期短（7 天），日罚金翻倍（1.0 元），多一个"期号"字段
// ---------------------------------------------------------------------------
class Magazine : public Resource
{
public:
    Magazine();
    Magazine(int id, const std::string& isbn, const std::string& title,
             const std::string& author, const std::string& publisher,
             double price, int year, int totalCopies, int issue);

    int issue() const { return issue_; }
    void setIssue(int issue) { issue_ = issue; }

    std::string typeTag() const override;
    std::string typeName() const override;
    int borrowDays() const override;
    double fineRatePerDay() const override;
    Resource* clone() const override;
    void display(std::ostream& os) const override;
    void writeTo(std::ostream& os) const override;

private:
    int issue_;     // 期号
};

// ---------------------------------------------------------------------------
//  电子资源：只能在线阅读，不占借阅额度、不产生罚款，多一个"文件格式"字段
// ---------------------------------------------------------------------------
class EBook : public Resource
{
public:
    EBook();
    EBook(int id, const std::string& isbn, const std::string& title,
          const std::string& author, const std::string& publisher,
          double price, int year, int totalCopies, const std::string& format);

    const std::string& format() const { return format_; }
    void setFormat(const std::string& format) { format_ = format; }

    std::string typeTag() const override;
    std::string typeName() const override;
    int borrowDays() const override;
    double fineRatePerDay() const override;
    bool countsTowardQuota() const override;
    bool canBeBorrowed() const override;
    Resource* clone() const override;
    void display(std::ostream& os) const override;
    void writeTo(std::ostream& os) const override;

private:
    std::string format_;    // 文件格式，如 PDF / EPUB
};
