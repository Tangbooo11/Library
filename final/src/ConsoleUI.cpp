#include "ConsoleUI.h"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "Library.h"
#include "Loan.h"
#include "Reader.h"
#include "Resource.h"
#include "TextUtil.h"

// ===========================================================================
//  构造与主流程
// ===========================================================================

ConsoleUI::ConsoleUI(Library& library) : library_(library), eofReached_(false)
{
}

int ConsoleUI::run()
{
    while (!eofReached_)
    {
        clearScreen();
        showBanner();
        std::cout << "  1. 登录\n";
        std::cout << "  0. 退出系统\n";
        printSeparator();

        const int choice = readInt("  请选择：", -1);
        if (eofReached_)
        {
            break;
        }
        if (choice == 0)
        {
            std::string error;
            if (library_.saveAll(error))
            {
                std::cout << "\n  数据已保存，再见。\n";
            }
            else
            {
                std::cout << "\n  保存失败：" << error << "\n";
            }
            return 0;
        }
        if (choice != 1)
        {
            std::cout << "  无效的选项。\n";
            pause();
            continue;
        }

        Reader* reader = loginPrompt();
        if (reader == nullptr)
        {
            pause();
            continue;
        }
        pause();

        if (reader->isAdmin())
        {
            adminMenu(reader);
        }
        else
        {
            readerMenu(reader);
        }
    }
    return 0;
}

void ConsoleUI::showBanner() const
{
    std::cout << "\n";
    printTitle("图书馆借阅管理系统");
    std::cout << "  当前日期（虚拟时间）：" << library_.today() << "\n";
    printSeparator();
}

Reader* ConsoleUI::loginPrompt()
{
    printTitle("登录");
    const std::string id = readLine("  账号：");
    if (eofReached_)
    {
        return nullptr;
    }
    if (id.empty())
    {
        std::cout << "  账号不能为空。\n";
        return nullptr;
    }
    const std::string password = readLine("  密码：");
    if (eofReached_)
    {
        return nullptr;
    }

    Reader* reader = library_.login(id, password);
    if (reader == nullptr)
    {
        std::cout << "  账号或密码错误。\n";
        return nullptr;
    }
    std::cout << "  登录成功，欢迎你，" << reader->name()
              << "（" << reader->roleName() << "）。\n";
    return reader;
}

// ===========================================================================
//  管理员端
// ===========================================================================

void ConsoleUI::adminMenu(Reader* admin)
{
    (void)admin;
    while (!eofReached_)
    {
        clearScreen();
        printTitle("管理员控制台");
        std::cout << "  当前日期（虚拟时间）：" << library_.today() << "\n";
        printSeparator();
        std::cout << "  1. 图书管理\n";
        std::cout << "  2. 借阅人管理\n";
        std::cout << "  3. 借还业务（代借 / 代还 / 查看全部借阅）\n";
        std::cout << "  4. 罚款结算\n";
        std::cout << "  5. 系统设置（虚拟日期 / 重置样例数据）\n";
        std::cout << "  0. 保存并退出登录\n";
        printSeparator();

        const int choice = readInt("  请选择：", -1);
        if (eofReached_)
        {
            return;
        }
        switch (choice)
        {
        case 1:
            adminResourceMenu();
            break;
        case 2:
            adminReaderMenu();
            break;
        case 3:
            adminLoanMenu();
            break;
        case 4:
            adminFineMenu();
            break;
        case 5:
            adminSettingMenu();
            break;
        case 0:
        {
            std::string error;
            if (!library_.saveAll(error))
            {
                std::cout << "  保存失败：" << error << "\n";
            }
            pause();
            return;
        }
        default:
            std::cout << "  无效的选项。\n";
            pause();
            break;
        }
    }
}

