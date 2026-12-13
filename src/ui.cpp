#include "ui.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <sstream>

#ifdef _WIN32
#include <io.h>
#include <windows.h>
#endif

namespace ssm {

namespace {

bool g_interactive = false;
#ifdef _WIN32
HANDLE g_console = INVALID_HANDLE_VALUE;
#endif

std::string repeatUnit(const std::string &unit, int times) {
    std::string out;
    for (int i = 0; i < times; ++i) {
        out += unit;
    }
    return out;
}

std::string trimText(const std::string &s) {
    const char *ws = " \t\r\n";
    std::string::size_type b = s.find_first_not_of(ws);
    if (b == std::string::npos) {
        return "";
    }
    std::string::size_type e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

std::string centerText(const std::string &s, int width) {
    int w = displayWidth(s);
    if (w >= width) {
        return truncate(s, width);
    }
    int left = (width - w) / 2;
    return std::string(static_cast<size_t>(left), ' ') + s +
           std::string(static_cast<size_t>(width - w - left), ' ');
}

/** 解码一个 UTF-8 字符，返回码点，len 为字节数 */
unsigned int decodeUtf8(const std::string &s, size_t pos, int &len) {
    unsigned char c = static_cast<unsigned char>(s[pos]);
    if (c < 0x80) {
        len = 1;
        return c;
    }
    unsigned int cp = 0;
    if ((c >> 5) == 0x6) {
        len = 2;
        cp = c & 0x1F;
    } else if ((c >> 4) == 0xE) {
        len = 3;
        cp = c & 0x0F;
    } else if ((c >> 3) == 0x1E) {
        len = 4;
        cp = c & 0x07;
    } else {
        len = 1;
        return '?';
    }
    // 继续读取后续的续字节（10xxxxxx），拼出完整码点
    for (int k = 1; k < len && pos + static_cast<size_t>(k) < s.size(); ++k) {
        cp = (cp << 6) | (static_cast<unsigned char>(s[pos + static_cast<size_t>(k)]) & 0x3F);
    }
    return cp;
}

bool isWide(unsigned int cp) {
    return (cp >= 0x1100 && cp <= 0x115F) || cp == 0x2329 || cp == 0x232A ||
           (cp >= 0x2E80 && cp <= 0xA4CF && cp != 0x303F) || (cp >= 0xAC00 && cp <= 0xD7A3) ||
           (cp >= 0xF900 && cp <= 0xFAFF) || (cp >= 0xFE30 && cp <= 0xFE6F) ||
           (cp >= 0xFF00 && cp <= 0xFF60) || (cp >= 0xFFE0 && cp <= 0xFFE6) ||
           (cp >= 0x20000 && cp <= 0x3FFFD);
}

} // namespace

void initConsole() {
#ifdef _WIN32
    // 源码、数据文件与终端统一使用 UTF-8，否则中文会显示成乱码
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    g_console = GetStdHandle(STD_OUTPUT_HANDLE);
    g_interactive = (_isatty(_fileno(stdout)) != 0);
#endif
    std::cout << std::unitbuf;
}

void setColor(Color c) {
#ifdef _WIN32
    if (g_interactive && g_console != INVALID_HANDLE_VALUE) {
        SetConsoleTextAttribute(g_console, static_cast<WORD>(c));
    }
#else
    (void)c;
#endif
}

void resetColor() { setColor(CLR_DEFAULT); }

int displayWidth(const std::string &s) {
    int width = 0;
    for (size_t i = 0; i < s.size();) {
        int len = 1;
        unsigned int cp = decodeUtf8(s, i, len);
        i += static_cast<size_t>(len);
        width += isWide(cp) ? 2 : 1;
    }
    return width;
}

std::string padRight(const std::string &s, int width) {
    int w = displayWidth(s);
    if (w >= width) {
        return s;
    }
    return s + std::string(static_cast<size_t>(width - w), ' ');
}

std::string truncate(const std::string &s, int width) {
    std::string out;
    int used = 0;
    for (size_t i = 0; i < s.size();) {
        int len = 1;
        unsigned int cp = decodeUtf8(s, i, len);
        int cw = isWide(cp) ? 2 : 1;
        if (used + cw > width) {
            break;
        }
        out.append(s, i, static_cast<size_t>(len));
        used += cw;
        i += static_cast<size_t>(len);
    }
    return out;
}

void printBorder(const char *left, const char *mid, const char *right, const std::vector<int> &widths) {
    std::cout << left;
    for (size_t i = 0; i < widths.size(); ++i) {
        std::cout << repeatUnit("─", widths[i] + 2);
        if (i + 1 < widths.size()) {
            std::cout << mid;
        }
    }
    std::cout << right << "\n";
}

void printTable(const std::vector<std::string> &headers, const std::vector<std::vector<std::string>> &rows,
                const std::vector<int> &minWidths) {
    if (headers.empty()) {
        return;
    }
    std::vector<int> widths(headers.size(), 0);
    for (size_t i = 0; i < headers.size(); ++i) {
        widths[i] = displayWidth(headers[i]);
        if (i < minWidths.size() && minWidths[i] > widths[i]) {
            widths[i] = minWidths[i];
        }
    }
    for (const auto &row : rows) {
        for (size_t i = 0; i < row.size() && i < widths.size(); ++i) {
            widths[i] = (std::max)(widths[i], displayWidth(row[i]));
        }
    }

    printBorder("┌", "┬", "┐", widths);
    std::cout << "│";
    for (size_t i = 0; i < headers.size(); ++i) {
        std::cout << " " << padRight(headers[i], widths[i]) << " │";
    }
    std::cout << "\n";
    printBorder("├", "┼", "┤", widths);
    for (const auto &row : rows) {
        std::cout << "│";
        for (size_t i = 0; i < widths.size(); ++i) {
            std::string cell = i < row.size() ? row[i] : "";
            std::cout << " " << padRight(cell, widths[i]) << " │";
        }
        std::cout << "\n";
    }
    printBorder("└", "┴", "┘", widths);
}

std::vector<std::string> tableHeader() {
    std::vector<std::string> h = {"学号", "姓名", "班级"};
    for (int i = 0; i < COURSE_COUNT; ++i) {
        h.push_back(COURSE_NAMES[i]);
    }
    h.push_back("总分");
    h.push_back("平均分");
    return h;
}

std::vector<std::string> tableRow(const Student &s) {
    std::vector<std::string> row;
    row.push_back(s.id);
    row.push_back(s.name);
    row.push_back(s.className);
    for (int i = 0; i < COURSE_COUNT; ++i) {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%.1f", s.scores[i]);
        row.push_back(buf);
    }
    char total[16];
    std::snprintf(total, sizeof(total), "%.1f", s.total());
    row.push_back(total);
    char avg[16];
    std::snprintf(avg, sizeof(avg), "%.1f", s.average());
    row.push_back(avg);
    return row;
}

void printStudentDetail(const Student &s) {
    const int kInner = 54; // 边框内宽度（不含左右竖线）
    auto row = [&](const std::string &text) {
        std::cout << "│" << padRight(text, kInner) << "│\n";
    };
    auto divider = [&](const std::string &title) {
        if (title.empty()) {
            std::cout << "├" << repeatUnit("─", kInner) << "┤\n";
            return;
        }
        int tw = displayWidth(title);
        int left = (kInner - tw) / 2;
        std::cout << "├" << repeatUnit("─", left) << title << repeatUnit("─", kInner - left - tw) << "┤\n";
    };

    std::cout << "\n┌" << repeatUnit("─", kInner) << "┐\n";
    divider(" 学 生 详 情 ");
    row(" 学号：" + s.id + "    姓名：" + s.name);
    row(" 班级：" + s.className);
    divider(" 各 科 成 绩 ");
    for (int i = 0; i < COURSE_COUNT; ++i) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%6.1f", s.scores[i]);
        std::string text = std::string(" ") + padRight(COURSE_NAMES[i], 10) + buf;
        if (s.scores[i] < 60.0) {
            text += "   不及格";
        }
        row(text);
    }
    divider(" 汇 总 ");
    char sum[128];
    std::snprintf(sum, sizeof(sum), " 总分：%.1f   平均分：%.1f   不及格：%d 门", s.total(), s.average(),
                  s.failedCount());
    row(sum);
    row(std::string(" 学业预警：") + (s.isWarning() ? "是（需重点关注）" : "否"));
    row(std::string(" 优势科目：") + COURSE_NAMES[s.bestCourse()]);
    std::cout << "└" << repeatUnit("─", kInner) << "┘\n";
}

void showMenu(int count, int warningCount, bool dirty, const std::string &dataPath) {
    const int inner = 64;
    auto line = [&](const std::string &s) {
        std::cout << "║ " << padRight(truncate(s, inner - 2), inner - 2) << " ║\n";
    };

    std::cout << "\n╔" << repeatUnit("═", inner) << "╗\n";
    line(centerText("学 生 成 绩 管 理 系 统  v1.0", inner - 2));
    line(centerText("Student Score Management System", inner - 2));
    std::cout << "╠" << repeatUnit("═", inner) << "╣\n";

    std::ostringstream status;
    status << "学生人数：" << count << "    学业预警：" << warningCount
           << "    状态：" << (dirty ? "有未保存修改" : "已同步");
    line(status.str());
    line("数据文件：" + dataPath);
    std::cout << "╟" << repeatUnit("─", inner) << "╢\n";

    const std::string items[][2] = {{"[1] 加载数据文件", "[2] 保存数据"},
                                    {"[3] 浏览全部学生", "[4] 查询学生"},
                                    {"[5] 添加学生", "[6] 删除学生"},
                                    {"[7] 修改学生信息", "[8] 排序"},
                                    {"[9] 统计分析", "[10] 学业预警与排名"},
                                    {"[11] 导出个人成绩单", "[12] 撤销删除"}};
    for (const auto &pair : items) {
        std::string left = "  " + pair[0];
        std::string right = "  " + pair[1];
        std::cout << "║ " << padRight(left, 30) << padRight(right, inner - 32) << " ║\n";
    }
    line(centerText("  [0] 退出系统", inner - 2));
    std::cout << "╚" << repeatUnit("═", inner) << "╝\n";
}

void printSeparator() { std::cout << repeatUnit("─", 56) << "\n"; }

std::string readLine(const std::string &prompt) {
    std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) {
        return "";
    }
    return trimText(line);
}

