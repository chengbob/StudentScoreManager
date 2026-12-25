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
    Stats st;
    st.count = list.size();
    if (st.count == 0) {
        return st;
    }

    for (int i = 0; i < COURSE_COUNT; ++i) {
        st.course[i].highest = -1.0;
        st.course[i].lowest = 101.0;
    }

    map<string, ClassStat> classMap;
    for (Node *p = list.head(); p != nullptr; p = p->next) {
        const Student &s = p->data;
        const bool warning = s.isWarning();
        st.totalAverage += s.total();
        if (warning) {
            ++st.warningCount;
        }

        ClassStat &cs = classMap[s.className];
        cs.className = s.className;
        ++cs.count;
        cs.totalAverage += s.total();
        if (warning) {
            ++cs.warningCount;
        }

        bool hasFullMark = false;
        for (int i = 0; i < COURSE_COUNT; ++i) {
            const double score = s.scores[i];
            CourseStat &c = st.course[i];
            c.average += score;
            c.highest = max(c.highest, score);
            c.lowest = min(c.lowest, score);
            if (score >= 60.0) {
                ++c.passCount;
            } else {
                ++c.failCount;
            }
            cs.courseAverage[i] += score;
            if (score == 100.0) {
                hasFullMark = true;
            }
        }
        if (hasFullMark) {
            ++st.fullMarkCount;
        }

        const double avg = s.average();
        if (avg < 60.0) {
            ++st.distribution[0];
        } else if (avg < 70.0) {
            ++st.distribution[1];
        } else if (avg < 80.0) {
            ++st.distribution[2];
        } else if (avg < 90.0) {
            ++st.distribution[3];
        } else {
            ++st.distribution[4];
        }
    }

    st.totalAverage /= st.count;
    for (int i = 0; i < COURSE_COUNT; ++i) {
        CourseStat &c = st.course[i];
        c.average /= st.count;
        c.passRate = c.passCount * 100.0 / st.count;
    }

    for (auto &entry : classMap) {
        ClassStat &cs = entry.second;
        cs.totalAverage /= cs.count;
        for (int i = 0; i < COURSE_COUNT; ++i) {
            cs.courseAverage[i] /= cs.count;
        }
        st.classes.push_back(cs);
    }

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