void ConsoleUI::adminResourceMenu()
{
    while (!eofReached_)
    {
        clearScreen();
        printTitle("图书管理");
        std::cout << "  1. 列出全部馆藏\n";
        std::cout << "  2. 按编号 / ISBN / 书名查找\n";
        std::cout << "  3. 新增资源\n";
        std::cout << "  4. 修改资源\n";
        std::cout << "  5. 删除资源\n";
        std::cout << "  0. 返回上一级\n";
        printSeparator();

        const int choice = readInt("  请选择：", -1);
        if (eofReached_)
        {
            return;
        }
        switch (choice)
        {
        case 1:
        {
            clearScreen();
            printTitle("馆藏清单");
            printResources(library_.resources());
            pause();
            break;
        }
        case 2:
        {
            clearScreen();
            printTitle("查找资源");
            const std::string key = readLine("  请输入编号 / ISBN / 书名关键字：");
            if (eofReached_)
            {
                return;
            }
            std::vector<Resource*> found = library_.searchResources(key);
            if (found.empty())
            {
                std::cout << "  没有找到匹配的资源。\n";
            }
            else
            {
                printResources(found);
            }
            pause();
            break;
        }
        case 3:
        {
            clearScreen();
            printTitle("新增资源");
            std::cout << "  类型：1 一般图书   2 杂志   3 电子资源\n";
            const int type = readInt("  请选择类型：", 0);
            if (eofReached_)
            {
                return;
            }
            if (type < 1 || type > 3)
            {
                std::cout << "  无效的类型。\n";
                pause();
                break;
            }
            std::cout << "  提示：建议使用资源编号 " << library_.nextResourceId() << "\n";
            const int id = readInt("  资源编号：", 0);
            const std::string isbn = readLine("  ISBN：");
            const std::string title = readLine("  书名：");
            const std::string author = readLine("  作者：");
            const std::string publisher = readLine("  出版社：");
            const double price = readDouble("  价格（元）：", -1.0);
            const int year = readInt("  出版年份：", 0);
            const int copies = readInt("  馆藏册数：", 0);
            if (eofReached_)
            {
                return;
            }
            if (id <= 0)
            {
                std::cout << "  资源编号必须是正整数。\n";
                pause();
                break;
            }
            if (title.empty())
            {
                std::cout << "  书名不能为空。\n";
                pause();
                break;
            }
            if (copies <= 0)
            {
                std::cout << "  馆藏册数必须大于 0。\n";
                pause();
                break;
            }

            Resource* resource = nullptr;
            if (type == 1)
            {
                resource = new Book(id, isbn, title, author, publisher, price, year, copies);
            }
            else if (type == 2)
            {
                const int issue = readInt("  期号：", 0);
                if (eofReached_)
                {
                    return;
                }
                resource = new Magazine(id, isbn, title, author, publisher, price, year, copies, issue);
            }
            else
            {
                const std::string format = readLine("  文件格式（如 PDF / EPUB）：");
                if (eofReached_)
                {
                    return;
                }
                resource = new EBook(id, isbn, title, author, publisher, price, year, copies,
                                     format.empty() ? std::string("PDF") : format);
            }

            std::string error;
            if (library_.addResource(resource, error))
            {
                std::cout << "  新增成功。\n";
            }
            else
            {
                std::cout << "  新增失败：" << error << "\n";
            }
            pause();
            break;
        }
        case 4:
        {
            clearScreen();
            printTitle("修改资源");
            const int id = readInt("  要修改的资源编号：", 0);
            if (eofReached_)
            {
                return;
            }
            Resource* resource = library_.findResource(id);
            if (resource == nullptr)
            {
                std::cout << "  资源编号 " << id << " 不存在。\n";
                pause();
                break;
            }
            std::cout << "  当前信息：\n";
            resource->display(std::cout);
            std::cout << "  （下面每项直接回车表示保持原值）\n";

            std::string title = readLine("  新书名：");
            if (title.empty())
            {
                title = resource->title();
            }
            std::string author = readLine("  新作者：");
            if (author.empty())
            {
                author = resource->author();
            }
            const double price = readDouble("  新价格：", resource->price());
            const int copies = readInt("  新馆藏册数：", resource->totalCopies());
            if (eofReached_)
            {
                return;
            }

            std::string error;
            if (library_.updateResource(id, title, author, price, copies, error))
            {
                std::cout << "  修改成功。\n";
            }
            else
            {
                std::cout << "  修改失败：" << error << "\n";
            }
            pause();
            break;
        }
        case 5:
        {
            clearScreen();
            printTitle("删除资源");
            const int id = readInt("  要删除的资源编号：", 0);
            if (eofReached_)
            {
                return;
            }
            Resource* resource = library_.findResource(id);
            if (resource == nullptr)
            {
                std::cout << "  资源编号 " << id << " 不存在。\n";
                pause();
                break;
            }
            std::cout << "  即将删除：";
            resource->displayBrief(std::cout);
            std::cout << "\n";
            const std::string confirm = readLine("  确认删除？(y/N)：");
            if (confirm != "y" && confirm != "Y")
            {
                std::cout << "  已取消。\n";
                pause();
                break;
            }
            std::string error;
            if (library_.removeResource(id, error))
            {
                std::cout << "  删除成功。\n";
            }
            else
            {
                std::cout << "  删除失败：" << error << "\n";
            }
            pause();
            break;
        }
        case 0:
            return;
        default:
            std::cout << "  无效的选项。\n";
            pause();
            break;
        }
    }
}

