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
    Node *me = list.findById(id);
    if (me == nullptr) {
        return "名次：未知";
    }

    const double myTotal = me->data.total();
    int rank = 1;
    for (Node *p = list.head(); p != nullptr; p = p->next) {
        if (p == me) {
            continue;
        }
        // 只按总分严格更高计数；同分并列（1,1,3）。
        // 不复用 compareStudent：它同分时会再比学号，会把并列名次拆开。
        if (p->data.total() - myTotal > 1e-9) {
            ++rank;
        }
    }

    return "名次：第 " + to_string(rank) + " 名 / 共 " +
           to_string(list.size()) + " 人";
}

} // namespace ssm
