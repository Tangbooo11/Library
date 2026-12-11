// ============================================================
//  tests/selftest.cpp  —  自动化验收程序（不参与主程序）
//  覆盖：样例数据 / 存档往返 / 登录 / 借书各拒绝分支 / 额度 /
//        电子资源特例 / 逾期罚款 / 冻结与解冻 / 杂志费率 /
//        深拷贝隔离 / 多态存档格式
//  编译：build.bat 会同时生成 bin\selftest.exe
//  运行：bin\selftest.exe   （数据写入临时目录 data_selftest）
// ============================================================
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "../src/Library.h"
#include "../src/Reader.h"
#include "../src/Resource.h"

namespace
{
    int g_pass = 0;
    int g_fail = 0;

    void check(bool ok, const std::string& what)
    {
        if (ok)
        {
            ++g_pass;
            std::cout << "  [PASS] " << what << "\n";
        }
        else
        {
            ++g_fail;
            std::cout << "  [FAIL] " << what << "\n";
        }
    }

    bool nearly(double a, double b)
    {
        return std::fabs(a - b) < 1e-6;
    }

    void section(const std::string& title)
    {
        std::cout << "\n---- " << title << " ----\n";
    }
}

int main()
{
    const std::string dir = "data_selftest";
    std::filesystem::remove_all(dir);   // 每次都从干净状态开始

    std::cout << "==========================================\n"
              << "  图书馆借阅管理系统 — 自动化验收测试\n"
              << "==========================================\n";

    std::string error;

    // ---------------------------------------------------------------
    section("1. 样例数据与存档往返");
    // ---------------------------------------------------------------
    Library lib(dir);
    check(!lib.dataExists(), "初始状态：尚无存档文件");

    lib.seedSampleData();
    check(lib.resources().size() == 12, "样例馆藏 12 条");
    check(lib.readers().size() == 4, "样例借阅人 4 个");
    check(lib.saveAll(error), "首次保存存档成功");
    check(lib.dataExists(), "存档文件已生成");

    {
        Library reload(dir);
        check(reload.loadAll(error), "存档载入成功");
        check(reload.resources().size() == 12, "载入后馆藏 12 条");
        check(reload.readers().size() == 4, "载入后借阅人 4 个");
        check(reload.today() == Date(2026, 1, 1), "载入后虚拟日期仍为 2026-01-01");

        // 多态：同一个基类指针数组里能拿到不同派生类的行为
        check(reload.findResource(1)->typeName() == "一般图书", "资源 1 的多态类型名为一般图书");
        check(reload.findResource(9)->typeName() == "杂志", "资源 9 的多态类型名为杂志");
        check(reload.findResource(11)->typeName() == "电子资源", "资源 11 的多态类型名为电子资源");
        check(reload.findResource(9)->borrowDays() == 7, "杂志借期 7 天（虚函数）");
        check(reload.findResource(11)->countsTowardQuota() == false,
              "电子资源不占借阅额度（虚函数）");
    }

    // ---------------------------------------------------------------
    section("2. 登录");
    // ---------------------------------------------------------------
    check(lib.login("admin", "123456") != nullptr, "管理员账号密码正确可登录");
    check(lib.login("2024001", "123456") != nullptr, "学生账号密码正确可登录");
    check(lib.login("admin", "000000") == nullptr, "密码错误被拒绝");
    check(lib.login("nobody", "123456") == nullptr, "账号不存在被拒绝");
    check(lib.login("admin", "123456")->isAdmin(), "管理员角色识别正确");
    check(lib.login("T1001", "123456")->maxBooks() == 10, "教师可借本数为 10");

    // ---------------------------------------------------------------
    section("3. 借书与各类拒绝分支");
    // ---------------------------------------------------------------
    check(lib.borrow("2024001", 1, error), "学生借资源 1 成功");
    check(lib.findResource(1)->availableCopies() == 2, "资源 1 可借册数 3 -> 2");
    check(lib.findResource(1)->borrowedCopies() == 1, "资源 1 已借册数 1");

    check(!lib.borrow("2024001", 1, error), "重复借同一本被拒绝：" + error);

    check(lib.borrow("2024001", 7, error), "学生借资源 7（仅 1 册）成功");
    check(lib.findResource(7)->availableCopies() == 0, "资源 7 可借册数降为 0");
    check(!lib.borrow("2024002", 7, error), "册数为 0 时他人借书被拒绝：" + error);

    check(lib.borrow("2024001", 3, error), "借资源 3 成功");
    check(lib.borrow("2024001", 4, error), "借资源 4 成功");
    check(lib.borrow("2024001", 5, error), "借资源 5 成功");
    check(lib.activeQuotaUsed("2024001") == 5, "学生已用满 5 本借阅额度");
    check(!lib.borrow("2024001", 6, error), "额度已满时借第 6 本被拒绝：" + error);

    check(lib.borrow("2024001", 11, error), "额度已满仍可借电子资源 11");
    check(lib.activeQuotaUsed("2024001") == 5, "借电子资源后额度占用仍为 5");
    check(lib.borrow("2024002", 11, error), "另一读者也能借同一电子资源（不限份数）");

    check(!lib.borrow("admin", 2, error), "管理员不参与借阅：" + error);

    // ---------------------------------------------------------------
    section("4. 虚拟日期推进与逾期罚款");
    // ---------------------------------------------------------------
    lib.advanceDays(40);
    check(lib.today() == Date(2026, 2, 10), "日期前进 40 天到 2026-02-10");

    double fine = -1.0;
    check(lib.returnResource("2024001", 1, error, fine), "归还资源 1 成功");
    check(nearly(fine, 5.00), "逾期 10 天 x 0.5 元 = 5.00 元（实得 " + std::to_string(fine) + "）");
    check(lib.findResource(1)->availableCopies() == 3, "归还后可借册数恢复为 3");

    check(nearly(lib.unpaidFineOf("2024001"), 5.00), "学生欠款 5.00 元");
    check(lib.borrowBlocked("2024001", error), "有未缴罚款时被冻结借阅");
    check(!lib.borrow("2024001", 2, error), "冻结状态下借书被拒绝");

    // 电子资源：同样逾期 37 天，罚款必须为 0，且不需要任何类型判断
    fine = -1.0;
    check(lib.returnResource("2024001", 11, error, fine), "归还电子资源成功");
    check(nearly(fine, 0.0), "电子资源逾期不产生罚款（虚函数 fineRatePerDay = 0）");
    fine = -1.0;
    check(lib.returnResource("2024002", 11, error, fine), "另一读者归还电子资源成功");
    check(nearly(fine, 0.0), "电子资源罚款仍为 0");

    // ---------------------------------------------------------------
    section("5. 收缴罚款与解冻");
    // ---------------------------------------------------------------
    double paid = 0.0;
    check(lib.payFine("2024001", paid, error), "收缴学生罚款成功");
    check(nearly(paid, 5.00), "实收 5.00 元");
    check(nearly(lib.unpaidFineOf("2024001"), 0.0), "欠款清零");
    check(lib.hasOverdueBooks("2024001"), "但仍有逾期未还的书");
    check(lib.borrowBlocked("2024001", error), "逾期未还仍冻结借阅");
    check(!lib.borrow("2024001", 2, error), "仍冻结，借书被拒绝");

    double total = 0.0;
    const int overdueBooks[4] = { 7, 3, 4, 5 };
    for (int i = 0; i < 4; ++i)
    {
        double f = 0.0;
        check(lib.returnResource("2024001", overdueBooks[i], error, f), "归还逾期资源 " + std::to_string(overdueBooks[i]));
        check(nearly(f, 5.00), "该本罚款 5.00 元");
        total += f;
    }
    check(nearly(lib.unpaidFineOf("2024001"), 20.00), "累计欠款 20.00 元");

    paid = 0.0;
    check(lib.payFine("2024001", paid, error), "再次收缴罚款成功");
    check(nearly(paid, 20.00), "实收 20.00 元");
    check(!lib.borrowBlocked("2024001", error), "无欠款且无逾期后解除冻结");
    check(lib.borrow("2024001", 2, error), "解冻后可以正常借书");

    // ---------------------------------------------------------------
    section("6. 杂志费率翻倍");
    // ---------------------------------------------------------------
    check(lib.borrow("2024002", 9, error), "读者借杂志 9 成功（2026-02-10 借，02-17 到期）");
    lib.advanceDays(10);
    check(lib.today() == Date(2026, 2, 20), "日期前进 10 天到 2026-02-20");

    fine = -1.0;
    check(lib.returnResource("2024002", 9, error, fine), "归还杂志成功");
    check(nearly(fine, 3.00), "逾期 3 天 x 1.0 元 = 3.00 元（杂志费率翻倍）");

    // ---------------------------------------------------------------
    section("7. 保存后重新加载，数据一致");
    // ---------------------------------------------------------------
    const std::size_t loanCount = lib.loans().size();
    check(lib.saveAll(error), "保存全部数据成功");

    Library reload(dir);
    check(reload.loadAll(error), "重新载入成功");
    check(reload.resources().size() == 12, "馆藏条数一致（12）");
    check(reload.readers().size() == 4, "借阅人条数一致（4）");
    check(reload.loans().size() == loanCount, "借阅记录条数一致");
    check(reload.today() == Date(2026, 2, 20), "虚拟日期一致（2026-02-20）");
    check(reload.findResource(2)->availableCopies() == 1, "在借册数按记录重算正确");
    check(nearly(reload.unpaidFineOf("2024002"), 3.00),
          "罚款不落库，重载后按日期现算仍为 3.00 元");

    // ---------------------------------------------------------------
    section("8. 深拷贝与多态隔离（大三）");
    // ---------------------------------------------------------------
    Library copy(reload);
    check(copy.resources().size() == reload.resources().size(), "拷贝后馆藏条数相同");
    check(copy.findResource(1) != reload.findResource(1), "拷贝得到的是不同对象（深拷贝）");

    const Resource* original = reload.findResource(1);
    Resource* duplicated = original->clone();
    duplicated->setTitle("被改掉的书名");
    check(original->title() != "被改掉的书名", "修改 clone 副本不影响原对象");
    check(duplicated->typeTag() == original->typeTag(), "clone() 保持多态类型");
    delete duplicated;

    const Reader* originalReader = reload.findReader("2024001");
    Reader* duplicatedReader = originalReader->clone();
    duplicatedReader->setName("改名测试");
    check(originalReader->name() != "改名测试", "借阅人 clone 隔离正确");
    check(duplicatedReader->roleName() == "学生", "借阅人 clone 保持多态角色");
    delete duplicatedReader;

    // ---------------------------------------------------------------
    section("9. 存档文件格式：首字段类型标签");
    // ---------------------------------------------------------------
    {
        std::ifstream in(dir + "/resources.txt");
        std::string firstLine;
        std::getline(in, firstLine);
        bool hasMagazine = false;
        bool hasEbook = false;
        std::string line;
        while (std::getline(in, line))
        {
            if (line.rfind("MAGAZINE|", 0) == 0) hasMagazine = true;
            if (line.rfind("EBOOK|", 0) == 0) hasEbook = true;
        }
        check(firstLine.rfind("BOOK|", 0) == 0, "resources.txt 首行以 BOOK| 开头");
        check(hasMagazine, "resources.txt 含 MAGAZINE| 行（派生类数据已落盘）");
        check(hasEbook, "resources.txt 含 EBOOK| 行（派生类数据已落盘）");
    }

    // ---------------------------------------------------------------
    std::cout << "\n==========================================\n"
              << "  PASS " << g_pass << " / FAIL " << g_fail << "\n"
              << "==========================================\n";

    std::filesystem::remove_all(dir);
    return g_fail == 0 ? 0 : 1;
}