void ConsoleUI::adminReaderMenu()
{
    while (!eofReached_)
    {
        clearScreen();
        printTitle("借阅人管理");
        std::cout << "  1. 列出全部借阅人\n";
        std::cout << "  2. 新增借阅人\n";
        std::cout << "  3. 删除借阅人\n";
        std::cout << "  0. 返回上一级\n";
        printSeparator();

        const int choice = readInt("  请选择：", -1);
        if (eofReached_)
        {
            return;
        }
        switch (choice)
        {
        case 1:
        {
            clearScreen();
            printTitle("借阅人清单");
            const std::vector<Reader*>& readers = library_.readers();
            if (readers.empty())
            {
                std::cout << "  （没有借阅人）\n";
            }
            for (const Reader* reader : readers)
            {
                std::cout << "  [" << reader->id() << "] " << reader->name()
                          << " | " << reader->roleName()
                          << " | " << reader->department()
                          << " | 已借 " << library_.activeQuotaUsed(reader->id())
                          << " 本（上限 " << reader->maxBooks() << "）\n";
            }
            pause();
            break;
        }
        case 2:
        {
            clearScreen();
            printTitle("新增借阅人");
            std::cout << "  类型：1 学生（5 本 / 30 天）   2 教师（10 本 / 60 天）\n";
            const int type = readInt("  请选择类型：", 0);
            if (eofReached_)
            {
                return;
            }
            if (type != 1 && type != 2)
            {
                std::cout << "  无效的类型。\n";
                pause();
                break;
            }
            const std::string id = readLine("  账号（学号 / 工号）：");
            const std::string name = readLine("  姓名：");
            const std::string department = readLine("  院系：");
            const std::string password = readLine("  初始密码：");
            const int maxBooks = readInt("  最大借阅数量：", type == 2 ? 10 : 5);
            const int borrowDays = readInt("  借期（天）：", type == 2 ? 60 : 30);
            if (eofReached_)
            {
                return;
            }
            if (id.empty() || name.empty())
            {
                std::cout << "  账号和姓名不能为空。\n";
                pause();
                break;
            }

            Reader* reader = nullptr;
            if (type == 1)
            {
                reader = new Student(id, name, department, password, maxBooks, borrowDays);
            }
            else
            {
                reader = new Teacher(id, name, department, password, maxBooks, borrowDays);
            }

            std::string error;
            if (library_.addReader(reader, error))
            {
                std::cout << "  新增成功。\n";
            }
            else
            {
                std::cout << "  新增失败：" << error << "\n";
            }
            pause();
            break;
        }
        case 3:
        {
            clearScreen();
            printTitle("删除借阅人");
            const std::string id = readLine("  要删除的账号：");
            if (eofReached_)
            {
                return;
            }
            std::string error;
            if (library_.removeReader(id, error))
            {
                std::cout << "  删除成功。\n";
            }
            else
            {
                std::cout << "  删除失败：" << error << "\n";
            }
            pause();
            break;
        }
        case 0:
            return;
        default:
            std::cout << "  无效的选项。\n";
            pause();
            break;
        }
    }
}

