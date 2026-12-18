// =============================================================================
// stats.cpp —— 统计分析与名次计算（M3 阶段完成）
//
// 统计口径（报告里要写清楚，否则图表对不上）：
//   * 单科平均分 = 该科总分 / 人数；
//   * 及格率   = 该科 >= 60 的人数 / 人数 * 100%；
//   * 分段分布 = 按“平均分”分成 <60、60~69、70~79、80~89、90~100 五档；
//   * 班级均分 = 班内总分之和 / 班内人数；
//   * 名次     = 按总分从高到低，同分同名次（并列），再按学号稳定排序。
// =============================================================================

#include "stats.h"

#include <algorithm>
#include <map>

using namespace std;

namespace ssm {

// TODO(M3-6) 一次遍历算出全部统计量
//   步骤：
//     1) st.count = list.size()；为 0 直接返回（避免除零）；
//     2) 初始化每科 highest = -1、lowest = 101，方便后面 max/min 更新；
//     3) 遍历链表：
//          st.totalAverage 累加总分；
//          s.isWarning() → ++st.warningCount；
//          每科：累加 average、更新 highest/lowest、按 >=60 统计及格/不及格；
//          统计“有单科满分”的人数；
//          用 map<string, ClassStat> 按班级聚合（科目分、总分、人数、预警数）；
//          按 s.average() 落到 5 个分段桶里；
//     4) 遍历结束后再除人数，得到各科平均分与及格率；
//     5) map 里每个班再除以人数，push_back 进 st.classes，最后按班级名排序。
//   注意：除数是 st.count（人数），不是 4，也不是“科目数 × 人数”。
Stats computeStats(const StudentList &list) {
    (void)list;
    Stats st;
    // ---- 在这里实现 ----
    return st;
}

// TODO(M3-7) 计算某学生的名次
//   1) me = list.findById(id)；找不到返回“名次：未知”；
//   2) 遍历全表，凡是 compareStudent(别人, me, SortKey::TOTAL) > 0 的，rank++；
//      （比自己高的人有几个，名次就是几 + 1）
//   3) 同分怎么处理？当前实现是“同分同名次之后顺延占位”，
//      如果要严格竞赛排名（1,1,3），需要额外判断并列，报告里可以讨论两种做法。
//   4) 返回 "名次：第 x 名 / 共 y 人"。
string rankOf(const StudentList &list, const string &id) {
    (void)list;
    (void)id;
    // ---- 在这里实现 ----
    return "名次：未知";
}

} // namespace ssm
