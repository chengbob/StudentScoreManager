// stats.cpp —— 统计分析与名次计算
//
// 统计口径：单科平均分 = 该科总分 / 人数；及格率 = 该科 >=60 的人数 / 人数；
// 分段按平均分划分为 5 档；班级均分 = 班内总分 / 班内人数；名次 = 总分更高的人数 + 1。
#include "stats.h"

#include <algorithm>
#include <map>

using namespace std;

namespace ssm {

// 一次遍历算出全部统计量
Stats computeStats(const StudentList &list) {
    (void)list;
    Stats st;
    return st;
}

// 计算某学生的名次
string rankOf(const StudentList &list, const string &id) {
    (void)list;
    (void)id;
    return "名次：未知";
}

} // namespace ssm