void ConsoleUI::adminLoanMenu()
{
    while (!eofReached_)
    {
        clearScreen();
        printTitle("借还业务");
        std::cout << "  1. 代借（为某个借阅人办理借阅）\n";
        std::cout << "  2. 代还（为某个借阅人办理归还）\n";
        std::cout << "  3. 查看全部借阅记录\n";
        std::cout << "  0. 返回上一级\n";
        printSeparator();

        const int choice = readInt("  请选择：", -1);
        if (eofReached_)
        {
            return;
        }
        switch (choice)
        {
        case 1:
        {
            clearScreen();
            printTitle("代借");
            const std::string account = readLine("  借阅人账号：");
            if (eofReached_)
            {
                return;
            }
            std::cout << "  当前馆藏：\n";
            printResources(library_.resources());
            const int resourceId = readInt("\n  要借出的资源编号：", 0);
            if (eofReached_)
            {
                return;
            }
            std::string error;
            if (library_.borrow(account, resourceId, error))
            {
                Resource* resource = library_.findResource(resourceId);
                const int days = (resource != nullptr) ? resource->borrowDays() : 0;
                std::cout << "  代借成功，借出日期 " << library_.today()
                          << "，应还日期 " << (library_.today() + days) << "\n";
            }
            else
            {
                std::cout << "  代借失败：" << error << "\n";
            }
            pause();
            break;
        }
        case 2:
        {
            clearScreen();
            printTitle("代还");
            const std::string account = readLine("  借阅人账号：");
            if (eofReached_)
            {
                return;
            }
            std::vector<Loan> active = library_.activeLoansOf(account);
            if (active.empty())
            {
                std::cout << "  该借阅人当前没有在借的资源。\n";
                pause();
                break;
            }
            std::cout << "  该借阅人在借：\n";
            printLoans(active);
            const int resourceId = readInt("\n  要归还的资源编号：", 0);
            if (eofReached_)
            {
                return;
            }
            double fine = 0.0;
            std::string error;
            if (library_.returnResource(account, resourceId, error, fine))
            {
                std::cout << "  代还成功，归还日期 " << library_.today() << "\n";
                if (fine > 0.0)
                {
                    std::cout << "  产生逾期罚款 " << formatMoney(fine)
                              << " 元，尚未缴纳。\n";
                }
                else
                {
                    std::cout << "  未产生罚款。\n";
                }
            }
            else
            {
                std::cout << "  代还失败：" << error << "\n";
            }
            pause();
            break;
        }
        case 3:
        {
            clearScreen();
            printTitle("全部借阅记录");
            printLoans(library_.loans());
            pause();
            break;
        }
        case 0:
            return;
        default:
            std::cout << "  无效的选项。\n";
            pause();
            break;
        }
    }
}

