#ifndef SSM_FILEIO_H
#define SSM_FILEIO_H

#include <string>

#include "linkedlist.h"

namespace ssm {

/**
 * 从文本文件加载学生数据（覆盖当前链表内容，失败时链表保持为空）。
 * 文件格式见 README 与 docs/数据文件格式.md，字段以英文逗号分隔。
 *
 * @param path     文件路径
 * @param list     目标链表，调用前会被 clear()
 * @param message  传出提示信息（成功条数 / 错误位置）
 * @return 成功加载的学生条数；打不开文件返回 -1
 */
int loadFromFile(const std::string &path, StudentList &list, std::string &message);

/**
 * 把整个链表保存为文本文件。先写 .tmp 再替换，避免写到一半损坏原文件。
 */
bool saveToFile(const std::string &path, const StudentList &list, std::string &message);

/**
 * 导出一名学生的成绩单（纯文本），用于打印或归档。
 */
bool exportTranscript(const std::string &path, const Student &s,
                      const std::string &rankInfo, std::string &message);

} // namespace ssm

#endif // SSM_FILEIO_H
