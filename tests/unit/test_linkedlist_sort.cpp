// Unit regression tests for compareStudent and StudentList::sort (member C, D2/D3).
//
// These tests require the implementations from PR #4 (compareStudent) and
// PR #5 (sort). Build and run from the repository root, for example:
//   g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/student.cpp src/linkedlist.cpp tests/unit/test_linkedlist_sort.cpp -o tests/unit/test_linkedlist_sort.exe
//   tests/unit/test_linkedlist_sort.exe
#include "linkedlist.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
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

const char *keyName(SortKey key) {
    switch (key) {
    case SortKey::ID: return "ID";
    case SortKey::NAME: return "NAME";
    case SortKey::CLASS: return "CLASS";
    case SortKey::TOTAL: return "TOTAL";
    case SortKey::COURSE0: return "COURSE0";
    case SortKey::COURSE1: return "COURSE1";
    case SortKey::COURSE2: return "COURSE2";
    case SortKey::COURSE3: return "COURSE3";
    }
    return "?";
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

void expectCmp(const string &label, const Student &a, const Student &b, SortKey key,
               int expected) {
    ++checks;
    const int actual = compareStudent(a, b, key);
    const int reverse = compareStudent(b, a, key);
    if (actual != expected || actual < -1 || actual > 1 || reverse != -actual) {
        ++failures;
        cerr << "FAIL compareStudent " << label << ": got " << actual
             << ", reverse " << reverse << ", expected " << expected << '\n';
    } else {
        cout << "PASS compareStudent " << label << ": " << actual << '\n';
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

bool build(StudentList &list, const vector<Student> &data) {
    for (const Student &s : data) {
        if (!list.append(s)) {
            return false;
        }
    }
    return true;
}

map<string, Node *> pointersById(const StudentList &list) {
    map<string, Node *> out;
    for (Node *p = list.head(); p != nullptr; p = p->next) {
        out[p->data.id] = p;
    }
    return out;
}

// Verify order against std::sort + the already-tested comparator, and verify the
// list kept exactly its original nodes (no copied/swapped/leaked records).
void verifySorted(const string &label, const StudentList &list,
                  const vector<Student> &original, const map<string, Node *> &originalNodes,
                  SortKey key, bool ascending) {
    vector<Student> expected = original;
    sort(expected.begin(), expected.end(), [&](const Student &a, const Student &b) {
        int c = compareStudent(a, b, key);
        return ascending ? c < 0 : c > 0;
    });

    vector<Node *> nodes;
    set<Node *> seen;
    bool cycle = false;
    Node *p = list.head();
    while (p != nullptr) {
        if (!seen.insert(p).second) {
            cycle = true;
            break;
        }
        nodes.push_back(p);
        if (nodes.size() > original.size()) {
            cycle = true;
            break;
        }
        p = p->next;
    }

    bool orderOk = nodes.size() == expected.size();
    if (orderOk) {
        for (size_t i = 0; i < nodes.size(); ++i) {
            if (nodes[i]->data.id != expected[i].id) {
                orderOk = false;
            }
        }
    }
    expectTrue(label + " order", orderOk);
    expectTrue(label + " acyclic/terminates/size preserved",
               !cycle && nodes.size() == original.size() && list.size() == int(original.size()));

    bool sameNodes = seen.size() == originalNodes.size();
    if (sameNodes) {
        for (Node *node : nodes) {
            auto it = originalNodes.find(node->data.id);
            if (it == originalNodes.end() || it->second != node) {
                sameNodes = false;
            }
        }
    }
    expectTrue(label + " node pointers retained (only next changed)", sameNodes);

    bool dataIntact = nodes.size() == original.size();
    if (dataIntact) {
        map<string, const Student *> expectedById;
        for (const Student &s : original) {
            expectedById[s.id] = &s;
        }
        for (Node *node : nodes) {
            const Student *s = expectedById[node->data.id];
            if (s == nullptr || node->data.name != s->name ||
                node->data.className != s->className || node->data.total() != s->total() ||
                node->data.failedCount() != s->failedCount()) {
                dataIntact = false;
            }
        }
    }
    expectTrue(label + " student data unchanged", dataIntact);
}

} // namespace

int main(int argc, char **argv) {
    const SortKey keys[8] = {SortKey::ID, SortKey::NAME, SortKey::CLASS,
                             SortKey::TOTAL, SortKey::COURSE0, SortKey::COURSE1,
                             SortKey::COURSE2, SortKey::COURSE3};

    // compareStudent direct regression: every key, direction and tie-break rule.
    {
        Student textA = make("id-A", "Alpha", "ClassA", 80, 80, 80, 80);
        Student textB = make("id-B", "Beta", "ClassB", 80, 80, 80, 80);
        expectCmp("ID lower first", textA, textB, SortKey::ID, -1);
        expectCmp("NAME lower first", textA, textB, SortKey::NAME, -1);
        expectCmp("CLASS lower first", textA, textB, SortKey::CLASS, -1);

        Student higherTotal = make("id-Z", "Zed", "ClassZ", 90, 90, 90, 90);
        expectCmp("TOTAL higher wins despite larger id", higherTotal, textA,
                  SortKey::TOTAL, 1);
        for (int i = 0; i < COURSE_COUNT; ++i) {
            Student courseHigh = textA;
            courseHigh.scores[i] = 90;
            expectCmp("COURSE" + to_string(i) + " high wins despite smaller id",
                      courseHigh, textB, keys[4 + i], 1);
        }

        Student tieLow = make("id-A", "Same", "SameClass", 80, 80, 80, 80);
        Student tieHigh = make("id-Z", "Same", "SameClass", 80, 80, 80, 80);
        expectCmp("TOTAL tie falls back to id ascending", tieLow, tieHigh,
                  SortKey::TOTAL, -1);
        expectCmp("NAME tie falls back to id ascending", tieLow, tieHigh,
                  SortKey::NAME, -1);
        expectCmp("CLASS tie falls back to id ascending", tieLow, tieHigh,
                  SortKey::CLASS, -1);

        Student withinTolerance = make("id-A", "Same", "SameClass", 80, 80, 80, 80 + 5e-10);
        expectCmp("1e-9 tolerance counts near equal as tie, then id ascending",
                  withinTolerance, tieHigh, SortKey::TOTAL, -1);
    }

    // Empty and single-node lists must be safe for both directions.
    for (SortKey key : keys) {
        for (bool asc : {true, false}) {
            string label = string(keyName(key)) + (asc ? " asc" : " desc");
            StudentList empty;
            empty.sort(key, asc);
            expectTrue("empty " + label, empty.empty() && empty.size() == 0 &&
                                              empty.head() == nullptr);

            StudentList one;
            expectTrue("append one for " + label,
                       one.append(make("only", "Only", "C1", 61, 62, 63, 64)));
            Node *only = one.head();
            one.sort(key, asc);
            expectTrue("single " + label, one.size() == 1 && one.head() == only &&
                                              one.head()->next == nullptr &&
                                              one.head()->data.id == "only");
        }
    }

    // Explicit tie case: equal totals, different ids. Ascending leaves small id
    // first; descending reverses the full comparator (larger id first).
    {
        vector<Student> tied = {
            make("2023010199", "BigId", "C1", 80, 80, 80, 80),
            make("2023010100", "SmallId", "C1", 70, 80, 90, 80),
            make("2023010150", "HighTotal", "C1", 90, 90, 90, 90),
        };
        StudentList list;
        expectTrue("build tie list", build(list, tied));
        const map<string, Node *> nodes = pointersById(list);
        list.sort(SortKey::TOTAL, true);
        verifySorted("tie TOTAL asc", list, tied, nodes, SortKey::TOTAL, true);
        expectTrue("tie asc small id before big id",
                   list.head()->data.id == "2023010100" &&
                       list.head()->next->data.id == "2023010199");
        list.sort(SortKey::TOTAL, false);
        verifySorted("tie TOTAL desc", list, tied, nodes, SortKey::TOTAL, false);
        expectTrue("tie desc big id before small id",
                   list.head()->data.id == "2023010150" &&
                       list.head()->next->data.id == "2023010199" &&
                       list.head()->next->next->data.id == "2023010100");
    }

    const char *samplePath = argc >= 2 ? argv[1] : "data/students.csv";
    const vector<Student> sample = loadSample(samplePath);
    expectTrue("sample has 14 students", sample.size() == 14);
    if (sample.size() == 14) {

        for (SortKey key : keys) {
            for (bool asc : {true, false}) {
                string label = string(keyName(key)) + (asc ? " asc" : " desc");
                StudentList list;
                expectTrue("build sample " + label, build(list, sample) && list.size() == 14);
                const map<string, Node *> nodes = pointersById(list);
                list.sort(key, asc);
                verifySorted("sample " + label, list, sample, nodes, key, asc);
            }
        }

        // The exact expected endpoints for sample data.
        StudentList totalAsc;
        build(totalAsc, sample);
        totalAsc.sort(SortKey::TOTAL, true);
        expectTrue("TOTAL asc first is Chen Jing", totalAsc.head()->data.name == "陈静");
        Node *last = totalAsc.head();
        while (last->next != nullptr) {
            last = last->next;
        }
        expectTrue("TOTAL asc last is Zhao Min 393",
                   last->data.name == "赵敏" && fabs(last->data.total() - 393.0) < 1e-9);

        StudentList totalDesc;
        build(totalDesc, sample);
        totalDesc.sort(SortKey::TOTAL, false);
        expectTrue("TOTAL desc first is Zhao Min",
                   totalDesc.head()->data.name == "赵敏" &&
                       fabs(totalDesc.head()->data.total() - 393.0) < 1e-9);
        Node *lastDesc = totalDesc.head();
        while (lastDesc->next != nullptr) {
            lastDesc = lastDesc->next;
        }
        expectTrue("TOTAL desc last is Chen Jing", lastDesc->data.name == "陈静");

        // Reuse one list through repeated sorts and verify idempotence and node identity.
        StudentList repeated;
        build(repeated, sample);
        const map<string, Node *> repeatedNodes = pointersById(repeated);
        repeated.sort(SortKey::TOTAL, false);
        verifySorted("repeat first TOTAL desc", repeated, sample, repeatedNodes,
                     SortKey::TOTAL, false);
        repeated.sort(SortKey::TOTAL, false);
        verifySorted("repeat second TOTAL desc idempotent", repeated, sample, repeatedNodes,
                     SortKey::TOTAL, false);
        repeated.sort(SortKey::TOTAL, true);
        verifySorted("repeat then TOTAL asc", repeated, sample, repeatedNodes,
                     SortKey::TOTAL, true);
        repeated.sort(SortKey::ID, true);
        verifySorted("repeat then ID asc", repeated, sample, repeatedNodes, SortKey::ID, true);
        expectTrue("ID asc first is 2023010101",
                   repeated.head()->data.id == "2023010101");
        Node *idLast = repeated.head();
        while (idLast->next != nullptr) {
            idLast = idLast->next;
        }
        expectTrue("ID asc last is 2023020104", idLast->data.id == "2023020104");
    }

    cout << "---\n" << (checks - failures) << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