void ConsoleUI::adminFineMenu()
{
    while (!eofReached_)
    {
        clearScreen();
        printTitle("罚款结算");
        std::cout << "  1. 查看全部欠款与逾期情况\n";
        std::cout << "  2. 收缴某位借阅人的罚款\n";
        std::cout << "  0. 返回上一级\n";
        printSeparator();

        const int choice = readInt("  请选择：", -1);
        if (eofReached_)
        {
            return;
        }
        switch (choice)
        {
        case 1:
        {
            clearScreen();
            printTitle("欠款与逾期");
            bool any = false;
            for (const Reader* reader : library_.readers())
            {
                if (reader->isAdmin())
                {
                    continue;
                }
                const double unpaid = library_.unpaidFineOf(reader->id());
                const double accruing = library_.accruingFineOf(reader->id());
                const bool overdue = library_.hasOverdueBooks(reader->id());
                if (unpaid <= 0.0 && accruing <= 0.0 && !overdue)
                {
                    continue;
                }
                any = true;
                std::cout << "  " << reader->id() << " " << reader->name()
                          << "（" << reader->roleName() << "）\n";
                if (unpaid > 0.0)
                {
                    std::cout << "      已归还待缴罚款：" << formatMoney(unpaid) << " 元\n";
                }
                if (accruing > 0.0)
                {
                    std::cout << "      在借逾期预估：" << formatMoney(accruing) << " 元\n";
                }
                if (overdue)
                {
                    std::cout << "      状态：名下有逾期未还，借阅已冻结\n";
                }
            }
            if (!any)
            {
                std::cout << "  当前没有任何欠款或逾期记录。\n";
            }
            pause();
            break;
        }
        case 2:
        {
            clearScreen();
            printTitle("收缴罚款");
            const std::string account = readLine("  借阅人账号：");
            if (eofReached_)
            {
                return;
            }
            double paid = 0.0;
            std::string error;
            if (library_.payFine(account, paid, error))
            {
                std::cout << "  已收缴 " << formatMoney(paid) << " 元，该借阅人罚款已清零。\n";
            }
            else
            {
                std::cout << "  收缴失败：" << error << "\n";
            }
            pause();
            break;
        }
        case 0:
            return;
        default:
            std::cout << "  无效的选项。\n";
            pause();
            break;
        }
    }
}

void ConsoleUI::adminSettingMenu()
{
    while (!eofReached_)
    {
        clearScreen();
        printTitle("系统设置");
        std::cout << "  当前日期（虚拟时间）：" << library_.today() << "\n";
        printSeparator();
        std::cout << "  1. 设置当前日期\n";
        std::cout << "  2. 日期前进 N 天\n";
        std::cout << "  3. 重置为样例数据\n";
        std::cout << "  0. 返回上一级\n";
        printSeparator();

        const int choice = readInt("  请选择：", -1);
        if (eofReached_)
        {
            return;
        }
        switch (choice)
        {
        case 1:
        {
            const std::string text = readLine("  新日期（YYYY-MM-DD）：");
            if (eofReached_)
            {
                return;
            }
            Date date;
            if (!Date::parse(text, date))
            {
                std::cout << "  日期格式不正确，请使用 YYYY-MM-DD。\n";
                pause();
                break;
            }
            std::string error;
            library_.setToday(date, error);
            std::cout << "  当前日期已设置为 " << library_.today()
                      << "，所有在借记录的逾期天数将按新日期重算。\n";
            pause();
            break;
        }
        case 2:
        {
            const int days = readInt("  前进天数：", 0);
            if (eofReached_)
            {
                return;
            }
            if (days <= 0)
            {
                std::cout << "  天数必须是正整数。\n";
                pause();
                break;
            }
            library_.advanceDays(days);
            std::cout << "  当前日期已变为 " << library_.today() << "\n";
            pause();
            break;
        }
        case 3:
        {
            const std::string confirm = readLine("  这会清除现有全部数据，确认？(y/N)：");
            if (eofReached_)
            {
                return;
            }
            if (confirm != "y" && confirm != "Y")
            {
                std::cout << "  已取消。\n";
                pause();
                break;
            }
            std::string error;
            if (library_.resetToSampleData(error))
            {
                std::cout << "  已重置为样例数据。\n";
            }
            else
            {
                std::cout << "  重置失败：" << error << "\n";
            }
            pause();
            break;
        }
        case 0:
            return;
        default:
            std::cout << "  无效的选项。\n";
            pause();
            break;
        }
    }
}

// ===========================================================================
//  读者端
// ===========================================================================

