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

using namespace std;

namespace ssm {

namespace {

bool g_interactive = false;
#ifdef _WIN32
HANDLE g_console = INVALID_HANDLE_VALUE;
#endif

string repeatUnit(const string &unit, int times) {
    string out;
    for (int i = 0; i < times; ++i) {
        out += unit;
    }
    return out;
}

string trimText(const string &s) {
    const char *ws = " \t\r\n";
    string::size_type b = s.find_first_not_of(ws);
    if (b == string::npos) {
        return "";
    }
    string::size_type e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

string centerText(const string &s, int width) {
    int w = displayWidth(s);
    if (w >= width) {
        return truncate(s, width);
    }
    int left = (width - w) / 2;
    return string(static_cast<size_t>(left), ' ') + s +
           string(static_cast<size_t>(width - w - left), ' ');
}

/** 解码一个 UTF-8 字符，返回码点，len 为字节数 */
unsigned int decodeUtf8(const string &s, size_t pos, int &len) {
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
    cout << unitbuf;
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

int displayWidth(const string &s) {
    int width = 0;
    for (size_t i = 0; i < s.size();) {
        int len = 1;
        unsigned int cp = decodeUtf8(s, i, len);
        i += static_cast<size_t>(len);
        width += isWide(cp) ? 2 : 1;
    }
    return width;
}

string padRight(const string &s, int width) {
    int w = displayWidth(s);
    if (w >= width) {
        return s;
    }
    return s + string(static_cast<size_t>(width - w), ' ');
}

string truncate(const string &s, int width) {
    string out;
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

void printBorder(const char *left, const char *mid, const char *right, const vector<int> &widths) {
    cout << left;
    for (size_t i = 0; i < widths.size(); ++i) {
        cout << repeatUnit("─", widths[i] + 2);
        if (i + 1 < widths.size()) {
            cout << mid;
        }
    }
    cout << right << "\n";
}

void printTable(const vector<string> &headers, const vector<vector<string>> &rows,
                const vector<int> &minWidths) {
    if (headers.empty()) {
        return;
    }
    vector<int> widths(headers.size(), 0);
    for (size_t i = 0; i < headers.size(); ++i) {
        widths[i] = displayWidth(headers[i]);
        if (i < minWidths.size() && minWidths[i] > widths[i]) {
            widths[i] = minWidths[i];
        }
    }
    for (const auto &row : rows) {
        for (size_t i = 0; i < row.size() && i < widths.size(); ++i) {
            widths[i] = (max)(widths[i], displayWidth(row[i]));
        }
    }

    printBorder("┌", "┬", "┐", widths);
    cout << "│";
    for (size_t i = 0; i < headers.size(); ++i) {
        cout << " " << padRight(headers[i], widths[i]) << " │";
    }
    cout << "\n";
    printBorder("├", "┼", "┤", widths);
    for (const auto &row : rows) {
        cout << "│";
        for (size_t i = 0; i < widths.size(); ++i) {
            string cell = i < row.size() ? row[i] : "";
            cout << " " << padRight(cell, widths[i]) << " │";
        }
        cout << "\n";
    }
    printBorder("└", "┴", "┘", widths);
}

vector<string> tableHeader() {
    vector<string> h = {"学号", "姓名", "班级"};
    for (int i = 0; i < COURSE_COUNT; ++i) {
        h.push_back(COURSE_NAMES[i]);
    }
    h.push_back("总分");
    h.push_back("平均分");
    return h;
}

vector<string> tableRow(const Student &s) {
    vector<string> row;
    row.push_back(s.id);
    row.push_back(s.name);
    row.push_back(s.className);
    for (int i = 0; i < COURSE_COUNT; ++i) {
        char buf[16];
        snprintf(buf, sizeof(buf), "%.1f", s.scores[i]);
        row.push_back(buf);
    }
    char total[16];
    snprintf(total, sizeof(total), "%.1f", s.total());
    row.push_back(total);
    char avg[16];
    snprintf(avg, sizeof(avg), "%.1f", s.average());
    row.push_back(avg);
    return row;
}

void printStudentDetail(const Student &s) {
    const int kInner = 54; // 边框内宽度（不含左右竖线）
    auto row = [&](const string &text) {
        cout << "│" << padRight(text, kInner) << "│\n";
    };
    auto divider = [&](const string &title) {
        if (title.empty()) {
            cout << "├" << repeatUnit("─", kInner) << "┤\n";
            return;
        }
        int tw = displayWidth(title);
        int left = (kInner - tw) / 2;
        cout << "├" << repeatUnit("─", left) << title << repeatUnit("─", kInner - left - tw) << "┤\n";
    };

    cout << "\n┌" << repeatUnit("─", kInner) << "┐\n";
    divider(" 学 生 详 情 ");
    row(" 学号：" + s.id + "    姓名：" + s.name);
    row(" 班级：" + s.className);
    divider(" 各 科 成 绩 ");
    for (int i = 0; i < COURSE_COUNT; ++i) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%6.1f", s.scores[i]);
        string text = string(" ") + padRight(COURSE_NAMES[i], 10) + buf;
        if (s.scores[i] < 60.0) {
            text += "   不及格";
        }
        row(text);
    }
    divider(" 汇 总 ");
    char sum[128];
    snprintf(sum, sizeof(sum), " 总分：%.1f   平均分：%.1f   不及格：%d 门", s.total(), s.average(),
                  s.failedCount());
    row(sum);
    row(string(" 学业预警：") + (s.isWarning() ? "是（需重点关注）" : "否"));
    row(string(" 优势科目：") + COURSE_NAMES[s.bestCourse()]);
    cout << "└" << repeatUnit("─", kInner) << "┘\n";
}

void showMenu(int count, int warningCount, bool dirty, const string &dataPath) {
    const int inner = 64;
    auto line = [&](const string &s) {
        cout << "║ " << padRight(truncate(s, inner - 2), inner - 2) << " ║\n";
    };

    cout << "\n╔" << repeatUnit("═", inner) << "╗\n";
    line(centerText("学 生 成 绩 管 理 系 统  v1.0", inner - 2));
    line(centerText("Student Score Management System", inner - 2));
    cout << "╠" << repeatUnit("═", inner) << "╣\n";

    ostringstream status;
    status << "学生人数：" << count << "    学业预警：" << warningCount
           << "    状态：" << (dirty ? "有未保存修改" : "已同步");
    line(status.str());
    line("数据文件：" + dataPath);
    cout << "╟" << repeatUnit("─", inner) << "╢\n";

    const string items[][2] = {{"[1] 加载数据文件", "[2] 保存数据"},
                                    {"[3] 浏览全部学生", "[4] 查询学生"},
                                    {"[5] 添加学生", "[6] 删除学生"},
                                    {"[7] 修改学生信息", "[8] 排序"},
                                    {"[9] 统计分析", "[10] 学业预警与排名"},
                                    {"[11] 导出个人成绩单", "[12] 撤销删除"}};
    for (const auto &pair : items) {
        string left = "  " + pair[0];
        string right = "  " + pair[1];
        cout << "║ " << padRight(left, 30) << padRight(right, inner - 32) << " ║\n";
    }
    line(centerText("  [0] 退出系统", inner - 2));
    cout << "╚" << repeatUnit("═", inner) << "╝\n";
}

void printSeparator() { cout << repeatUnit("─", 56) << "\n"; }

string readLine(const string &prompt) {
    cout << prompt << flush;
    string line;
    if (!getline(cin, line)) {
        return "";
    }
    return trimText(line);
}

int readInt(const string &prompt, int lo, int hi) {
    while (true) {
        string text = readLine(prompt);
        if (cin.eof() && text.empty()) {
            return lo - 1; // 输入流结束，交给调用方退出
        }
        if (text.empty()) {
            cout << "  输入不能为空，请输入 " << lo << "~" << hi << " 之间的整数。\n";
            continue;
        }
        try {
            size_t pos = 0;
            int v = stoi(text, &pos);
            while (pos < text.size() && isspace(static_cast<unsigned char>(text[pos]))) {
                ++pos;
            }
            if (pos != text.size()) {
                throw invalid_argument("trailing chars");
            }
            if (v < lo || v > hi) {
                cout << "  超出范围，请输入 " << lo << "~" << hi << " 之间的整数。\n";
                continue;
            }
            return v;
        } catch (...) {
            cout << "  输入无效，请输入 " << lo << "~" << hi << " 之间的整数。\n";
        }
    }
}

double readScore(const string &prompt) {
    while (true) {
        string text = readLine(prompt);
        if (cin.eof() && text.empty()) {
            return -1.0;
        }
        try {
            size_t pos = 0;
            double v = stod(text, &pos);
            while (pos < text.size() && isspace(static_cast<unsigned char>(text[pos]))) {
                ++pos;
            }
            if (pos != text.size()) {
                throw invalid_argument("trailing chars");
            }
            if (v < 0.0 || v > 100.0) {
                cout << "  成绩必须在 0~100 之间，请重新输入。\n";
                continue;
            }
            return v;
        } catch (...) {
            cout << "  输入无效，请输入 0~100 的数字。\n";
        }
    }
}

bool askYesNo(const string &prompt) {
    while (true) {
        string text = readLine(prompt);
        if (text.empty()) {
            return true;
        }
        if (text == "y" || text == "Y" || text == "是") {
            return true;
        }
        if (text == "n" || text == "N" || text == "否") {
            return false;
        }
        cout << "  请输入 y 或 n。\n";
    }
}

void pauseScreen() {
    string dummy;
    cout << "\n按回车键继续..." << flush;
    getline(cin, dummy);
}

} // namespace ssm
