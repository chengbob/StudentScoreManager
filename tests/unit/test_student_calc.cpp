// Unit regression tests for Student::average / failedCount / isWarning / bestCourse.
// These are member C's D1 calculations and depend only on src/student.cpp.
//
// From the repository root, either run `mingw32-make unit-test`, or build manually:
//   g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/student.cpp tests/unit/test_student_calc.cpp -o tests/unit/test_student_calc.exe
//   tests/unit/test_student_calc.exe
#include "student.h"

#include <cmath>
#include <iostream>
#include <string>

using namespace ssm;
using namespace std;

namespace {

int checks = 0;
int failures = 0;

Student make(double math, double english, double programming, double dataStructure) {
    Student s;
    s.scores[0] = math;
    s.scores[1] = english;
    s.scores[2] = programming;
    s.scores[3] = dataStructure;
    return s;
}

void expectNear(const string &label, double actual, double expected) {
    ++checks;
    if (fabs(actual - expected) > 1e-9) {
        ++failures;
        cerr << "FAIL average " << label << ": got " << actual << ", expected " << expected << '\n';
    }
}

void expectInt(const string &label, int actual, int expected) {
    ++checks;
    if (actual != expected) {
        ++failures;
        cerr << "FAIL " << label << ": got " << actual << ", expected " << expected << '\n';
    }
}

void expectBool(const string &label, bool actual, bool expected) {
    ++checks;
    if (actual != expected) {
        ++failures;
        cerr << "FAIL " << label << ": got " << (actual ? "true" : "false")
             << ", expected " << (expected ? "true" : "false") << '\n';
    }
}

// One table row asserts all four derived values for a record.
void check(const string &label, const Student &s, double expectedAverage,
           int expectedFailed, bool expectedWarning, int expectedBest) {
    expectNear(label + " average", s.average(), expectedAverage);
    expectInt(label + " failedCount", s.failedCount(), expectedFailed);
    expectBool(label + " isWarning", s.isWarning(), expectedWarning);
    expectInt(label + " bestCourse", s.bestCourse(), expectedBest);
}

} // namespace

int main() {
    // Representative records from data/students.csv.
    check("sample Zhang Wei", make(92, 88.5, 95, 90), 91.375, 0, false, 2);
    check("sample Zhao Min", make(99, 96, 98, 100), 98.25, 0, false, 3);
    check("sample Chen Jing", make(45, 52, 60, 48), 51.25, 3, true, 2);
    check("sample Wang Qiang", make(56, 64, 72, 58), 62.5, 2, true, 2);
    check("sample Wu Lei", make(59, 61, 55, 63), 59.5, 2, true, 3);

    // 60.0 is the pass line: failedCount counts only scores strictly below 60.
    check("all exactly 60 pass", make(60, 60, 60, 60), 60.0, 0, false, 0);
    check("one 59.999 fails and average <60 warns", make(59.999, 60, 60, 60),
          59.99975, 1, true, 1);
    check("one fail but average >60 is not warning", make(59, 70, 70, 70),
          67.25, 1, false, 1);
    check("60.0 average with one fail is not warning", make(59.5, 60.5, 60, 60),
          60.0, 1, false, 1);
    check("avg just below 60 with one fail warns", make(59.5, 60, 60, 60),
          59.875, 1, true, 1);

    // isWarning uses OR: failed >=2 triggers even when average is high.
    check("two fails but high average warns", make(55, 58, 100, 100),
          78.25, 2, true, 2);
    check("two fails and average exactly 60 warns", make(59.5, 59.5, 60, 61),
          60.0, 2, true, 3);
    check("all zero fails all and warns", make(0, 0, 0, 0), 0.0, 4, true, 0);

    // bestCourse: strict greater-than keeps the earliest course on ties.
    check("best tie keeps first", make(90, 90, 80, 70), 82.5, 0, false, 0);
    check("best tie keeps earlier of later pair", make(70, 80, 90, 90),
          82.5, 0, false, 2);
    check("best unique last course", make(70, 80, 90, 100), 85, 0, false, 3);
    check("best all 100 ties at index 0", make(100, 100, 100, 100), 100, 0, false, 0);

    if (failures == 0) {
        cout << "PASS student calculations: " << checks << "/" << checks << " checks passed\n";
        return 0;
    }
    cerr << "FAILED student calculations: " << failures << " of " << checks << " checks failed\n";
    return 1;
}
