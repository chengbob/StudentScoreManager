// student.cpp —— 学生记录的基本计算
//
// 约定：成绩范围 0~100；60 分及格；不及格 >= 2 门或平均分 < 60 视为学业预警。
#include "student.h"

using namespace std;

namespace ssm {

const char *const COURSE_NAMES[COURSE_COUNT] = {"高等数学", "大学英语", "程序设计", "数据结构"};

// 构造函数：把 4 门成绩清零，避免未初始化导致随机分数。
Student::Student() : id(), name(), className() {
    for (int i = 0; i < COURSE_COUNT; ++i) {
        scores[i] = 0.0;
    }
}

// 总分：把 scores[0..3] 累加。
double Student::total() const {
    double sum = 0.0;
    for (int i = 0; i < COURSE_COUNT; ++i) {
        sum += scores[i];
    }
    return sum;
}

// 平均分
double Student::average() const {
    return total() / COURSE_COUNT;
}

// 不及格门数
int Student::failedCount() const {
    int count = 0;
    for (int i = 0; i < COURSE_COUNT; ++i) {
        if (scores[i] < 60.0) {
            ++count;
        }
    }
    return count;
}

// 是否触发学业预警
bool Student::isWarning() const {
    return failedCount() >= 2 || average() < 60.0;
}

// 优势科目（成绩最高的科目下标）
int Student::bestCourse() const {
    int best = 0;
    for (int i = 1; i < COURSE_COUNT; ++i) {
        if (scores[i] > scores[best]) {
            best = i;
        }
    }
    return best;
}

} // namespace ssm