void ConsoleUI::readerMenu(Reader* reader)
{
    while (!eofReached_)
    {
        clearScreen();
        printTitle("读者服务");
        std::cout << "  " << reader->name() << "（" << reader->roleName() << "），"
                  << "已借 " << library_.activeQuotaUsed(reader->id())
                  << " 本，上限 " << reader->maxBooks() << " 本\n";
        std::cout << "  当前日期（虚拟时间）：" << library_.today() << "\n";
        printSeparator();
        std::cout << "  1. 查询图书\n";
        std::cout << "  2. 借书\n";
        std::cout << "  3. 还书\n";
        std::cout << "  4. 我的借阅与历史\n";
        std::cout << "  5. 我的罚款\n";
        std::cout << "  0. 退出登录\n";
        printSeparator();

        const int choice = readInt("  请选择：", -1);
        if (eofReached_)
        {
            return;
        }
        switch (choice)
        {
        case 1:
            readerSearch();
            break;
        case 2:
            readerBorrow(reader);
            break;
        case 3:
            readerReturn(reader);
            break;
        case 4:
            readerMyLoans(reader);
            break;
        case 5:
            readerMyFine(reader);
            break;
        case 0:
            return;
        default:
            std::cout << "  无效的选项。\n";
            pause();
            break;
        }
    }
}

void ConsoleUI::readerSearch()
{
    clearScreen();
    printTitle("查询图书");
    const std::string key = readLine("  请输入编号 / ISBN / 书名关键字（直接回车查看全部）：");
    if (eofReached_)
    {
        return;
    }
    if (key.empty())
    {
        printResources(library_.resources());
    }
    else
    {
        std::vector<Resource*> found = library_.searchResources(key);
        if (found.empty())
        {
            std::cout << "  没有找到匹配的资源。\n";
        }
        else
        {
            printResources(found);
        }
    }
    pause();
}

void ConsoleUI::readerBorrow(Reader* reader)
{
    clearScreen();
    printTitle("借书");
    printResources(library_.resources());
    std::cout << "\n  你的额度：上限 " << reader->maxBooks() << " 本，已借 "
              << library_.activeQuotaUsed(reader->id())
              << " 本（电子资源不占额度）\n";

    const int resourceId = readInt("  要借阅的资源编号：", 0);
    if (eofReached_)
    {
        return;
    }

    std::string error;
    if (!library_.borrow(reader->id(), resourceId, error))
    {
        std::cout << "  借阅失败：" << error << "\n";
        pause();
        return;
    }

    Resource* resource = library_.findResource(resourceId);
    const int days = (resource != nullptr) ? resource->borrowDays() : 0;
    std::cout << "  借阅成功！借出日期 " << library_.today()
              << "，应还日期 " << (library_.today() + days) << "\n";
    if (resource != nullptr && !resource->countsTowardQuota())
    {
        std::cout << "  （电子资源为在线阅读，不占借阅额度，也不会产生罚款）\n";
    }
    pause();
}

void ConsoleUI::readerReturn(Reader* reader)
{
    clearScreen();
    printTitle("还书");
    std::vector<Loan> active = library_.activeLoansOf(reader->id());
    if (active.empty())
    {
        std::cout << "  你当前没有在借的资源。\n";
        pause();
        return;
    }
    std::cout << "  你当前在借：\n";
    printLoans(active);

    const int resourceId = readInt("\n  要归还的资源编号：", 0);
    if (eofReached_)
    {
        return;
    }

    double fine = 0.0;
    std::string error;
    if (!library_.returnResource(reader->id(), resourceId, error, fine))
    {
        std::cout << "  归还失败：" << error << "\n";
        pause();
        return;
    }

    std::cout << "  归还成功，归还日期 " << library_.today() << "\n";
    if (fine > 0.0)
    {
        std::cout << "  产生逾期罚款 " << formatMoney(fine)
                  << " 元，请到管理员处缴纳后再借新书。\n";
    }
    else
    {
        std::cout << "  未产生罚款。\n";
    }
    pause();
}

void ConsoleUI::readerMyLoans(Reader* reader)
{
    clearScreen();
    printTitle("我的借阅与历史");

    const std::vector<Loan> all = library_.loansOf(reader->id());
    if (all.empty())
    {
        std::cout << "  暂无任何借阅记录。\n";
        pause();
        return;
    }

    std::cout << "  —— 当前在借 ——\n";
    bool anyActive = false;
    for (const Loan& loan : all)
    {
        if (!loan.isReturned())
        {
            anyActive = true;
            printLoans(std::vector<Loan>(1, loan));
        }
    }
    if (!anyActive)
    {
        std::cout << "  （无）\n";
    }

    std::cout << "\n  —— 历史记录（已归还）——\n";
    bool anyHistory = false;
    for (const Loan& loan : all)
    {
        if (loan.isReturned())
        {
            anyHistory = true;
            printLoans(std::vector<Loan>(1, loan));
        }
    }
    if (!anyHistory)
    {
        std::cout << "  （无）\n";
    }
    pause();
}

