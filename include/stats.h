#ifndef SSM_STATS_H
#define SSM_STATS_H

#include <string>
#include <vector>

#include "linkedlist.h"

namespace ssm {

/** 单科统计结果 */
struct CourseStat {
    double average = 0.0;
    double highest = 0.0;
    double lowest = 0.0;
    int passCount = 0;
    int failCount = 0;
    double passRate = 0.0; // 及格率，0~100
};

/** 班级统计结果 */
struct ClassStat {
    std::string className;
    int count = 0;
    double totalAverage = 0.0;                 // 班级总分均分
    double courseAverage[COURSE_COUNT] = {0};  // 班级单科均分
    int warningCount = 0;                      // 预警人数
};

/** 全库统计结果 */
struct Stats {
    int count = 0;
    CourseStat course[COURSE_COUNT];
    std::vector<ClassStat> classes;
    int distribution[5] = {0}; // 平均分分段：<60, 60~69, 70~79, 80~89, 90~100
    double totalAverage = 0.0;
    int warningCount = 0;
    int fullMarkCount = 0; // 有单科满分的人数
};

/** 遍历链表，一次性算出全部统计数据 */
Stats computeStats(const StudentList &list);

/** 按平均分降序给出名次，返回"第 x 名 / 共 y 人" */
std::string rankOf(const StudentList &list, const std::string &id);

} // namespace ssm

#endif // SSM_STATS_H
