// Unit regression tests for computeStats (member C, D4).
//
// These tests require the implementation from PR #7 (computeStats). Build and run
// from the repository root, for example:
//   g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/student.cpp src/linkedlist.cpp src/stats.cpp tests/unit/test_stats.cpp -o tests/unit/test_stats.exe
//   tests/unit/test_stats.exe
#include "stats.h"

#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace ssm;
using namespace std;

namespace {

int checks = 0;
int failures = 0;

Student make(const string &id, const string &name, const string &className,
             double s0, double s1, double s2, double s3) {
    Student s;
    s.id = id;
    s.name = name;
    s.className = className;
    s.scores[0] = s0;
    s.scores[1] = s1;
    s.scores[2] = s2;
    s.scores[3] = s3;
    return s;
}

void expectTrue(const string &label, bool ok) {
    ++checks;
    if (!ok) {
        ++failures;
        cerr << "FAIL " << label << '\n';
    } else {
        cout << "PASS " << label << '\n';
    }
}

void expectNear(const string &label, double actual, double expected) {
    const bool ok = fabs(actual - expected) < 1e-9;
    ++checks;
    if (!ok) {
        ++failures;
        cerr << "FAIL " << label << ": got " << actual << ", expected " << expected << '\n';
    } else {
        cout << "PASS " << label << ": " << actual << '\n';
    }
}

vector<Student> loadSample(const char *path) {
    vector<Student> out;
    ifstream in(path);
    string line;
    while (getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty() || line[0] == '#') {
            continue;
        }
        string fields[7];
        stringstream ss(line);
        for (int i = 0; i < 7; ++i) {
            getline(ss, fields[i], ',');
        }
        Student s;
        s.id = fields[0];
        s.name = fields[1];
        s.className = fields[2];
        for (int i = 0; i < COURSE_COUNT; ++i) {
            s.scores[i] = stod(fields[3 + i]);
        }
        out.push_back(s);
    }
    return out;
}

void build(StudentList &list, const vector<Student> &data) {
    for (const Student &s : data) {
        list.append(s);
    }
}

} // namespace

