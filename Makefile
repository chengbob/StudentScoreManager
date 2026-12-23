# 学生成绩管理系统 —— MinGW / g++ 构建脚本
#
# 用法（在项目根目录）：
#   mingw32-make          编译
#   mingw32-make run      编译并运行
#   mingw32-make clean    清理
#   mingw32-make test     跑自动化测试（需要 python）
#   mingw32-make unit-test 编译并运行 Student 计算函数的单元测试
#
# 如果你的电脑上只有 Dev-C++ / CodeBlocks，也可以直接把 6 个 cpp 文件
# 建一个工程一起编译；命令行等价写法：
#   g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/*.cpp -o StudentScoreManager.exe

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -finput-charset=UTF-8 -Iinclude
LDFLAGS  ?= -static -static-libgcc -static-libstdc++

SRC = src/main.cpp src/student.cpp src/linkedlist.cpp src/fileio.cpp src/stats.cpp src/ui.cpp
TARGET = StudentScoreManager.exe

all: $(TARGET)

$(TARGET): $(SRC) include/student.h include/linkedlist.h include/fileio.h include/stats.h include/ui.h
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

clean:
	-del /Q $(TARGET) 2>nul
	-del /Q src\*.o 2>nul
	-del /Q tests\unit\*.exe 2>nul

test: $(TARGET)
	python tests/run_tests.py

unit-test:
	$(CXX) $(CXXFLAGS) src/student.cpp tests/unit/test_student_calc.cpp -o tests/unit/test_student_calc.exe $(LDFLAGS)
	./tests/unit/test_student_calc.exe

.PHONY: all run clean test unit-test
