# agents/README.md — 队友三分钟上手

这套目录把"谁在什么阶段交什么文档"写成了可执行的规则。**规则和人一样要进版本库。**

## 一、克隆后你要做的（3 步）

```powershell
# 1. 拉最新
cd d:\00zuoye\SoftwareIntern\BmiTracker
git pull

# 2. 重启 Trae（必须重启，规则只在启动时加载）
#    打开 Trae → 设置 → 规则（Rules）→ 确认能看到 00-project / 01-doc-flow / 02-code-style 三条

# 3. 认领你的角色，把提示词贴进你的智能体会话
#    郭瑨  → agents/roles/FE.md、agents/roles/QA.md
#    韦恩琪 → agents/roles/BE.md、agents/roles/DBA.md、agents/roles/QA.md
```

如果 Trae 没自动加载 `.trae/rules/`，手动兜底：把 `.trae/rules/` 三个文件的内容复制到 Trae 的"用户规则 / 项目规则"设置里，一次性粘贴即可。

## 二、开始一天工作前

1. 读 `AGENTS.md`（总纲，5 分钟）。
2. 打开自己角色的 `agents/roles/<角色>.md`，把 **提示词正文** 整段贴给智能体，作为它的系统提示。
3. 确认上游交付物存在：`docs/prd/BmiTracker_PRD_V1.0.md` 在不在？不在就先问 PM，不要自己脑补需求。
4. 看一眼 `BMI体质评估与趋势预测系统-项目分工.md` 的 §0 看板，知道自己该干什么。

## 三、交付时

- 文档落到 `registry.yaml` 指定的目录，别自创。
- 交接给下游时填一张 `agents/templates/交接单.md`。
- 代码走 PR，PR 描述写三段：改了什么 / 影响谁 / 怎么验证。

## 四、这套规则怎么改

- 改角色职责 → 改 `agents/roles/<角色>.md` + 同步 `registry.yaml`。
- 改流转顺序 → 改 `agents/workflows/` 对应文件 + `AGENTS.md` §3。
- 任何改动都走 PR，至少 1 人看过。**规则不是某个人的私产，但也别偷偷改。**

## 五、校验

```powershell
python scripts/check_agents.py      # 需要 Python 3.10+
```

没有 Python 就手工对一遍：`registry.yaml` 里每个角色，都要在 `agents/roles/` 下有同名 `.md`，且文件头的 `outputs` 与 yaml 一致。
