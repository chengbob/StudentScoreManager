#ifndef SSM_UI_H
#define SSM_UI_H

#include <string>
#include <vector>

#include "linkedlist.h"

namespace ssm {

/** 颜色码，仅在真正的控制台窗口下生效（重定向到文件时不着色） */
enum Color { CLR_DEFAULT = 7, CLR_TITLE = 11, CLR_GOOD = 10, CLR_WARN = 12, CLR_HINT = 8 };

/** 控制台初始化：切到 UTF-8 代码页，记录是否为交互终端 */
void initConsole();

void setColor(Color c);
void resetColor();

/** 计算字符串在终端里的显示宽度（中文占 2 格，ASCII 占 1 格） */
int displayWidth(const std::string &s);
/** 按显示宽度右侧补空格 */
std::string padRight(const std::string &s, int width);
/** 按显示宽度截断（超出部分丢弃） */
std::string truncate(const std::string &s, int width);

/** 打印一行表格边框，如 ┌───┬───┐ */
void printBorder(const char *left, const char *mid, const char *right,
                 const std::vector<int> &widths);

/**
 * 打印一张带边框的表格。
 * @param headers  表头
 * @param rows     数据行，每行长度应与表头一致
 * @param minWidths 每列最小宽度，可传空 vector
 */
void printTable(const std::vector<std::string> &headers,
                const std::vector<std::vector<std::string>> &rows,
                const std::vector<int> &minWidths);

/** 打印主菜单 */
void showMenu(int count, int warningCount, bool dirty, const std::string &dataPath);

/** 打印一行分隔线 */
void printSeparator();

/** 读取一行输入（去掉首尾空白与 \r） */
std::string readLine(const std::string &prompt);

/**
 * 读取整数，范围 [lo,hi]，非法输入会重新提示。
 * 输入流结束（Ctrl+Z / EOF）时返回 lo-1。
 */
int readInt(const std::string &prompt, int lo, int hi);

/** 读取一个 [0,100] 的分数，非法输入重新提示 */
double readScore(const std::string &prompt);

/** y/n 确认 */
bool askYesNo(const std::string &prompt);

/** 按任意键继续 */
void pauseScreen();

/** 把学生记录格式化为表格行 */
std::vector<std::string> tableRow(const Student &s);

/** 表头 */
std::vector<std::string> tableHeader();

/** 打印一名学生的详细信息 */
void printStudentDetail(const Student &s);

} // namespace ssm

#endif // SSM_UI_H
