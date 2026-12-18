// =============================================================================
// student.cpp —— 学生记录的基本计算（M2 阶段完成）
//
// 本文件只包含“一条记录自己就能算出来”的派生数据：总分、平均分、不及格门数、
// 是否预警、优势科目。它们都不访问链表，属于纯函数，便于单独测试。
//
// 约定：
//   * 成绩范围 0~100，保留 1 位小数；
//   * 60 分及格（<60 记为不及格）；
//   * 预警规则：不及格 >= 2 门，或平均分 < 60。
// =============================================================================

#include "student.h"

using namespace std;

namespace ssm {

const char *const COURSE_NAMES[COURSE_COUNT] = {"高等数学", "大学英语", "程序设计", "数据结构"};

// 【已给出示例】构造函数：把 4 门成绩清零，避免未初始化导致随机分数。
// 可以照着这个位置理解“成员初始化列表”和数组遍历。
Student::Student() : id(), name(), className() {
    for (int i = 0; i < COURSE_COUNT; ++i) {
        scores[i] = 0.0;
    }
}

// 【已给出示例】总分：把 scores[0..3] 累加。
// 注意这里不缓存总分，每次现算，避免修改成绩后忘记更新缓存。
double Student::total() const {
    double sum = 0.0;
    for (int i = 0; i < COURSE_COUNT; ++i) {
        sum += scores[i];
    }
    return sum;
}

// TODO(M2-1) 平均分
//   1) 科目数是 COURSE_COUNT（4），不要写死 4；
//   2) 返回 total() / COURSE_COUNT；
//   3) 想想：如果以后 COURSE_COUNT 改成 5，这里要不要改？
double Student::average() const {
    // ---- 在这里实现 ----
    return 0.0;
}

// TODO(M2-2) 不及格门数
//   1) 计数器初始为 0；
//   2) 遍历 4 门课，scores[i] < 60 就 ++；
//   3) 返回计数器。
//   边界：59.9 算不及格，60.0 算及格（用 < 而不是 <=）。
int Student::failedCount() const {
    // ---- 在这里实现 ----
    return 0;
}

// TODO(M2-3) 是否触发学业预警
//   规则：failedCount() >= 2  或者  average() < 60.0  →  true
//   注意是“或”，不是“且”：平均分及格但挂了两门，也要预警。
bool Student::isWarning() const {
    // ---- 在这里实现 ----
    return false;
}

// TODO(M3-1) 优势科目（成绩最高的科目下标）
//   1) 假设第 0 门最高，best = 0；
//   2) 从第 1 门开始比较，严格大于才更新（并列时保留前面的）；
//   3) 返回 best，用于成绩单里的“优势科目”一栏。
int Student::bestCourse() const {
    // ---- 在这里实现 ----
    return 0;
}

} // namespace ssm