void ConsoleUI::readerMyFine(Reader* reader)
{
    clearScreen();
    printTitle("我的罚款");
    const double unpaid = library_.unpaidFineOf(reader->id());
    const double accruing = library_.accruingFineOf(reader->id());
    std::cout << "  已归还待缴罚款：" << formatMoney(unpaid) << " 元\n";
    std::cout << "  在借逾期预估：" << formatMoney(accruing) << " 元\n";
    std::cout << "  罚款规则：一般图书 0.5 元/天、杂志 1.0 元/天，"
                 "单本封顶 min(书价, 50 元)，电子资源不罚款\n";

    std::string reason;
    if (library_.borrowBlocked(reader->id(), reason))
    {
        std::cout << "  借阅状态：已冻结 —— " << reason << "\n";
    }
    else
    {
        std::cout << "  借阅状态：正常\n";
    }
    pause();
}

// ===========================================================================
//  输出工具
// ===========================================================================

void ConsoleUI::clearScreen()
{
    std::system("cls");
}

void ConsoleUI::pause()
{
    std::cout << "\n  按回车键继续...";
    std::string dummy;
    if (!std::getline(std::cin, dummy))
    {
        eofReached_ = true;
    }
    std::cout << "\n";
}

void ConsoleUI::printTitle(const std::string& title)
{
    std::cout << "  ==================================================\n";
    std::cout << "    " << title << "\n";
    std::cout << "  ==================================================\n";
}

void ConsoleUI::printSeparator()
{
    std::cout << "  --------------------------------------------------\n";
}

void ConsoleUI::printResources(const std::vector<Resource*>& list) const
{
    if (list.empty())
    {
        std::cout << "  （没有资源）\n";
        return;
    }
    for (const Resource* resource : list)
    {
        resource->displayBrief(std::cout);      // 通过基类指针调用，显示各自类型名
        std::cout << "\n";
    }
}

void ConsoleUI::printLoans(const std::vector<Loan>& loans) const
{
    if (loans.empty())
    {
        std::cout << "  （没有借阅记录）\n";
        return;
    }
    for (const Loan& loan : loans)
    {
        const Reader* reader = library_.findReader(loan.readerId());
        const Resource* resource = library_.findResource(loan.resourceId());
        std::cout << "  " << (reader != nullptr ? reader->name() : loan.readerId())
                  << "(" << loan.readerId() << ") ";
        if (resource != nullptr)
        {
            std::cout << "《" << resource->title() << "》";
        }
        else
        {
            std::cout << "《资源 " << loan.resourceId() << "》";
        }
        loan.display(std::cout, library_.today());

        const double fine = library_.fineOf(loan);
        if (fine > 0.0)
        {
            std::cout << " | 罚款 " << formatMoney(fine) << " 元"
                      << (loan.isFinePaid() ? "（已缴）" : "（未缴）");
        }
        std::cout << "\n";
    }
}

// ===========================================================================
//  输入工具
// ===========================================================================

std::string ConsoleUI::readLine(const std::string& prompt)
{
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line))
    {
        eofReached_ = true;
        return std::string();
    }
    return trimText(line);
}

int ConsoleUI::readInt(const std::string& prompt, int defaultIfInvalid)
{
    const std::string text = readLine(prompt);
    if (eofReached_ || text.empty())
    {
        return defaultIfInvalid;
    }
    return toIntOrDefault(text, defaultIfInvalid);
}

double ConsoleUI::readDouble(const std::string& prompt, double defaultIfInvalid)
{
    const std::string text = readLine(prompt);
    if (eofReached_ || text.empty())
    {
        return defaultIfInvalid;
    }
    return toDoubleOrDefault(text, defaultIfInvalid);
}