int readInt(const std::string &prompt, int lo, int hi) {
    while (true) {
        std::string text = readLine(prompt);
        if (std::cin.eof() && text.empty()) {
            return lo - 1; // 输入流结束，交给调用方退出
        }
        if (text.empty()) {
            std::cout << "  输入不能为空，请输入 " << lo << "~" << hi << " 之间的整数。\n";
            continue;
        }
        try {
            std::size_t pos = 0;
            int v = std::stoi(text, &pos);
            while (pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos]))) {
                ++pos;
            }
            if (pos != text.size()) {
                throw std::invalid_argument("trailing chars");
            }
            if (v < lo || v > hi) {
                std::cout << "  超出范围，请输入 " << lo << "~" << hi << " 之间的整数。\n";
                continue;
            }
            return v;
        } catch (...) {
            std::cout << "  输入无效，请输入 " << lo << "~" << hi << " 之间的整数。\n";
        }
    }
}

double readScore(const std::string &prompt) {
    while (true) {
        std::string text = readLine(prompt);
        if (std::cin.eof() && text.empty()) {
            return -1.0;
        }
        try {
            std::size_t pos = 0;
            double v = std::stod(text, &pos);
            while (pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos]))) {
                ++pos;
            }
            if (pos != text.size()) {
                throw std::invalid_argument("trailing chars");
            }
            if (v < 0.0 || v > 100.0) {
                std::cout << "  成绩必须在 0~100 之间，请重新输入。\n";
                continue;
            }
            return v;
        } catch (...) {
            std::cout << "  输入无效，请输入 0~100 的数字。\n";
        }
    }
}

bool askYesNo(const std::string &prompt) {
    while (true) {
        std::string text = readLine(prompt);
        if (text.empty()) {
            return true;
        }
        if (text == "y" || text == "Y" || text == "是") {
            return true;
        }
        if (text == "n" || text == "N" || text == "否") {
            return false;
        }
        std::cout << "  请输入 y 或 n。\n";
    }
}

void pauseScreen() {
    std::string dummy;
    std::cout << "\n按回车键继续..." << std::flush;
    std::getline(std::cin, dummy);
}

} // namespace ssm
