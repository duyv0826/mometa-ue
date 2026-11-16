# Mometa / 拾时者 —— UE 工程版（MometaUE）

叙事型合作卡牌 Roguelike 的虚幻引擎工程。数据层取自 `Mometa-Windows-Demo`（9 份 JSON，
含「给浮生-填坑包」平衡回填：节点权重 26/26/13/13/9/9/4、出牌时限 90s、迈进/退守 ±1/±3/±8）。

## 构建（需要 UE 5.8 + VS 2022）

1. 用 Epic 启动器安装 UE 5.8（建议 `D:\Epic Games\UE_5.8`，去掉调试符号）。
2. 双击 `Mometa.uproject` → 「是」生成项目文件 → 用 VS 2022 打开 `Mometa.sln`。
3. 配置选 **Development Editor**，编译（Ctrl+Shift+B）。
4. 回到编辑器点 **Play**：日志（Output Log）应出现
   `[Mometa] 数据加载完成：69 牌 / 24 敌 / 3 角 / 3 图` 与 `[Mometa] 战斗开始 wen_sheng vs flood_01 ...`。

> 若 .uproject 右键没有「Generate Project Files」，先装 VS 2022 的「使用 C++ 的游戏开发」工作负载
> （含 Unreal Engine 安装器）。UE 装好后也可以右键 .uproject → Switch Unreal Engine version。

## 目录

```
MometaUE/
├── Mometa.uproject            工程文件（UE 5.8）
├── Config/                    引擎/项目/输入配置
├── Data/Raw/                  9 份游戏数据 JSON（与 Demo 同 schema，含平衡回填）
├── Source/
│   ├── Mometa.Target.cs       Game 目标
│   ├── MometaEditor.Target.cs Editor 目标
│   └── Mometa/
│       ├── Public/MometaTypes.h         数据模型（卡/敌/角/图/规则/效果算子）
│       ├── Public/DiceSystem.h          骰子（d4-d12 求和/命运骰/回避骰/升降阶）
│       ├── Public/CardSystem.h          牌库/手牌/撕牌/开局保底/三角牌序
│       ├── Public/BattleSystem.h        战斗结算（一次攻防投骰/反应窗口/姿态）
│       ├── Public/MometaDataSubsystem.h JSON → 内存结构加载器
│       ├── Public/TarotSystem.h         塔罗点亮/能量积攒/M 形态（填坑包六七）
│       ├── Public/MometaSaveGame.h      跨局存档（账号级塔罗累积）
│       ├── Public/MometaWidgets.h       UMG 界面（选人/手牌桌/门扉/战斗 HUD，纯代码构建）
│       └── Public/MometaGameMode.h      游戏模式（战斗纵切 + UI 接线）
└── README.md
```

## 已实现（核心规则均按「给浮生-填坑包」裁定）

- **一次攻防投骰**：双方各投求和，差值定伤者与伤害量；攻击牌=进攻资格，防御牌=提高我方骰点。
- **多骰求和**；骰面 d4→d6→d8→d12 随三角牌序升/降阶（d4 不降、d12 不升）。
- **迈进/退守**：双向同加减（±1/±3/±8 按图），本场战斗内，攻击值钳制 ≥0。
- **撕牌**：打出即撕，战斗结束复原；**取消自由弃牌**，仅手牌超 8 弃回牌库。
- **开局保底**：起手必有攻击牌与防御牌各至少 1 张。
- **回避骰反应窗口**：敌方投骰后、结算前，未打防御牌可投 1~(面数×3)；>闪避 / =半伤且敌方受原伤 / <全伤且两轮 +50%。每场一次。
- **命运骰 1~36** 可替代普通骰（次数限制在调用方）。
- **三角牌序**：仅紧邻前一张生效，战斗→决策下回合多抽一张等 5 类效果。
- **M 形态主干**（TarotSystem）：愚人开局自动亮、单局点亮≥3+能量满可打世界牌进 M 形态（能量上限+50%、特性等级+1，持续至战斗结束、同局不重复）；无标记牌不积攒也不中断能量链。
- **跨局存档**（SaveGame）：已点亮牌名账号级累积，每 5 个折算 1 个起始符馈赠（上限 3）。
- **UMG 界面**（纯代码构建，无蓝图资产）：选人三卡、手牌桌（出牌/计数/结束回合）、门扉三选一、战斗 HUD（双血条/能量槽/意图/信息行）。GameMode 已接线：Play 即进战斗界面，点手牌出牌、结束回合走敌方回合。
- **地图与七类节点**（RunSystem）：12 层推进、门扉 3 候选按权重抽取（26/26/13/13/9/9/4）、第 12 节点固定 Boss、保底「至少 1 线索或危机」；事件三选项按概率掷奖励/战斗/空；时坛三选（能量+30/点亮符/回 6）；秘境 jugs/logic/order 解谜会话（次数限制+失败扣血）；线索削 Boss 增益；奖励 3 选 1。
- **借点机制**（DiceLending，联机核心逻辑）：同面数才可借、借不到不降级、被借点数只供物主下一次投骰、全队 3 次/场、休整牌不计入——填坑包五全裁定落实。
- **视觉样式**（MometaStyle）：六色体系 SlateStyleSet（纸白/暖金/赭棕/青灰/深青 + 角色代表色），纸面板/暖金按钮样式已挂到全部按钮；线描淡彩立绘与场景素材在 `Art/`（运行时可经 ImportFileAsTexture2D 接入）。
- **流程环**（MometaRunController）：开局建牌库（账号塔罗馈赠）→ 门扉 3 选 1 → 按节点类型分发（事件概率掷 / 解谜会话 / 时坛 / 线索削益 / 战斗）→ 奖励 3 选 1 入包 → 推进至 Boss；战斗 HP 跨节点继承，借点场末重置。
- **角色特性**（TraitSystem）：闻笙（每轮首次登记防御→治疗 +2/M+3，治疗轮上限 6/8）、陆砚（记录证据 1-12）、岑烬（伤害延后 2/3 点入余烬池，上限 8/12）——M 形态=特性等级 2 的数值已落。
- **立绘接入**：选人卡运行时 ImportFileAsTexture2D 加载 `Art/` 三张立绘（120×156 显示）。
- **联机骨架**（MometaGameState）：回合槽 0-3（怪物+三玩家）复制、轮次计数、队长制字段、全队借点余量复制；OnlineSubsystem Null（局域网）配置已写入 DefaultEngine.ini。
- **数据层全量加载**：69 牌（14 类效果算子）、24 敌、3 角、3 图（七类节点权重）、rules。

## 待实现（下一步）

1. **编译验证**（第一优先）：UE 装好后 Development Editor 编译，报错逐个修。
2. **节点 → 战斗全接线**：RunController 已有完整 API，GameMode 的 UI 流程改走它（目前 UI 直连一场战斗纵切）。
3. **联机网络层**：GameState/借点已有，接 Session 创建/加入 + PlayerController 复制（匹配/房间 UI）。
4. **剧情/演出**：stories.json 8 场景、battle_lines 台词、形态变换动画（分层文件）。

## 与 Demo 的关系

- Demo（发布版）能玩但不可改代码；本工程是**重新实现的可开发版本**，规则按填坑包裁定落实。
- 数据 schema 与 Demo 一致，`Data/Raw` 可直接用 Demo 的数据替换/扩充。
- 美术方向按《游戏美术规范·线描角色与诗性极简场景 V1.1》执行（线描淡彩 + 六色体系）。
