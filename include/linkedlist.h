#ifndef SSM_LINKEDLIST_H
#define SSM_LINKEDLIST_H

#include <string>

#include "student.h"

namespace ssm {

/** 排序关键字 */
enum class SortKey {
    ID = 0,
    NAME,
    CLASS,
    TOTAL,
    COURSE0,
    COURSE1,
    COURSE2,
    COURSE3
};

/** 单链表结点 */
struct Node {
    Student data;
    Node *next;

    explicit Node(const Student &s) : data(s), next(nullptr) {}
};

/**
 * 学生单链表。
 *
 * 所有核心数据都保存在这条链表上：结点按指针逐个链接，
 * 增删改查均通过手工维护 prev/next 指针完成，未使用任何 STL 容器
 * 作为存储结构（std::string 仅用于保存字符串字段）。
 * 另外维护一条"最近删除"链表作为撤销栈，删除的学生压栈，撤销时出栈。
 */
class StudentList {
public:
    StudentList();
    ~StudentList();

    StudentList(const StudentList &) = delete;
    StudentList &operator=(const StudentList &) = delete;

    /** 清空全部结点（同时释放内存） */
    void clear();

    int size() const { return size_; }
    bool empty() const { return head_ == nullptr; }

    /** 链表头结点，遍历时使用 */
    Node *head() const { return head_; }

    /**
     * 追加到链表尾部（头插法之外的另一种插入方式）。
     * @return 学号已存在时返回 false
     */
    bool append(const Student &s);

    /** 在下标 index 处插入（0 表示头部） */
    bool insertAt(int index, const Student &s);

    /** 按学号查找，未找到返回 nullptr */
    Node *findById(const std::string &id) const;

    /** 取第 index 个结点，越界返回 nullptr */
    Node *at(int index) const;

    bool hasId(const std::string &id) const;

    /**
     * 删除指定学号的结点。
     * @param removed 传出被删除的学生数据，用于撤销
     */
    bool removeById(const std::string &id, Student &removed);

    /** 就地把链表重新排序（插入排序，改变指针指向，不交换数据） */
    void sort(SortKey key, bool ascending);

    /** 撤销栈：压入一个被删除的学生 */
    void pushDeleted(const Student &s);
    /** 撤销栈：弹出最近删除的学生 */
    bool popDeleted(Student &s);
    int deletedCount() const { return undoSize_; }

private:
    Node *head_;
    int size_;

    Node *undoHead_;
    int undoSize_;
};

/** 比较两个学生，a<b 返回 -1，a>b 返回 1，相等返回 0（同分时按学号决出先后） */
int compareStudent(const Student &a, const Student &b, SortKey key);

} // namespace ssm

#endif // SSM_LINKEDLIST_H