int main(int argc, char **argv) {
    // Empty list: all default zeros, no division by zero, no classes.
    {
        StudentList empty;
        const Stats st = computeStats(empty);
        expectTrue("empty count", st.count == 0);
        expectTrue("empty total/warning/full marks", st.totalAverage == 0.0 &&
                                                        st.warningCount == 0 &&
                                                        st.fullMarkCount == 0);
        expectTrue("empty classes", st.classes.empty());
        bool coursesZero = true;
        for (int i = 0; i < COURSE_COUNT; ++i) {
            const CourseStat &c = st.course[i];
            if (c.average != 0.0 || c.highest != 0.0 || c.lowest != 0.0 ||
                c.passCount != 0 || c.failCount != 0 || c.passRate != 0.0) {
                coursesZero = false;
            }
        }
        expectTrue("empty course stats default to zero", coursesZero);
        bool bucketsZero = true;
        for (int i = 0; i < 5; ++i) {
            if (st.distribution[i] != 0) {
                bucketsZero = false;
            }
        }
        expectTrue("empty distribution zero", bucketsZero);
    }

    // One perfect student: four 100s must count as ONE student with a full mark.
    {
        StudentList one;
        one.append(make("s1", "Perfect", "测试班", 100, 100, 100, 100));
        const Stats st = computeStats(one);
        expectTrue("single count", st.count == 1);
        expectNear("single totalAverage", st.totalAverage, 400.0);
        expectTrue("single not warning", st.warningCount == 0);
        expectTrue("four full scores -> one full-mark student", st.fullMarkCount == 1);
        expectTrue("single distribution is top bucket",
                   st.distribution[4] == 1 && st.distribution[0] == 0 &&
                       st.distribution[1] == 0 && st.distribution[2] == 0 &&
                       st.distribution[3] == 0);
        bool coursesOk = true;
        for (int i = 0; i < COURSE_COUNT; ++i) {
            const CourseStat &c = st.course[i];
            if (fabs(c.average - 100.0) > 1e-9 || c.highest != 100.0 ||
                c.lowest != 100.0 || c.passCount != 1 || c.failCount != 0 ||
                fabs(c.passRate - 100.0) > 1e-9) {
                coursesOk = false;
            }
        }
        expectTrue("single course stats", coursesOk);
        expectTrue("single class count", st.classes.size() == 1);
        if (st.classes.size() == 1) {
            const ClassStat &cs = st.classes[0];
            expectTrue("single className", cs.className == "测试班");
            expectTrue("single class summary", cs.count == 1 && cs.warningCount == 0);
            expectNear("single class totalAverage", cs.totalAverage, 400.0);
            bool classCourseOk = true;
            for (int i = 0; i < COURSE_COUNT; ++i) {
                if (fabs(cs.courseAverage[i] - 100.0) > 1e-9) {
                    classCourseOk = false;
                }
            }
            expectTrue("single class course averages", classCourseOk);
        }
    }

    // The average branch of isWarning: only one failed course, average 59.875 < 60.
    {
        StudentList one;
        one.append(make("s2", "Borderline", "临界班", 59.5, 60, 60, 60));
        const Stats st = computeStats(one);
        expectNear("borderline totalAverage (average of total scores)", st.totalAverage, 239.5);
        expectTrue("borderline warning by average", st.warningCount == 1);
        expectTrue("borderline full marks zero", st.fullMarkCount == 0);
        expectTrue("borderline bottom distribution bucket",
                   st.distribution[0] == 1 && st.distribution[4] == 0);
        expectTrue("course0 fails at 59.5",
                   st.course[0].passCount == 0 && st.course[0].failCount == 1 &&
                       st.course[0].passRate == 0.0);
        expectTrue("course1..3 pass at exactly 60",
                   st.course[1].passCount == 1 && st.course[1].failCount == 0 &&
                       st.course[2].passCount == 1 && st.course[2].failCount == 0 &&
                       st.course[3].passCount == 1 && st.course[3].failCount == 0);
        if (st.classes.size() == 1) {
            expectTrue("borderline class warning", st.classes[0].warningCount == 1);
            expectNear("borderline class totalAverage", st.classes[0].totalAverage, 239.5);
        } else {
            expectTrue("borderline class exists", false);
        }
    }

    // Distribution bucket boundaries: 60/70/80/90 belong to the upper bucket.
    const vector<pair<double, int>> buckets = {
        {0.0, 0}, {59.5, 0}, {60.0, 1}, {69.9, 1}, {70.0, 2},
        {79.9, 2}, {80.0, 3}, {89.9, 3}, {90.0, 4}, {100.0, 4}};
    for (const auto &item : buckets) {
        StudentList one;
        one.append(make("b", "Boundary", "边界班", item.first, item.first,
                        item.first, item.first));
        const Stats st = computeStats(one);
        bool oneBucket = st.distribution[item.second] == 1;
        int total = 0;
        for (int i = 0; i < 5; ++i) {
            total += st.distribution[i];
        }
        expectTrue("bucket average " + to_string(item.first) + " -> bucket " +
                       to_string(item.second),
                   oneBucket && total == 1);
    }

    // Exactly 60 is a pass for all courses and is not a warning.
    {
        StudentList one;
        one.append(make("b60", "Sixty", "及格班", 60, 60, 60, 60));
        const Stats st = computeStats(one);
        bool allPass = true;
        for (int i = 0; i < COURSE_COUNT; ++i) {
            if (st.course[i].passCount != 1 || st.course[i].failCount != 0 ||
                fabs(st.course[i].passRate - 100.0) > 1e-9) {
                allPass = false;
            }
        }
        expectTrue("exactly 60 passes every course", allPass);
        expectTrue("all-60 is not a warning", st.warningCount == 0);
        expectTrue("all-60 distribution bucket 1",
                   st.distribution[1] == 1 && st.distribution[0] == 0);
    }

    const char *samplePath = argc >= 2 ? argv[1] : "data/students.csv";
    const vector<Student> sample = loadSample(samplePath);
    expectTrue("sample file has 14 students", sample.size() == 14);
    if (sample.size() == 14) {
        StudentList list;
        build(list, sample);
        Node *headBefore = list.head();
        const int sizeBefore = list.size();
        const Stats st = computeStats(list);

        expectTrue("sample count 14", st.count == 14);
        expectNear("sample overall total average", st.totalAverage, 1064.5 / 14.0 + 1077.0 / 14.0 + 1113.0 / 14.0 + 1083.5 / 14.0);
        expectTrue("sample warning count 3", st.warningCount == 3);
        expectTrue("sample full mark students 1", st.fullMarkCount == 1);

        const double avg[4] = {76.03571428571429, 76.92857142857143, 79.5,
                               77.39285714285714};
        const double high[4] = {99.0, 96.0, 98.0, 100.0};
        const double low[4] = {45.0, 52.0, 55.0, 48.0};
        const int pass[4] = {11, 12, 13, 12};
        const int fail[4] = {3, 2, 1, 2};
        const double rate[4] = {78.57142857142857, 85.71428571428571, 92.85714285714286,
                                85.71428571428571};
        for (int i = 0; i < COURSE_COUNT; ++i) {
            const CourseStat &c = st.course[i];
            expectNear("sample course " + to_string(i) + " average", c.average, avg[i]);
            expectNear("sample course " + to_string(i) + " highest", c.highest, high[i]);
            expectNear("sample course " + to_string(i) + " lowest", c.lowest, low[i]);
            expectTrue("sample course " + to_string(i) + " pass/fail counts",
                       c.passCount == pass[i] && c.failCount == fail[i]);
            expectNear("sample course " + to_string(i) + " pass rate", c.passRate, rate[i]);
        }

        const int dist[5] = {2, 3, 2, 4, 3};
        for (int i = 0; i < 5; ++i) {
            expectTrue("sample distribution bucket " + to_string(i),
                       st.distribution[i] == dist[i]);
        }
        int distSum = 0;
        for (int i = 0; i < 5; ++i) {
            distSum += st.distribution[i];
        }
        expectTrue("sample distribution sums to 14", distSum == 14);

        expectTrue("sample has 3 classes", st.classes.size() == 3);
        const string names[3] = {"计算机2301", "计算机2302", "软件2301"};
        const int counts[3] = {5, 5, 4};
        const double classTotal[3] = {300.7, 313.3, 317.0};
        const int classWarn[3] = {2, 1, 0};
        const double classAvg[3][4] = {
            {71.8, 75.5, 79.7, 73.7},
            {77.0, 79.2, 77.5, 79.6},
            {80.125, 75.875, 81.75, 79.25},
        };
        if (st.classes.size() == 3) {
            for (int c = 0; c < 3; ++c) {
                const ClassStat &cs = st.classes[c];
                string prefix = "sample class " + to_string(c) + " ";
                expectTrue(prefix + "name/order", cs.className == names[c]);
                expectTrue(prefix + "count", cs.count == counts[c]);
                expectTrue(prefix + "warning count", cs.warningCount == classWarn[c]);
                expectNear(prefix + "totalAverage", cs.totalAverage, classTotal[c]);
                for (int i = 0; i < COURSE_COUNT; ++i) {
                    expectNear(prefix + "course " + to_string(i), cs.courseAverage[i],
                               classAvg[c][i]);
                }
            }
        }

        // Consistency invariants and non-mutation of the list.
        bool invariants = true;
        for (int i = 0; i < 4; ++i) {
            const CourseStat &c = st.course[i];
            if (c.passCount + c.failCount != st.count) invariants = false;
            if (fabs(c.passRate - c.passCount * 100.0 / st.count) > 1e-9) invariants = false;
            if (c.average < c.lowest - 1e-9 || c.average > c.highest + 1e-9) invariants = false;
        }
        int classCountSum = 0, classWarningSum = 0;
        double weightedCourse[COURSE_COUNT] = {0};
        double weightedTotal = 0.0;
        for (const ClassStat &cs : st.classes) {
            classCountSum += cs.count;
            classWarningSum += cs.warningCount;
            weightedTotal += cs.totalAverage * cs.count;
            for (int i = 0; i < COURSE_COUNT; ++i) {
                weightedCourse[i] += cs.courseAverage[i] * cs.count;
            }
        }
        if (fabs(weightedTotal / st.count - st.totalAverage) > 1e-9) invariants = false;
        for (int i = 0; i < COURSE_COUNT; ++i) {
            if (fabs(weightedCourse[i] / st.count - st.course[i].average) > 1e-9) {
                invariants = false;
            }
        }
        expectTrue("sample consistency invariants", invariants);
        expectTrue("class counts sum to total", classCountSum == st.count);
        expectTrue("class warnings sum to total", classWarningSum == st.warningCount);
        expectTrue("computeStats leaves list untouched",
                   list.head() == headBefore && list.size() == sizeBefore);
    }

    cout << "---\n" << (checks - failures) << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
