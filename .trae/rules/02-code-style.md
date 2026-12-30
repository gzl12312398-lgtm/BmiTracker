# 代码规范（Trae 自动加载）

## 语言与风格

- 注释用中文，风格紧凑，只在逻辑不直观处写注释。
- 头文件用 `#pragma once`，不用 include guard。
- 类成员加 `m_` 前缀，常量用 `k` 前缀，函数名小驼峰，类型名大驼峰。
- 字符串一律 `QStringLiteral("...")`，不要裸 `"..."` 传 QString。

## Qt 约定

- 信号槽用新语法 `connect(a, &A::sig, b, &B::slot)`，不用 `SIGNAL/SLOT` 宏。
- 校验失败就近提示，不弹全局 MessageBox；输入框边框标红 + 下方文字说明。
- 不做阻塞式弹窗的"是否覆盖"确认后又不覆盖——行为和文案必须一致。

## 数据层

- 所有 SQL 用绑定参数（`prepare` + `bindValue`），禁止字符串拼接。
- 方法失败返回 `false` / `std::nullopt`，并 `qWarning()` 带上 `lastError().text()`。
- 不抛异常，UI 只处理返回值。

## 提交前自检清单

1. `cmake --build build` 退出码 0，无新增 warning。
2. 相关测试程序跑过：`db_crud.exe`、`test_core.exe`。
3. `git status` 里没有 `build/`、`*.db`、`*.user`。
4. 提交信息符合 `<类型>(<阶段/模块>): <中文描述>`。

## 禁止事项

- 提交编译产物、数据库文件、超过 5 MB 的二进制。
- 直接 push main（看板文档与规则文件除外，见 `AGENTS.md` §5）。
- 修改不属于自己的文件；发现问题写进缺陷清单或提 Issue。
- 引入 `AGENTS.md` §1 技术栈之外的任何库。
