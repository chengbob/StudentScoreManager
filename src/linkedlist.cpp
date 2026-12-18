// =============================================================================
// linkedlist.cpp —— 单链表核心操作（本项目最重要的手写部分）
//
// 数据结构：
//   head_ -> [结点1] -> [结点2] -> ... -> [结点n] -> NULL
//   每个结点 Node 里放一份 Student 数据和一个 next 指针。
//
// 写法要求（老师会看）：
//   1) 不使用 list / forward_list，结点由 new / delete 自己管理；
//   2) 删除时一定要先改 prev->next，再 delete，不能先 delete 再访问；
//   3) 删除头结点是特殊情况，必须单独处理（head_ = head_->next）；
//   4) 每次插入 / 删除后维护 size_，避免和实际结点数不一致。
// =============================================================================

#include "linkedlist.h"

#include <cmath>

using namespace std;

namespace ssm {

StudentList::StudentList() : head_(nullptr), size_(0), undoHead_(nullptr), undoSize_(0) {}

StudentList::~StudentList() { clear(); }

// 【已给出示例】清空链表并释放内存。
// 关键点：先把 next 存下来，再 delete 当前结点，否则 delete 之后访问 p->next 是野指针。
void StudentList::clear() {
    Node *p = head_;
    while (p != nullptr) {
        Node *next = p->next;
        delete p;
        p = next;
    }
    head_ = nullptr;
    size_ = 0;

    Node *u = undoHead_;
    while (u != nullptr) {
        Node *next = u->next;
        delete u;
        u = next;
    }
    undoHead_ = nullptr;
    undoSize_ = 0;
}

// TODO(M2-4) 尾插法追加一个学生
//   步骤：
//     1) if (hasId(s.id)) return false;          // 学号唯一，先查重
//     2) Node *node = new Node(s);
//     3) 如果 head_ == nullptr：head_ = node;    // 空链表，新结点就是头
//     4) 否则：从头走到最后一个结点
//            Node *p = head_;
//            while (p->next != nullptr) p = p->next;
//            p->next = node;
//     5) ++size_;  return true;
//   思考：为什么不写成“头插法”？头插会让记录顺序反转，文件保存后顺序就乱了。
bool StudentList::append(const Student &s) {
    if (hasId(s.id)) {
        return false; // 学号重复，追加失败
    }

    Node *node = new Node(s); // 创建新结点

    if (head_ == nullptr) {
        head_ = node; // 空链表，新结点成为头结点
    } else {
        Node *p = head_;
        while (p->next != nullptr) {
            p = p->next; // 遍历到最后一个结点
        }
        p->next = node; // 将新结点追加到末尾
    }

    ++size_; // 更新链表大小
    return true; // 追加成功
}

// TODO(M2-5) 在指定下标插入（0 表示插在头部）
//   步骤：
//     1) index < 0 || index > size_ || hasId(s.id)  →  return false;
//     2) new Node(s)；
//     3) index == 0：node->next = head_; head_ = node;
//     4) 否则：prev = at(index - 1)（返回 nullptr 说明越界，要兜底）
//            node->next = prev->next;
//            prev->next = node;
//     5) ++size_; return true;
//   这个函数目前菜单里没有直接用到，但“撤销删除时插回原位置”会用到它。
bool StudentList::insertAt(int index, const Student &s) {
    (void)index;
    (void)s;
    // ---- 在这里实现 ----
    return false;
}

// TODO(M2-6) 按学号查找
//   从头遍历，p->data.id == id 就返回 p，走到 nullptr 返回 nullptr。
//   注意：返回值是结点指针，调用方要用它修改数据（修改功能就靠这个）。
Node *StudentList::findById(const string &id) const {
    Node *p = head_;
    while(p != nullptr){
        if(p->data.id == id){
            return p;//学号匹配，直接返回当前的结点指针
        }
        p = p->next;//继续往后找
    }
    return nullptr;
} //循环跑完都没找到，返回空指针

// TODO(M2-7) 取第 index 个结点（从 0 开始）
//   1) index < 0 || index >= size_ → return nullptr;
//   2) 从 head_ 出发走 index 步；
//   3) 返回该结点。
//   用途：printAll 分页、insertAt、以及报告里的“按位置访问”。
Node *StudentList::at(int index) const {
    if (index < 0 || index >= size_) {
        return nullptr; // 越界，返回空指针
    }
    Node *p = head_;
    for (int i = 0; i < index; ++i) {
        p = p->next;
    }
    return p;
}

// TODO(M2-8) 学号是否已存在
//   一行即可：return findById(id) != nullptr;
bool StudentList::hasId(const string &id) const {
    return findById(id) != nullptr;
}

// TODO(M2-9) 按学号删除（本项目最容易写错的地方）
//   步骤：
//     1) Node *prev = nullptr; Node *cur = head_;
//     2) while (cur != nullptr && cur->data.id != id) { prev = cur; cur = cur->next; }
//     3) if (cur == nullptr) return false;        // 没找到
//     4) if (prev == nullptr) head_ = cur->next;  // 删的是头结点
//        else prev->next = cur->next;             // 让前驱跨过被删结点
//     5) removed = cur->data;  delete cur;  --size_;  return true;
//   常见 bug：忘记第 4 步的头结点特判，导致删头之后 head_ 还指向已释放内存。
bool StudentList::removeById(const string &id, Student &removed) {
    (void)id;
    (void)removed;
    // ---- 在这里实现 ----
    return false;
}

// TODO(M2-10) 比较两个学生（供排序使用）
//   要求：a < b 返回 -1，a > b 返回 1，相等返回 0。
//   按 key 分支：
//     ID / NAME / CLASS   → 用 string::compare
//     TOTAL               → 比较 a.total() 与 b.total()
//     COURSE0..COURSE3    → 比较对应科目分数
//     浮点数比较用 fabs(d) < 1e-9 判等，不要直接用 ==。
//   并列时统一再用学号比较一次，保证排序结果稳定、可复现。
int compareStudent(const Student &a, const Student &b, SortKey key) {
    (void)a;
    (void)b;
    (void)key;
    // ---- 在这里实现 ----
    return 0;
}

// TODO(M3-2) 就地排序（链表插入排序）
//   思路：把原链表一个个摘下来，插入到新链表 sorted 中。
//     1) if (head_ == nullptr || head_->next == nullptr) return;
//     2) Node *sorted = nullptr; Node *cur = head_; head_ = nullptr;
//     3) while (cur) {
//            Node *next = cur->next;            // 先保存后继，防止断链
//            Node *prev = nullptr, *p = sorted;
//            while (p) {                        // 找到插入位置
//                int c = compareStudent(cur->data, p->data, key);
//                bool before = ascending ? (c < 0) : (c > 0);
//                if (before) break;
//                prev = p; p = p->next;
//            }
//            if (prev == nullptr) { cur->next = sorted; sorted = cur; }
//            else { cur->next = p; prev->next = cur; }
//            cur = next;
//        }
//     4) head_ = sorted;
//   要求：只改 next 指针，不交换 data（报告里要能讲清“为什么交换指针更安全”）。
void StudentList::sort(SortKey key, bool ascending) {
    (void)key;
    (void)ascending;
    // ---- 在这里实现 ----
}

// TODO(M3-3) 撤销栈：压入一个被删除的学生
//   用另一条单链表做栈，头插即可（O(1)）：
//     Node *node = new Node(s);
//     node->next = undoHead_;  undoHead_ = node;  ++undoSize_;
void StudentList::pushDeleted(const Student &s) {
    (void)s;
    // ---- 在这里实现 ----
}

// TODO(M3-4) 撤销栈：弹出最近删除的学生
//   1) undoHead_ == nullptr → return false;
//   2) 取栈顶数据到 s，摘下结点并 delete，--undoSize_，return true。
//   注意：这里只负责“取出”，把学生插回主链表是 main.cpp 里 doUndo 的事。
bool StudentList::popDeleted(Student &s) {
    (void)s;
    // ---- 在这里实现 ----
    return false;
}

} // namespace ssm
