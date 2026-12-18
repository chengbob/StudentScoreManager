// =============================================================================
// fileio.cpp —— 文件加载与保存（必须手写，不能用第三方库）
//
// 文件格式（UTF-8 文本，英文逗号分隔，每行一个学生）：
//   # 注释行，读取时跳过
//   2023010101,张伟,计算机2301,92.0,88.5,95.0,90.0
//   └─学号────┘└姓名┘└班级──────┘└高数┘└英语┘└程设┘└数据结构┘
//
// 健壮性要求（测试会考）：
//   * 文件不存在 → 提示“无法打开”，不能崩溃；
//   * 字段个数不对 / 成绩不是数字 / 成绩超范围 / 学号重复 → 跳过该行并提示行号；
//   * 空行、注释行 → 跳过；
//   * 首行可能有 UTF-8 BOM（很多 Windows 编辑器会加），要能处理。
// =============================================================================

#include "fileio.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <vector>

namespace ssm {

namespace {

// 【已给出】去掉首尾空白（空格、制表符、\r、\n）
std::string trim(const std::string &s) {
    const char *ws = " \t\r\n";
    std::string::size_type b = s.find_first_not_of(ws);
    if (b == std::string::npos) {
        return "";
    }
    std::string::size_type e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

// 【已给出】按分隔符切分。注意：要用 for (char c : line) 逐字符扫描，
// 不能直接找第一个逗号再切，否则遇到空字段会错位。
std::vector<std::string> split(const std::string &line, char sep) {
    std::vector<std::string> out;
    std::string cur;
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

// 【已给出】分数统一写成 1 位小数，保证每次保存的文件格式一致
std::string scoreText(double v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.1f", v);
    return std::string(buf);
}

// TODO(M2-11) 解析一个成绩字符串
//   1) 空串 → return false；
//   2) strtod 转换：char *end = nullptr; double v = strtod(text.c_str(), &end);
//   3) end 必须指向字符串结尾（*end == '\0'），否则说明有脏字符（如 "85分"）；
//   4) v 必须落在 [0,100]；
//   5) 成功则 value = v，return true。
//   测试点："85" ✓  "85.5" ✓  "abc" ✗  "120" ✗  "-5" ✗  "85分" ✗
bool parseScore(const std::string &text, double &value) {
    if (text.empty()) return false;

    char *end = nullptr;
    double v = std::strtod(text.c_str(), &end);
    if (end == text.c_str() || *end != '\0') return false;
    if (!std::isfinite(v)) return false;
    if (v < 0.0 || v > 100.0) return false;

    value = v;
    return true;
}

} // namespace

// TODO(M2-12) 从文件加载
//   步骤：
//     1) std::ifstream in(path); 打不开 → message 写提示，return -1；
//     2) list.clear();  （覆盖式加载）
//     3) 逐行 std::getline：
//          第一行去掉 BOM（字节 EF BB BF）；
//          trim 后为空或以 '#' 开头 → continue；
//          split(line, ',')，字段数必须 == 7，否则记一条错误、skipped++、continue；
//          依次填 id / name / className，三项都不能为空；
//          4 个成绩用 parseScore 校验；
//          学号重复（list.hasId）→ 跳过；
//          全部通过 → list.append(s)，++loaded；
//     4) message 汇总“成功 n 条，跳过 m 行”，并把前几条错误行号拼进去；
//     5) return loaded。
//   注意：返回值 -1 表示“文件打不开”，0 表示“文件打开了但没有有效数据”，
//         main.cpp 对这两种情况的提示文案不同，不要混用。
int loadFromFile(const std::string &path, StudentList &list, std::string &message) {
    (void)list;
    message = "loadFromFile() 尚未实现（src/fileio.cpp）。";
    (void)path;
    // ---- 在这里实现 ----
    return -1;
}

// TODO(M2-13) 保存到文件
//   步骤：
//     1) 先写临时文件 path + ".tmp"（避免写到一半断电把原文件写坏）；
//     2) 前两行写注释头（格式见文件顶部注释）；
//     3) 遍历链表，按 id,name,class,score0..score3 输出，分数用 scoreText 格式化；
//     4) 关闭后检查 out.fail()，失败 → 删除临时文件，return false；
//     5) 用 std::rename(tmpPath, path) 覆盖原文件；
//        Windows 下 rename 不能覆盖已存在文件，所以：先 std::remove(path) 再 rename；
//     6) message 写“保存成功：n 条记录已写入 xxx”，return true。
//   思考：为什么不能直接 ofstream(path) 打开就写？（答：写失败会毁掉原数据）
bool saveToFile(const std::string &path, const StudentList &list, std::string &message) {
    (void)path;
    (void)list;
    message = "saveToFile() 尚未实现（src/fileio.cpp）。";
    // ---- 在这里实现 ----
    return false;
}

// TODO(M3-5) 导出个人成绩单（特色功能之一）
//   用 ofstream 写一个纯文本表格即可，内容建议：
//     分隔线 / “学 生 成 绩 单” / 学号 姓名 / 班级 /
//     4 门课成绩（<60 标注“不及格”） / 总分、平均分 /
//     rankInfo（名次，由 stats.cpp 的 rankOf 生成） / 预警状态 / 优势科目
//   注意：文件也要用 UTF-8 写出，否则用记事本打开是乱码。
bool exportTranscript(const std::string &path, const Student &s, const std::string &rankInfo,
                      std::string &message) {
    (void)path;
    (void)s;
    (void)rankInfo;
    message = "exportTranscript() 尚未实现（src/fileio.cpp）。";
    // ---- 在这里实现 ----
    return false;
}

} // namespace ssm
