# agents/README.md — 队友三分钟上手

这套目录把"谁在什么阶段交什么文档"写成了可执行的规则。**规则和人一样要进版本库。**

## 一、把规则拉到本地

**已经在本地有仓库的人**（你们三个）不需要重新 clone，`git pull` 就是拉取：

```powershell
cd d:\00zuoye\SoftwareIntern\BmiTracker
git checkout main
git pull
```

**第一次加入的人**才需要：

```powershell
cd d:\00zuoye\SoftwareIntern
git clone https://github.com/gzl12312398-lgtm/BmiTracker.git
```

## 二、拉取之后会发生什么（先纠正一个常见误解）

`git pull` + 重启 Trae 之后，Trae 会把 `.trae/rules/` 三个文件当成**项目背景知识**读进去。

这带来的是**知识一致**：AI 会知道"这个项目有 8 个角色、有文档流转铁律、代码规范是什么"。

它**不会**带来**多智能体分身**：仍然只有一个会话、一个 AI，不会自动变成 RA/PM/SA/… 八个角色。角色是靠"贴提示词"贴出来的，见下一节。

**验证规则有没有加载成功**：重启 Trae 后开个会话问它

> 这个项目有哪几个智能体角色？各自负责什么？

- 能答出 `RA / PM / SA / DBA / BE / FE / QA / OP` 和三人分工 → `.trae/rules/` 已生效。
- 答不出来 → 你这版 Trae 不认该目录，走下面「方式 C」兜底。

## 三、三种把角色用起来的方式

### 方式 A：每次开会话贴提示词（最简，日常用这个）

```text
1. 新开一个 Trae 会话
2. 打开 agents/roles/<你的角色>.md
3. 复制里面「提示词正文」那一整段
4. 整段贴进会话 → 这个会话从现在起就按该角色工作
```

**换角色就换会话**。同一个会话里不要混两个角色，否则它会一边写代码一边给自己当 QA，判断就不独立了。

### 方式 B：建自定义智能体（长期，一次配置反复用）

如果 Trae 里有「Agents / 智能体」入口，给每个角色建一个，把提示词正文粘进去。以后直接选智能体，不用每次贴文本。

### 方式 C：规则不全时的手工兜底

把 `.trae/rules/` 三个文件的内容整段粘进 Trae 的「规则 / Rules」设置里，一次性粘贴即可。

### 谁该开哪些会话

| 人 | 角色 | 开几个会话 |
| --- | --- | --- |
| 耿宗链（组长） | 指挥官 / RA / PM / SA / OP | PRD 一个（贴 PM）、HLD 一个（贴 SA）、打包一个（贴 OP）、复盘一个（贴 `workflows/00`） |
| 郭瑨 | FE / QA | 界面一个（贴 FE）、验收一个（贴 QA） |
| 韦恩琪 | BE / DBA / QA | 算法图表一个（贴 BE）、表结构一个（贴 DBA）、验收一个（贴 QA） |

> QA 由两人分担但**要分开验收对方的东西**：郭瑨的 QA 会话验算法与数据，韦恩琪的 QA 会话验界面。自己验自己等于没验。

## 四、开始一天工作前

1. 读 `AGENTS.md`（总纲，5 分钟）。
2. 打开自己角色的 `agents/roles/<角色>.md`，把 **提示词正文** 整段贴给智能体。
3. 确认上游交付物存在：`docs/prd/BmiTracker_PRD_V1.0.md` 在不在？不在就先问 PM，不要自己脑补需求。
4. 看一眼 `BMI体质评估与趋势预测系统-项目分工.md` 的 §0 看板，知道自己该干什么。

## 五、交付时

- 文档落到 `registry.yaml` 指定的目录，别自创。
- 交接给下游时填一张 `agents/templates/交接单.md`。
- 代码走 PR，PR 描述写三段：改了什么 / 影响谁 / 怎么验证。

## 六、这套规则怎么改

- 改角色职责 → 改 `agents/roles/<角色>.md` + 同步 `registry.yaml`。
- 改流转顺序 → 改 `agents/workflows/` 对应文件 + `AGENTS.md` §3。
- 任何改动都走 PR，至少 1 人看过。**规则不是某个人的私产，但也别偷偷改。**

## 七、校验

```powershell
python scripts/check_agents.py      # 需要 Python 3.10+
```

没有 Python 就手工对一遍：`registry.yaml` 里每个角色，都要在 `agents/roles/` 下有同名 `.md`，且文件头的 `outputs` 与 yaml 一致。
