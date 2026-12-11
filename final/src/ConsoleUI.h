#pragma once

// ============================================================================
//  ConsoleUI.h  --  控制台界面：登录、管理员端菜单、读者端菜单
//  界面层只负责"问和答"，所有业务规则都在 Library 里，方便单独测试。
// ============================================================================

#include <string>
#include <vector>

#include "Loan.h"

class Library;
class Reader;
class Resource;

class ConsoleUI
{
public:
    explicit ConsoleUI(Library& library);
    int run();

private:
    Library& library_;
    bool eofReached_;

    // ---- 顶层流程 ----
    void showBanner() const;
    Reader* loginPrompt();
    void adminMenu(Reader* admin);
    void readerMenu(Reader* reader);

    // ---- 管理员子菜单 ----
    void adminResourceMenu();
    void adminReaderMenu();
    void adminLoanMenu();
    void adminFineMenu();
    void adminSettingMenu();

    // ---- 读者功能 ----
    void readerSearch();
    void readerBorrow(Reader* reader);
    void readerReturn(Reader* reader);
    void readerMyLoans(Reader* reader);
    void readerMyFine(Reader* reader);

    // ---- 输出工具 ----
    static void clearScreen();
    void pause();
    static void printTitle(const std::string& title);
    static void printSeparator();
    void printResources(const std::vector<Resource*>& list) const;
    void printLoans(const std::vector<Loan>& loans) const;

    // ---- 输入工具 ----
    std::string readLine(const std::string& prompt);
    int readInt(const std::string& prompt, int defaultIfInvalid);
    double readDouble(const std::string& prompt, double defaultIfInvalid);
};
