// ============================================================
//  main.cpp —— 程序入口
//  面向对象程序设计课程设计：图书馆借阅管理系统
// ============================================================
#include <fstream>
#include <iostream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

#include "ConsoleUI.h"
#include "Library.h"

namespace
{
// 存档随程序提供，程序只读不造。这里在几个常见位置里挑一个真正存在 data\ 的，
// 这样无论是在工程目录里跑、还是在 bin\ 或 bin\Debug\ 里双击 exe 都能读到数据。
std::string pickDataDir()
{
    const std::string candidates[] = { "data", "..\\data", "..\\..\\data" };
    for (const std::string& dir : candidates)
    {
        std::ifstream probe(dir + "\\resources.txt");
        if (probe.is_open())
        {
            return dir;
        }
    }
    return "data";      // 一个都没有：仍然按 data\ 报错，提示最直观
}
}   // namespace

int main()
{
#ifdef _WIN32
    // 源码与输出均为 UTF-8，控制台需要切到 65001 才能正确显示中文
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    const std::string dataDir = pickDataDir();
    Library library(dataDir);

    std::string error;

    if (!library.loadAll(error))    // 启动只读取 data\ 下的存档，缺文件则报错退出
    {
        std::cerr << "  [错误] 载入数据失败：" << error << "\n";
        std::cerr << "  请确认存在 data\\resources.txt、readers.txt、loans.txt、config.txt。\n";
        return 1;
    }
    if (!error.empty())
    {
        std::cout << "  [提示] " << error << "\n";
    }

    ConsoleUI ui(library);
    return ui.run();
}
