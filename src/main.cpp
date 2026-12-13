#include <algorithm>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

#include "fileio.h"
#include "linkedlist.h"
#include "stats.h"
#include "ui.h"

using namespace ssm;

namespace {

/** 统一的结果提示：成功绿色 [成功]，失败红色 [失败] */
void report(bool ok, const std::string &message) {
    setColor(ok ? CLR_GOOD : CLR_WARN);
    std::cout << (ok ? "\n[成功] " : "\n[失败] ");
    resetColor();
    std::cout << message << "\n";
}

void printBanner() {
    setColor(CLR_TITLE);
    std::cout << "\n";
    std::cout << "  ╔══════════════════════════════════════════════════════════╗\n";
    std::cout << "  ║      学 生 成 绩 管 理 系 统   Student Score Manager     ║\n";
    std::cout << "  ╚══════════════════════════════════════════════════════════╝\n";
    resetColor();
    std::cout << "  单链表 + 文件存储 · 课程设计版 v1.0\n";
    std::cout << "  提示：使用 [1] 选择文件加载初始数据，按 [0] 退出。\n";
}

bool needData(const StudentList &list) {
    if (list.empty()) {
        std::cout << "\n  当前没有任何学生数据，请先加载数据或添加学生。\n";
        return true;
    }
    return false;
}

/** 把查询结果打印成表格 */
void printStudents(const std::vector<const Student *> &items, const std::string &emptyHint) {
    if (items.empty()) {
        std::cout << "\n  " << emptyHint << "\n";
        return;
    }
    std::vector<std::vector<std::string>> rows;
    rows.reserve(items.size());
    for (const Student *s : items) {
        rows.push_back(tableRow(*s));
    }
    std::cout << "\n";
    printTable(tableHeader(), rows, {10, 8, 12, 8, 8, 8, 8, 8, 8});
    std::cout << "  共 " << items.size() << " 条记录。\n";
}

/** 分页浏览整条链表 */
void printAll(StudentList &list) {
    const int kPage = 10;
    int total = list.size();
    int printed = 0;
    Node *p = list.head();
    while (p != nullptr) {
        std::vector<const Student *> items;
        for (int i = 0; i < kPage && p != nullptr; ++i, p = p->next) {
            items.push_back(&p->data);
        }
        printStudents(items, "未找到任何学生记录。");
        printed += static_cast<int>(items.size());
        if (printed < total) {
            std::cout << "  已显示 " << printed << "/" << total << " 条，";
            if (!askYesNo("是否继续查看下一页？(y/n，默认 y) ")) {
                break;
            }
        }
    }
}

void doLoad(StudentList &list, std::string &dataPath, bool &dirty) {
    std::cout << "\n  当前数据文件：" << dataPath << "\n";
    std::string path = readLine("  请输入数据文件路径（直接回车使用默认值）：");
    if (path.empty()) {
        path = dataPath;
    }
    if (!list.empty() &&
        !askYesNo("  加载会覆盖当前内存中的 " + std::to_string(list.size()) + " 条数据，是否继续？(y/n) ")) {
        std::cout << "  已取消加载。\n";
        return;
    }
    StudentList fresh;
    std::string message;
    int n = loadFromFile(path, fresh, message);
    if (n < 0) {
        report(false, message);
        return;
    }
    if (fresh.empty()) {
        report(false, "文件中没有有效的学生记录，原数据已保留。");
        return;
    }
    list.clear();
    for (Node *p = fresh.head(); p != nullptr; p = p->next) {
        list.append(p->data);
    }
    dataPath = path;
    dirty = false;
    report(true, message);
    std::cout << "  已加载 " << list.size() << " 条记录，可以开始操作。\n";
}

void doSave(StudentList &list, const std::string &dataPath, bool &dirty) {
    if (list.empty()) {
        report(false, "当前没有数据，无法保存。");
        return;
    }
    std::cout << "\n  目标文件：" << dataPath << "\n";
    std::string path = readLine("  请输入保存路径（直接回车使用该路径）：");
    if (path.empty()) {
        path = dataPath;
    }
    std::string message;
    if (saveToFile(path, list, message)) {
        dirty = false;
        report(true, message);
    } else {
        report(false, message);
    }
}

void doQuery(StudentList &list) {
    if (needData(list)) {
        return;
    }
    std::cout << "\n┌──────── 查询方式 ────────┐\n";
    std::cout << "│ 1. 按学号（精确）        │\n";
    std::cout << "│ 2. 按姓名（支持模糊）    │\n";
    std::cout << "│ 3. 按班级                │\n";
    std::cout << "│ 4. 按分数段              │\n";
    std::cout << "│ 5. 不及格名单            │\n";
    std::cout << "│ 0. 返回上一级            │\n";
    std::cout << "└──────────────────────────┘\n";
    int choice = readInt("  请选择：", 0, 5);
    if (choice <= 0) {
        return;
    }

    std::vector<const Student *> result;
    if (choice == 1) {
        std::string id = readLine("  请输入学号：");
        Node *p = list.findById(id);
        if (p != nullptr) {
            result.push_back(&p->data);
        }
        printStudents(result, "未找到该学号对应的学生记录。");
    } else if (choice == 2) {
        std::string key = readLine("  请输入姓名关键字（可只输入一部分）：");
        if (key.empty()) {
            std::cout << "  关键字不能为空。\n";
            return;
        }
        for (Node *p = list.head(); p != nullptr; p = p->next) {
            if (p->data.name.find(key) != std::string::npos) {
                result.push_back(&p->data);
            }
        }
        printStudents(result, "未找到姓名包含“" + key + "”的学生。");
    } else if (choice == 3) {
        std::string cls = readLine("  请输入班级（可只输入一部分）：");
        if (cls.empty()) {
            std::cout << "  班级不能为空。\n";
            return;
        }
        for (Node *p = list.head(); p != nullptr; p = p->next) {
            if (p->data.className.find(cls) != std::string::npos) {
                result.push_back(&p->data);
            }
        }
        printStudents(result, "未找到班级包含“" + cls + "”的学生。");
    } else if (choice == 4) {
        std::cout << "  科目：";
        for (int i = 0; i < COURSE_COUNT; ++i) {
            std::cout << (i + 1) << ". " << COURSE_NAMES[i] << "  ";
        }
        std::cout << "\n";
        int course = readInt("  请选择科目：", 1, COURSE_COUNT) - 1;
        if (course < 0) {
            return;
        }
        double lo = readScore("  最低分（0~100）：");
        double hi = readScore("  最高分（0~100）：");
        if (lo < 0 || hi < 0) {
            return;
        }
        if (lo > hi) {
            std::swap(lo, hi);
            std::cout << "  提示：最低分大于最高分，已自动交换。\n";
        }
        for (Node *p = list.head(); p != nullptr; p = p->next) {
            double v = p->data.scores[course];
            if (v >= lo && v <= hi) {
                result.push_back(&p->data);
            }
        }
        printStudents(result, "未找到" + std::string(COURSE_NAMES[course]) + "成绩在该分数段内的学生。");
    } else {
        for (Node *p = list.head(); p != nullptr; p = p->next) {
            if (p->data.failedCount() > 0) {
                result.push_back(&p->data);
            }
        }
        printStudents(result, "没有不及格的学生。");
    }
}

void doAdd(StudentList &list, bool &dirty) {
    std::cout << "\n  —— 添加学生（学号处输入空行可取消）——\n";
    Student s;
    while (true) {
        s.id = readLine("  学号：");
        if (s.id.empty()) {
            std::cout << "  已取消添加。\n";
            return;
        }
        if (list.hasId(s.id)) {
            std::cout << "  该学号已存在，请重新输入。\n";
            continue;
        }
        if (s.id.find(',') != std::string::npos) {
            std::cout << "  学号不能包含英文逗号（与数据文件分隔符冲突）。\n";
            continue;
        }
        break;
    }
    s.name = readLine("  姓名：");
    if (s.name.empty()) {
        std::cout << "  姓名不能为空，已取消添加。\n";
        return;
    }
    s.className = readLine("  班级：");
    if (s.className.empty()) {
        std::cout << "  班级不能为空，已取消添加。\n";
        return;
    }
    for (int i = 0; i < COURSE_COUNT; ++i) {
        double v = readScore(std::string("  ") + COURSE_NAMES[i] + "成绩：");
        if (v < 0) {
            std::cout << "  已取消添加。\n";
            return;
        }
        s.scores[i] = v;
    }
    std::cout << "\n  即将添加：\n";
    printStudentDetail(s);
    if (!askYesNo("\n  确认添加？(y/n) ")) {
        std::cout << "  已取消添加。\n";
        return;
    }
    if (list.append(s)) {
        dirty = true;
        report(true, "已添加学生 " + s.name + "（学号 " + s.id + "），当前共 " + std::to_string(list.size()) + " 人。");
    } else {
        report(false, "添加失败：学号重复。");
    }
}

void doDelete(StudentList &list, bool &dirty) {
    if (needData(list)) {
        return;
    }
    std::string id = readLine("\n  请输入要删除的学号：");
    Node *p = list.findById(id);
    if (p == nullptr) {
        report(false, "未找到学号为 " + id + " 的学生，删除失败。");
        return;
    }
    printStudentDetail(p->data);
    if (!askYesNo("\n  确认删除该学生？(y/n) ")) {
        std::cout << "  已取消删除。\n";
        return;
    }
    Student removed;
    if (list.removeById(id, removed)) {
        list.pushDeleted(removed); // 压入撤销栈
        dirty = true;
        report(true, "已删除 " + removed.name + "（学号 " + removed.id + "），可使用 [12] 撤销。");
    } else {
        report(false, "删除失败：链表中未找到该结点。");
    }
}

/** 读取一个可选成绩：回车表示不修改 */
bool readOptionalScore(const std::string &prompt, double &out) {
    while (true) {
        std::string text = readLine(prompt);
        if (text.empty()) {
            return false;
        }
        try {
            std::size_t pos = 0;
            double v = std::stod(text, &pos);
            if (pos != text.size() || v < 0.0 || v > 100.0) {
                std::cout << "  成绩必须在 0~100 之间。\n";
                continue;
            }
            out = v;
            return true;
        } catch (...) {
            std::cout << "  输入无效，请输入 0~100 的数字。\n";
        }
    }
}

void doModify(StudentList &list, bool &dirty) {
    if (needData(list)) {
        return;
    }
    std::string id = readLine("\n  请输入要修改的学号：");
    Node *p = list.findById(id);
    if (p == nullptr) {
        report(false, "未找到学号为 " + id + " 的学生，无法修改。");
        return;
    }
    Student &s = p->data;
    printStudentDetail(s);
    std::cout << "\n  修改项：1. 姓名  2. 班级  3. 某一科成绩  4. 全部四科成绩  0. 取消\n";
    int choice = readInt("  请选择：", 0, 4);
    if (choice <= 0) {
        std::cout << "  已取消修改。\n";
        return;
    }
    bool changed = false;
    if (choice == 1) {
        std::string v = readLine("  新姓名（回车保持不变）：");
        if (!v.empty()) {
            s.name = v;
            changed = true;
        }
    } else if (choice == 2) {
        std::string v = readLine("  新班级（回车保持不变）：");
        if (!v.empty()) {
            s.className = v;
            changed = true;
        }
    } else if (choice == 3) {
        int course = readInt("  科目编号（1~4）：", 1, COURSE_COUNT) - 1;
        if (course < 0) {
            return;
        }
        char cur[64];
        std::snprintf(cur, sizeof(cur), "  当前 %s 成绩 %.1f，新成绩（回车取消）：", COURSE_NAMES[course],
                      s.scores[course]);
        double v = 0.0;
        if (readOptionalScore(cur, v)) {
            s.scores[course] = v;
            changed = true;
        }
    } else {
        for (int i = 0; i < COURSE_COUNT; ++i) {
            char buf[96];
            std::snprintf(buf, sizeof(buf), "  %s 新成绩（当前 %.1f，回车保持不变）：", COURSE_NAMES[i], s.scores[i]);
            double v = 0.0;
            if (readOptionalScore(buf, v)) {
                s.scores[i] = v;
                changed = true;
            }
        }
    }
    if (changed) {
        dirty = true;
        report(true, "修改成功，修改后的记录如下。");
        printStudentDetail(s);
    } else {
        std::cout << "  未做任何修改。\n";
    }
}

void doSort(StudentList &list) {
    if (needData(list)) {
        return;
    }
    std::cout << "\n  排序依据：1. 总分  2. 高等数学  3. 大学英语  4. 程序设计  5. 数据结构\n";
    std::cout << "            6. 学号    7. 姓名      8. 班级\n";
    int choice = readInt("  请选择：", 1, 8);
    SortKey key = SortKey::TOTAL;
    bool defaultAsc = false;
    switch (choice) {
    case 1:
        key = SortKey::TOTAL;
        break;
    case 2:
        key = SortKey::COURSE0;
        break;
    case 3:
        key = SortKey::COURSE1;
        break;
    case 4:
        key = SortKey::COURSE2;
        break;
    case 5:
        key = SortKey::COURSE3;
        break;
    case 6:
        key = SortKey::ID;
        defaultAsc = true;
        break;
    case 7:
        key = SortKey::NAME;
        defaultAsc = true;
        break;
    default:
        key = SortKey::CLASS;
        defaultAsc = true;
        break;
    }
    int order =
        readInt(defaultAsc ? "  排序方式：1. 升序  2. 降序（默认 1）：" : "  排序方式：1. 降序  2. 升序（默认 1）：",
                1, 2);
    bool ascending = (order == 2) ? !defaultAsc : defaultAsc;
    list.sort(key, ascending);
    report(true, "排序完成（直接在链表上重排 next 指针，未复制数据）。");
    printAll(list);
}

void doStats(StudentList &list) {
    if (needData(list)) {
        return;
    }
    Stats st = computeStats(list);

    std::cout << "\n  统计范围：" << st.count << " 名学生，总分平均 " << st.totalAverage << "\n";
    std::cout << "  学业预警：" << st.warningCount << " 人，有单科满分的学生 " << st.fullMarkCount << " 人\n\n";

    std::vector<std::vector<std::string>> rows;
    for (int i = 0; i < COURSE_COUNT; ++i) {
        char avg[16], hi[16], lo[16], rate[16];
        std::snprintf(avg, sizeof(avg), "%.1f", st.course[i].average);
        std::snprintf(hi, sizeof(hi), "%.1f", st.course[i].highest);
        std::snprintf(lo, sizeof(lo), "%.1f", st.course[i].lowest);
        std::snprintf(rate, sizeof(rate), "%.1f%%", st.course[i].passRate);
        rows.push_back({COURSE_NAMES[i], avg, hi, lo, rate, std::to_string(st.course[i].passCount),
                        std::to_string(st.course[i].failCount)});
    }
    printTable({"科目", "平均分", "最高分", "最低分", "及格率", "及格人数", "不及格人数"}, rows,
               {10, 8, 8, 8, 8, 8, 10});

    std::cout << "\n  平均分分段分布：\n";
    const char *labels[5] = {"  0~59 ", " 60~69 ", " 70~79 ", " 80~89 ", " 90~100"};
    int maxCount = 1;
    for (int i = 0; i < 5; ++i) {
        maxCount = (std::max)(maxCount, st.distribution[i]);
    }
    for (int i = 0; i < 5; ++i) {
        int barLen = st.distribution[i] * 30 / maxCount;
        std::cout << labels[i] << " │ ";
        for (int k = 0; k < barLen; ++k) {
            std::cout << "█";
        }
        std::cout << " " << st.distribution[i] << " 人\n";
    }

    if (st.classes.size() > 1) {
        std::vector<std::vector<std::string>> classRows;
        for (const ClassStat &c : st.classes) {
            char avg[16];
            std::snprintf(avg, sizeof(avg), "%.1f", c.totalAverage);
            classRows.push_back({c.className, std::to_string(c.count), avg, std::to_string(c.warningCount)});
        }
        std::cout << "\n  班级对比：\n";
        printTable({"班级", "人数", "总分均分", "预警人数"}, classRows, {12, 6, 10, 10});
    }
}

void doWarningRank(StudentList &list) {
    if (needData(list)) {
        return;
    }
    std::vector<const Student *> items;
    for (Node *p = list.head(); p != nullptr; p = p->next) {
        items.push_back(&p->data);
    }
    std::sort(items.begin(), items.end(), [](const Student *a, const Student *b) {
        return compareStudent(*a, *b, SortKey::TOTAL) > 0;
    });

    std::vector<std::vector<std::string>> rows;
    int rank = 0;
    int normalShown = 0;
    int warningShown = 0;
    for (size_t i = 0; i < items.size(); ++i) {
        if (i == 0 || compareStudent(*items[i], *items[i - 1], SortKey::TOTAL) < 0) {
            rank = static_cast<int>(i) + 1;
        }
        const Student &s = *items[i];
        if (!s.isWarning()) {
            if (normalShown >= 5) {
                continue; // 正常学生只展示前 5 名
            }
            ++normalShown;
        } else {
            ++warningShown;
        }
        char avg[16];
        std::snprintf(avg, sizeof(avg), "%.1f", s.average());
        rows.push_back({std::to_string(rank), s.id, s.name, s.className, avg, std::to_string(s.failedCount()),
                        s.isWarning() ? "预警" : "正常"});
    }
    std::cout << "\n  学业预警与排名（规则：不及格 >= 2 门，或平均分 < 60）\n";
    printTable({"排名", "学号", "姓名", "班级", "平均分", "不及格", "状态"}, rows, {5, 10, 8, 12, 8, 6, 6});
    std::cout << "  共 " << items.size() << " 人，其中 " << warningShown << " 人触发预警。\n";
    std::cout << "  说明：此表展示前 5 名与全部预警学生，完整排名请使用 [8] 按总分排序。\n";
}

void doExport(StudentList &list) {
    if (needData(list)) {
        return;
    }
    std::string id = readLine("\n  请输入要导出成绩单的学号：");
    Node *p = list.findById(id);
    if (p == nullptr) {
        report(false, "未找到学号为 " + id + " 的学生，导出失败。");
        return;
    }
    std::string path = "data/成绩单_" + id + ".txt";
    std::string custom = readLine("  输出路径（直接回车使用 " + path + "）：");
    if (!custom.empty()) {
        path = custom;
    }
    std::string message;
    if (exportTranscript(path, p->data, rankOf(list, id), message)) {
        report(true, message);
        printStudentDetail(p->data);
    } else {
        report(false, message);
    }
}

void doUndo(StudentList &list, bool &dirty) {
    Student s;
    if (!list.popDeleted(s)) {
        report(false, "没有可撤销的删除操作。");
        return;
    }
    if (list.hasId(s.id)) {
        report(false, "撤销失败：学号 " + s.id + " 已重新存在于链表中。");
        return;
    }
    list.append(s);
    dirty = true;
    report(true, "已撤销删除：" + s.name + "（学号 " + s.id + "）已恢复到链表末尾，当前共 " +
                     std::to_string(list.size()) + " 人。");
}

} // namespace

