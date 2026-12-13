#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""学生成绩管理系统 —— 自动化回归测试

用法（在项目根目录）：
    python tests/run_tests.py            跑全部用例
    python tests/run_tests.py T06 T07    只跑指定编号

约定：
    tests/cases/<编号>.in       标准输入（每行一个输入，程序按菜单顺序读取）
    tests/cases/<编号>.expect   期望输出：每行一个“必须出现”的片段（子串匹配）
    tests/cases/<编号>.name     用例名称（可选）

程序输出是 UTF-8，脚本按 UTF-8 解码；匹配采用“包含”而不是全等，便于只断言关键提示。
"""

import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EXE = ROOT / "StudentScoreManager.exe"
CASES = ROOT / "tests" / "cases"


def load_cases(only):
    cases = []
    for in_file in sorted(CASES.glob("*.in")):
        cid = in_file.stem
        if only and cid not in only:
            continue
        expect_file = CASES / (cid + ".expect")
        name_file = CASES / (cid + ".name")
        expects = []
        if expect_file.exists():
            expects = [ln.strip() for ln in expect_file.read_text(encoding="utf-8").splitlines() if ln.strip()]
        name = name_file.read_text(encoding="utf-8").strip() if name_file.exists() else cid
        cases.append((cid, name, in_file, expects))
    return cases


def run_case(cid, name, in_file, expects):
    stdin_data = in_file.read_bytes()
    try:
        proc = subprocess.run(
            [str(EXE)],
            cwd=str(ROOT),
            input=stdin_data,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            timeout=30,
        )
    except FileNotFoundError:
        return False, "找不到 StudentScoreManager.exe，请先编译"
    except subprocess.TimeoutExpired:
        return False, "运行超时（30 秒），可能有死循环"

    output = proc.stdout.decode("utf-8", errors="replace")
    missing = [e for e in expects if e not in output]
    if proc.returncode != 0:
        return False, "退出码 %d（正常应为 0）" % proc.returncode
    if missing:
        return False, "缺少输出：" + " | ".join(missing)
    return True, "通过 %d 项断言" % len(expects)


def main():
    only = set(sys.argv[1:])
    if not EXE.exists():
        print("请先编译：build.bat  或  mingw32-make")
        return 2

    cases = load_cases(only)
    if not cases:
        print("没有找到用例（tests/cases/*.in）")
        return 2

    print("=" * 72)
    print("学生成绩管理系统 自动化测试    共 %d 个用例" % len(cases))
    print("=" * 72)
    passed = 0
    for cid, name, in_file, expects in cases:
        ok, detail = run_case(cid, name, in_file, expects)
        passed += 1 if ok else 0
        print("[%s] %-6s %-28s %s" % ("PASS" if ok else "FAIL", cid, name, detail))
    print("-" * 72)
    print("结果：%d / %d 通过" % (passed, len(cases)))
    return 0 if passed == len(cases) else 1


if __name__ == "__main__":
    sys.exit(main())
