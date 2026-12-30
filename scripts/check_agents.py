#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""校验 agents/ 目录的一致性。

不需要 PyYAML，只用标准库 + 简单解析，保证任何装了 Python 3 的机器都能跑。

检查项：
1. registry.yaml 能解析出角色
2. registry.yaml 里声明的每个角色，在 agents/roles/ 下都有同名 .md，反之亦然
3. 角色文件 front matter 的 role / name / owner / files 与 registry 一致
4. 每个角色的 next 指向的角色都存在
5. AGENTS.md、.trae/rules/ 的规则文件、agents/README.md 都存在

用法：python scripts/check_agents.py
退出码：0 = 全部通过，1 = 有问题
"""

import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ERRORS = []
CHECKS = 0


def ok(msg):
    global CHECKS
    CHECKS += 1
    print("PASS  " + msg)


def fail(msg):
    global CHECKS
    CHECKS += 1
    ERRORS.append(msg)
    print("FAIL  " + msg)


def read(path):
    with open(path, "r", encoding="utf-8") as f:
        return f.read()


def parse_registry():
    """解析 registry.yaml，返回 {角色: {"name": str, "owner": str, "files": [...], "next": [...]}}"""
    path = os.path.join(ROOT, "agents", "registry.yaml")
    if not os.path.exists(path):
        fail("缺少 agents/registry.yaml")
        return {}

    roles = {}
    current = None
    list_key = None

    for raw in read(path).splitlines():
        line = raw.rstrip()
        if not line or line.lstrip().startswith("#"):
            continue

        # 角色名行：两个空格缩进 + ROLE:
        m = re.match(r"^  ([A-Z][A-Za-z0-9_]*):\s*$", line)
        if m:
            current = m.group(1)
            roles[current] = {"name": "", "owner": "", "files": [], "next": []}
            list_key = None
            continue

        # 回到顶层（project: 等），角色段结束
        if re.match(r"^\S", line):
            current = None
            continue
        if current is None:
            continue

        # 列表型字段
        m = re.match(r"^    (files|next):\s*(\[.*\])?\s*$", line)
        if m:
            list_key = m.group(1)
            inline = m.group(2)
            if inline:
                items = [x.strip().strip('"') for x in inline.strip("[]").split(",")]
                roles[current][list_key] = [x for x in items if x]
                list_key = None
            continue

        # 标量字段
        m = re.match(r"^    (name|owner|duty):\s*(.+)$", line)
        if m:
            roles[current][m.group(1)] = m.group(2).strip().strip('"')
            list_key = None
            continue

        # 列表项
        m = re.match(r"^      - (.+)$", line)
        if m and list_key:
            roles[current][list_key].append(m.group(1).strip().strip('"'))
            continue

    return roles


def parse_front_matter(path):
    """解析角色文件的 YAML front matter，返回 dict（files 为列表，其余为字符串）"""
    text = read(path)
    if not text.startswith("---"):
        return {}
    end = text.find("\n---", 3)
    if end < 0:
        return {}
    data = {}
    list_key = None
    for raw in text[3:end].splitlines():
        if not raw.strip():
            continue
        m = re.match(r"^(\w+):\s*(.*)$", raw)
        if m:
            key, value = m.group(1), m.group(2).strip()
            if value == "[]":
                data[key] = []
                list_key = None
            elif value:
                data[key] = value.strip('"')
                list_key = None
            else:
                data[key] = []
                list_key = key
            continue
        m = re.match(r"^\s+-\s+(.+)$", raw)
        if m and list_key:
            data[list_key].append(m.group(1).strip().strip('"'))
    return data


def main():
    print("=== 1. registry 与 roles 目录一致性 ===")
    roles = parse_registry()
    if not roles:
        fail("registry.yaml 未解析出任何角色")
    else:
        ok("registry.yaml 解析出 %d 个角色：%s" % (len(roles), ", ".join(roles.keys())))

    roles_dir = os.path.join(ROOT, "agents", "roles")
    if not os.path.isdir(roles_dir):
        fail("缺少 agents/roles/ 目录")
        return report()

    disk = sorted(f[:-3] for f in os.listdir(roles_dir) if f.endswith(".md"))
    for name in disk:
        if name not in roles:
            fail("agents/roles/%s.md 存在，但 registry.yaml 里没声明" % name)
        else:
            ok("角色 %s 在 registry 与 roles/ 中都有" % name)
    for name in roles:
        if name not in disk:
            fail("registry.yaml 声明了 %s，但 agents/roles/%s.md 不存在" % (name, name))

    print("\n=== 2. front matter 与 registry 对齐 ===")
    for name in disk:
        fm = parse_front_matter(os.path.join(roles_dir, name + ".md"))
        if not fm:
            fail("%s.md 缺少 YAML front matter" % name)
            continue
        if fm.get("role") != name:
            fail("%s.md 的 role 字段是 %r，应为 %r" % (name, fm.get("role"), name))
        else:
            ok("%s.md front matter 的 role 字段正确" % name)

        if name not in roles:
            continue
        reg = roles[name]
        for key in ("name", "owner"):
            if fm.get(key, "") != reg.get(key, ""):
                fail("%s 的 %s 不一致：front matter=%r，registry=%r"
                     % (name, key, fm.get(key, ""), reg.get(key, "")))
            else:
                ok("%s 的 %s 与 registry 一致" % (name, key))

        fm_files = sorted(fm.get("files", []))
        reg_files = sorted(reg["files"])
        if fm_files != reg_files:
            fail("%s 的 files 不一致\n      front matter: %s\n      registry    : %s"
                 % (name, fm_files, reg_files))
        else:
            ok("%s 的 files 与 registry 一致（%d 项）" % (name, len(fm_files)))

    print("\n=== 3. next 引用可追溯 ===")
    for name, meta in roles.items():
        for one in meta["next"]:
            if one not in roles:
                fail("%s 的 next 指向不存在的角色 %r" % (name, one))
    ok("next 引用检查完毕（共 %d 个角色）" % len(roles))

    print("\n=== 4. 必备文件 ===")
    required = [
        "AGENTS.md",
        "agents/README.md",
        "agents/registry.yaml",
        ".trae/rules/00-project.md",
        ".trae/rules/02-code-style.md",
    ]
    for rel in required:
        if os.path.exists(os.path.join(ROOT, rel)):
            ok("存在 %s" % rel)
        else:
            fail("缺少 %s" % rel)

    return report()


def report():
    print("\n----------------------------------------")
    print("共 %d 项检查，%d 项失败" % (CHECKS, len(ERRORS)))
    if ERRORS:
        print("\n需要修正：")
        for e in ERRORS:
            print("  - " + e)
        return 1
    print("全部通过。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
