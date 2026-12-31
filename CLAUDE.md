# Mometa / 拾时者 — UE 工程旧版（MometaUE）

> 这是旧工程目录。活跃开发在 `D:\projects\MometaUE 5.8\`，那份的 `CLAUDE.md` 是现行规矩。
> 进本目录先确认是不是真要改旧版；改之前看一眼 5.8 有没有对应改动，别把两边改分叉。

## 版本身份（别和 5.8 混）

- 数据层：69 牌 / 24 敌 / 3 角 / 3 图（见本目录 `README.md` L12）。5.8 是 69 牌 / 29 敌 / 3 角 / 3 图 / 12 事件 / 6 解谜。数字对不上就说明改错目录了。
- 引擎路径：本目录 README 写 `D:\Epic Games\UE_5.8`；5.8 那份写 `D:\Program Files\Epic Games\UE_5.8`（Launcher 安装版）。开工前先确认实际存在的那个，别照抄。
- 数据来源：`Data/Raw` 9 份 JSON，取自 `Mometa-Windows-Demo`，规则按「给浮生-填坑包」裁定。

## 构建与验收

```
"D:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" MometaEditor Win64 Development -Project="D:\projects\MometaUE\Mometa.uproject" -WaitMutex
```

引擎版本 UE 5.8 + VS 2022（需「使用 C++ 的游戏开发」工作负载）。配置选 Development Editor，编译后回编辑器点 Play。

启动日志应出现：`[Mometa] 数据加载完成：69 牌 / 24 敌 / 3 角 / 3 图` 与 `[Mometa] 战斗开始 wen_sheng vs flood_01 ...`。没有这两行就是数据层没加载成功，不许报"通过"。

## 红线

- 规则以「给浮生-填坑包」为准，README 是规则说明，别混用。
- 数值走 `Data/Raw` JSON，禁在 UI 代码里硬编码。
- 不碰 `Binaries/`、`Intermediate/`、`Saved/`、`DerivedDataCache/`；`.git` 只用 git 命令操作。
- 改完代码要给出验证命令与日志片段，不接受"代码看着对"。
- 本目录 README L62-67 列的"待实现"（编译验证、节点→战斗全接线、联机网络层、剧情演出）是旧版状态，别当成 5.8 的待办。
