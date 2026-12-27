// fileio.cpp —— 文件加载与保存
//
// 文件格式：UTF-8 文本，一行一名学生，字段用英文逗号分隔：
//   学号,姓名,班级,高等数学,大学英语,程序设计,数据结构
// 以 # 开头的行是注释，空行跳过。
#include "fileio.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <filesystem>
#include <sstream>
#include <vector>

using namespace std;

namespace ssm {

namespace {

// 去掉首尾空白（空格、制表符、\r、\n）
string trim(const string &s) {
    const char *ws = " \t\r\n";
    string::size_type b = s.find_first_not_of(ws);
    if (b == string::npos) {
        return "";
    }
    string::size_type e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

// 按分隔符切分字符串
vector<string> split(const string &line, char sep) {
    vector<string> out;
    string cur;
    for (char c : line) {
        if (c == sep) {
            out.push_back(trim(cur));
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    out.push_back(trim(cur));
    return out;
}

// 分数统一写成 1 位小数，保证每次保存的文件格式一致
string scoreText(double v) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%.1f", v);
    return string(buf);
}

// 解析一个成绩字符串
bool parseScore(const string &text, double &value) {
    if (text.empty()) return false;

    char *end = nullptr;
    double v = strtod(text.c_str(), &end);
    if (end == text.c_str() || *end != '\0') return false;
    if (!isfinite(v)) return false;
    if (v < 0.0 || v > 100.0) return false;

    value = v;
    return true;
}

} // namespace

// 从文件加载
int loadFromFile(const string &path, StudentList &list, string &message) {
    ifstream in(path.c_str());
    if (!in.is_open()) {
        message = "无法打开文件：" + path + "（请检查路径是否正确）";
        return -1;
    }

    list.clear();
    int lineNo = 0;
    int loaded = 0;
    int skipped = 0;
    ostringstream errors;
    string line;
    const int expectedFields = 3 + COURSE_COUNT;

    while (getline(in, line)) {
        ++lineNo;
        if (lineNo == 1 && line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF) {
            line.erase(0, 3);
        }
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        vector<string> fields = split(line, ',');
        if (static_cast<int>(fields.size()) != expectedFields) {
            ++skipped;
            errors << "第 " << lineNo << " 行：应有 " << expectedFields
                   << " 个字段，实际 " << fields.size() << " 个，已跳过\n";
            continue;
        }

        if (fields[0].empty() || fields[1].empty() || fields[2].empty()) {
            ++skipped;
            errors << "第 " << lineNo << " 行：学号/姓名/班级不能为空，已跳过\n";
            continue;
        }

        Student s;
        s.id = fields[0];
        s.name = fields[1];
        s.className = fields[2];

        bool scoresOk = true;
        for (int i = 0; i < COURSE_COUNT; ++i) {
            if (!parseScore(fields[3 + i], s.scores[i])) {
                ++skipped;
                errors << "第 " << lineNo << " 行：" << COURSE_NAMES[i]
                       << " 成绩非法（" << fields[3 + i]
                       << "），应在 0~100 之间，已跳过\n";
                scoresOk = false;
                break;
            }
        }
        if (!scoresOk) continue;

        if (list.hasId(s.id)) {
            ++skipped;
            errors << "第 " << lineNo << " 行：学号 " << s.id
                   << " 重复，已跳过\n";
            continue;
        }

        if (!list.append(s)) {
            ++skipped;
            errors << "第 " << lineNo << " 行：无法加入链表，已跳过\n";
            continue;
        }
        ++loaded;
    }

    if (loaded == 0) {
        message = "加载完成：文件中没有有效的学生记录。";
        return 0;
    }

    ostringstream summary;
    summary << "加载完成：成功读取 " << loaded << " 条记录，跳过 " << skipped
            << " 行异常数据";
    if (skipped > 0) {
        summary << '\n' << errors.str();
    }
    message = summary.str();
    return loaded;
}

// 保存到文件
bool saveToFile(const string &path, const StudentList &list, string &message) {
    const string tmpPath = path + ".tmp";
    ofstream out(tmpPath.c_str());
    if (!out.is_open()) {
        message = "无法写入：" + path;
        return false;
    }

    out << "# 学生成绩管理系统数据文件（UTF-8 编码，英文逗号分隔）\n";
    out << "# 学号,姓名,班级";
    for (int i = 0; i < COURSE_COUNT; ++i) {
        out << ',' << COURSE_NAMES[i];
    }
    out << '\n';

    int written = 0;
    for (Node *p = list.head(); p != nullptr; p = p->next) {
        out << p->data.id << ',' << p->data.name << ',' << p->data.className;
        for (int i = 0; i < COURSE_COUNT; ++i) {
            out << ',' << scoreText(p->data.scores[i]);
        }
        out << '\n';
        ++written;
    }

    out.flush();
    if (!out.good()) {
        out.close();
        remove(tmpPath.c_str());
        message = "保存失败：写入临时文件失败，原文件未改动。";
        return false;
    }
    out.close();
    if (out.fail()) {
        remove(tmpPath.c_str());
        message = "保存失败：关闭临时文件失败，原文件未改动。";
        return false;
    }

#ifdef _WIN32
    if (remove(path.c_str()) != 0) {
        ifstream exists(path.c_str());
        if (exists.good()) {
            exists.close();
            remove(tmpPath.c_str());
            message = "保存失败：无法覆盖目标文件 " + path
                    + "（请检查文件是否被占用）";
            return false;
        }
    }
#endif

    if (rename(tmpPath.c_str(), path.c_str()) != 0) {
        remove(tmpPath.c_str());
        message = "保存失败：无法替换目标文件 " + path
                + "（请检查文件是否被占用）";
        return false;
    }

    ostringstream msg;
    msg << "保存成功：" << written << " 条记录已写入 " << path;
    message = msg.str();
    return true;
}

// 导出个人成绩单
bool exportTranscript(const string &path, const Student &s, const string &rankInfo,
                      string &message) {
    ofstream out(filesystem::u8path(path));
    if (!out.is_open()) {
        message = "无法写入成绩单：" + path + "（请检查目录是否存在）";
        return false;
    }

    const string thick = "══════════════════════════════════════════════";
    const string thin = "----------------------------------------------";

    out << thick << '\n';
    out << "                 学 生 成 绩 单\n";
    out << thick << '\n';
    out << " 学号：" << s.id << "        姓名：" << s.name << '\n';
    out << " 班级：" << s.className << '\n';
    out << thin << '\n';

    for (int i = 0; i < COURSE_COUNT; ++i) {
        out << " " << COURSE_NAMES[i] << "        " << scoreText(s.scores[i]);
        if (s.scores[i] < 60.0) {
            out << "  不及格";
        }
        out << '\n';
    }

    out << thin << '\n';
    out << " 总分：" << scoreText(s.total())
        << "    平均分：" << scoreText(s.average()) << '\n';

    string rankLine = rankInfo;
    if (rankLine.empty()) {
        rankLine = "名次：未知";
    } else {
        const string p1 = "名次：";
        const string p2 = "名次:";
        const bool hasPrefix =
            (rankLine.size() >= p1.size() &&
             rankLine.compare(0, p1.size(), p1) == 0) ||
            (rankLine.size() >= p2.size() &&
             rankLine.compare(0, p2.size(), p2) == 0);
        if (!hasPrefix) {
            rankLine = p1 + rankLine;
        }
    }
    out << " " << rankLine << '\n';
    out << " 学业预警：" << (s.isWarning() ? "是" : "否") << '\n';

    int best = s.bestCourse();
    if (best < 0 || best >= COURSE_COUNT) best = 0;
    out << " 优势科目：" << COURSE_NAMES[best] << '\n';
    out << thick << '\n';

    out.flush();
    if (!out.good()) {
        out.close();
        message = "写出成绩单失败：" + path;
        return false;
    }
    out.close();
    if (out.fail()) {
        message = "关闭成绩单文件失败：" + path;
        return false;
    }

    message = "成绩单已导出到：" + path;
    return true;
}

} // namespace ssm
