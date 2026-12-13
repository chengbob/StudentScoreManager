#ifndef SSM_STUDENT_H
#define SSM_STUDENT_H

#include <string>

namespace ssm {

/** 课程数量，修改课程需要同时修改 COURSE_NAMES 与数据文件。 */
const int COURSE_COUNT = 4;

/** 四门课程的名称（全局常量，定义在 student.cpp 中）。 */
extern const char *const COURSE_NAMES[COURSE_COUNT];

/**
 * 学生记录（纯数据 + 派生计算）。
 * 成绩使用 double 保存，保留 1 位小数。
 */
struct Student {
    std::string id;        // 学号，唯一
    std::string name;      // 姓名
    std::string className; // 班级
    double scores[COURSE_COUNT]; // 各科成绩 [0,100]

    Student();

    /** 总分 */
    double total() const;
    /** 平均分 */
    double average() const;
    /** 不及格科目数 */
    int failedCount() const;
    /** 是否触发学业预警：不及格 >= 2 门，或平均分 < 60 */
    bool isWarning() const;
    /** 平均分最高的科目下标，用于成绩单评语 */
    int bestCourse() const;
};

} // namespace ssm

#endif // SSM_STUDENT_H