int main() {
    initConsole();
    printBanner();

    StudentList list;
    std::string dataPath = "data/students.csv";
    bool dirty = false;

    while (true) {
        Stats st = computeStats(list);
        showMenu(list.size(), st.warningCount, dirty, dataPath);
        int choice = readInt("\n  请输入功能编号：", 0, 12);
        if (choice < 0) {
            std::cout << "\n  检测到输入结束，系统退出。\n";
            break;
        }
        switch (choice) {
        case 1:
            doLoad(list, dataPath, dirty);
            break;
        case 2:
            doSave(list, dataPath, dirty);
            break;
        case 3:
            if (!needData(list)) {
                printAll(list);
            }
            break;
        case 4:
            doQuery(list);
            break;
        case 5:
            doAdd(list, dirty);
            break;
        case 6:
            doDelete(list, dirty);
            break;
        case 7:
            doModify(list, dirty);
            break;
        case 8:
            doSort(list);
            break;
        case 9:
            doStats(list);
            break;
        case 10:
            doWarningRank(list);
            break;
        case 11:
            doExport(list);
            break;
        case 12:
            doUndo(list, dirty);
            break;
        case 0:
            if (dirty) {
                std::cout << "\n  当前有未保存的修改。\n";
                if (!askYesNo("  退出前是否保存？(y/n) ")) {
                    std::cout << "  已放弃修改并退出。\n";
                    return 0;
                }
                std::string message;
                if (!saveToFile(dataPath, list, message)) {
                    report(false, message);
                    continue; // 保存失败则留在系统内，避免数据丢失
                }
                report(true, message);
            }
            std::cout << "\n  感谢使用，再见！\n\n";
            return 0;
        default:
            break;
        }
    }
    return 0;
}
