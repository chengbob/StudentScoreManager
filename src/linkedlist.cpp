// linkedlist.cpp —— 单链表核心操作
//
// 链表结构：head_ -> [结点1] -> [结点2] -> ... -> [结点n] -> nullptr
// 结点由 new / delete 手工管理，插入、删除后维护 size_。
#include "linkedlist.h"

#include <cmath>

using namespace std;

namespace ssm {

StudentList::StudentList() : head_(nullptr), size_(0), undoHead_(nullptr), undoSize_(0) {}

StudentList::~StudentList() { clear(); }

// 清空链表并释放内存。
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

// 尾插法追加一个学生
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

// 在指定下标插入（0 表示插在头部）
bool StudentList::insertAt(int index, const Student &s) {
    if (index < 0 || index > size_ || hasId(s.id)) {
        return false;
    }
    Node *node = new Node(s);
    if (index == 0) {
        node->next = head_;
        head_ = node;
    } else {
        Node *prev = at(index - 1);
        if (prev == nullptr) {
            delete node;
            return false;
        }
        node->next = prev->next;
        prev->next = node;
    }
    ++size_;
    return true;
}

// 按学号查找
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

// 取第 index 个结点（从 0 开始）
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

// 学号是否已存在
bool StudentList::hasId(const string &id) const {
    return findById(id) != nullptr;
}

// 按学号删除
bool StudentList::removeById(const string &id, Student &removed) {
    Node *prev = nullptr;
    Node *cur = head_;
    while (cur != nullptr && cur->data.id != id) {
        prev = cur;
        cur = cur->next;
    }
    if (cur == nullptr) {
        return false; // 没找到
    }
    if (prev == nullptr) {
        head_ = cur->next;
    } else {
        prev->next = cur->next;
    }
    removed = cur->data;
    delete cur;
    --size_;
    return true;
}

// 比较两个学生（供排序使用）
int compareStudent(const Student &a, const Student &b, SortKey key) {
    int textCmp = 0;
    double diff = 0.0;

    switch (key) {
    case SortKey::ID:
        textCmp = a.id.compare(b.id);
        break;
    case SortKey::NAME:
        textCmp = a.name.compare(b.name);
        break;
    case SortKey::CLASS:
        textCmp = a.className.compare(b.className);
        break;
    case SortKey::TOTAL:
        diff = a.total() - b.total();
        break;
    case SortKey::COURSE0:
        diff = a.scores[0] - b.scores[0];
        break;
    case SortKey::COURSE1:
        diff = a.scores[1] - b.scores[1];
        break;
    case SortKey::COURSE2:
        diff = a.scores[2] - b.scores[2];
        break;
    case SortKey::COURSE3:
        diff = a.scores[3] - b.scores[3];
        break;
    }

    if (textCmp != 0) {
        return textCmp < 0 ? -1 : 1;
    }
    if (fabs(diff) >= 1e-9) {
        return diff > 0 ? 1 : -1;
    }

    // 同值时统一按学号升序决出先后，保证多次排序结果可复现。
    int idCmp = a.id.compare(b.id);
    return idCmp < 0 ? -1 : (idCmp > 0 ? 1 : 0);
}

// 就地排序（链表插入排序）
void StudentList::sort(SortKey key, bool ascending) {
    if (head_ == nullptr || head_->next == nullptr) {
        return;
    }

    Node *cur = head_;
    Node *sorted = nullptr;
    head_ = nullptr;

    while (cur != nullptr) {
        Node *next = cur->next;
        Node *prev = nullptr;
        Node *p = sorted;

        while (p != nullptr) {
            int cmp = compareStudent(cur->data, p->data, key);
            bool before = ascending ? (cmp < 0) : (cmp > 0);
            if (before) {
                break;
            }
            prev = p;
            p = p->next;
        }

        if (prev == nullptr) {
            cur->next = sorted;
            sorted = cur;
        } else {
            cur->next = p;
            prev->next = cur;
        }
        cur = next;
    }

    head_ = sorted;
}

// 撤销栈：压入一个被删除的学生
void StudentList::pushDeleted(const Student &s) {
    Node *node = new Node(s);
    node->next = undoHead_;
    undoHead_ = node;
    ++undoSize_;
}

// 撤销栈：弹出最近删除的学生
bool StudentList::popDeleted(Student &s) {
    if (undoHead_ == nullptr) {
        return false; // 撤销栈为空
    }
    Node *node = undoHead_;
    undoHead_ = undoHead_->next;
    s = node->data;
    delete node;
    --undoSize_;
    return true;
}

} // namespace ssm
