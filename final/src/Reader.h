#pragma once

// ============================================================================
//  Reader.h  --  借阅人继承线
//       Reader （抽象基类，账号 + 借阅权限参数）
//          ├── Student 学生（5 本 / 30 天）
//          ├── Teacher 教师（10 本 / 60 天）
//          └── Admin   管理员（不参与借阅，只管理系统）
//  差异通过基类的 maxBooks_ / borrowDays_ 数据成员表达，虚函数只负责角色识别与显示。
// ============================================================================

#include <iosfwd>
#include <string>

class Reader
{
public:
    Reader();
    Reader(const std::string& id, const std::string& name, const std::string& department,
           const std::string& password, int maxBooks, int borrowDays);
    Reader(const Reader& other);
    Reader& operator=(const Reader& other);
    virtual ~Reader();    // 虚析构：delete Reader* 时才能调到派生类析构

    // ---- 访问器 ----
    const std::string& id() const { return id_; }
    const std::string& name() const { return name_; }
    const std::string& department() const { return department_; }
    int maxBooks() const { return maxBooks_; }
    int borrowDays() const { return borrowDays_; }

    // ---- 修改器 ----
    void setName(const std::string& name) { name_ = name; }
    void setDepartment(const std::string& department) { department_ = department; }
    void setPassword(const std::string& password) { password_ = password; }
    void setMaxBooks(int maxBooks);
    void setBorrowDays(int borrowDays);

    bool checkPassword(const std::string& password) const { return password_ == password; }

    // ---- 由派生类决定的身份信息 ----
    virtual std::string roleName() const = 0;    // 角色名由派生类实现
    virtual std::string typeTag() const = 0;    // 存档用的类型标签
    virtual bool isAdmin() const;               // 管理员不参与借阅
    virtual Reader* clone() const = 0;

    // ---- 显示与存档 ----
    virtual void display(std::ostream& os) const;
    virtual void writeTo(std::ostream& os) const;

    // 工厂函数：根据一行的类型标签创建对应的派生类对象
    static Reader* createFromLine(const std::string& line);

protected:    // 借阅人只保存自身信息，借阅记录由 Library 统一管理
    std::string id_;
    std::string name_;
    std::string department_;
    std::string password_;
    int maxBooks_;
    int borrowDays_;
};

std::ostream& operator<<(std::ostream& os, const Reader& reader);

// ---------------------------------------------------------------------------
//  学生：最多借 5 本，借期 30 天
// ---------------------------------------------------------------------------
class Student : public Reader    // 默认参数即业务规则：学生 5 本 / 30 天
{
public:
    Student();
    Student(const std::string& id, const std::string& name, const std::string& department,
            const std::string& password, int maxBooks = 5, int borrowDays = 30);

    std::string roleName() const override;
    std::string typeTag() const override;
    Reader* clone() const override;
};

// ---------------------------------------------------------------------------
//  教师：最多借 10 本，借期 60 天
// ---------------------------------------------------------------------------
class Teacher : public Reader
{
public:
    Teacher();
    Teacher(const std::string& id, const std::string& name, const std::string& department,
            const std::string& password, int maxBooks = 10, int borrowDays = 60);

    std::string roleName() const override;
    std::string typeTag() const override;
    Reader* clone() const override;
};

// ---------------------------------------------------------------------------
//  管理员：不借书，只管理系统
// ---------------------------------------------------------------------------
class Admin : public Reader
{
public:
    Admin();
    Admin(const std::string& id, const std::string& name, const std::string& department,
          const std::string& password);

    std::string roleName() const override;
    std::string typeTag() const override;
    bool isAdmin() const override;
    Reader* clone() const override;
};
