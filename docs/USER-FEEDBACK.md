# 用户反馈问题台账（按最新优先级）

> 用户最新强调：**状态同步才是重点**——四人物理状态同步、怪物状态/位置、动物状态/位置、过场防卡死（Lynel 人马过场几乎卡死全员、剧情人马鬼畜抽搐/卡死）、物品掉落破坏。门为次要，不再投入优先精力。每个问题必须记录状态与证据，不得遗漏。

| # | 反馈问题 | 优先级 | 状态/代码证据 | 当前处理/备注 |
|---|---|---|---|---|
| 1 | 人马（Lynel）过场动画几乎卡死所有玩家；剧情人马鬼畜动作/混乱抽搐/卡死 | P0 | 已加 STORYGUARD（非共享外层 quest 不传播内层 Demo、demo_as 30s 上限、evcalm 3s 新鲜度）； 日志有 `event now: ... Water_Relic / RinelMt`、`evcalm: an event holds our Link (AS DemoWait)`；旧 `story_hold` 阻塞等待曾在咕咕鸡过场 57.8s 卡死；已改为异步 inbox，但共享过场相关风险未清 | 子代理 cutscene-sync 调查中；需要本机/朋友日志复现 |
| 2 | 四人玩家状态下物理同步；磁铁（Magnesis）控制物体总有玩家完全看不到状态同步 | P0 | 日志曾有 `TBox_Field_Iron ... RIVERFLOAT` 错固定；已做 MAGNECHEST 排除 TBox；4 人对象分发/视图/owner 可能漏 guest | 子代理 physics4p 调查中；对象包是否覆盖所有 link 待查 |
| 3 | 怪物状态/位置不同步（4 人）；人马原地跑步/动作混乱 | P0 | 已做 LYNELHOLD（3s 新鲜度/handback 5s 冷却）、enemy_takeover_clean（layer1 Move_* 清理）、wake/kick 守则；尚无实机验证 | 子代理 enemyanimal4p 调查中；需日志/分屏验证 |
| 4 | 动物状态位置不同步（4 人：fauna/wildlife/critters/NPC/道路 NPC） | P0 | 已做 NPC multi 选择/咕咕鸡共享（CUCCOVIEW2）/keese 修复；fauna/wildlife 可能仅 partner 或本地 | 子代理 enemyanimal4p 调查中 |
| 5 | 物品掉落/破坏同步（4 人），箱子打爆→卢比落地→自己捡起 | P0 | 已实现 TBOXDROP：TBox 纳入 obj_breakable/EV_OBJ_GONE、crate_watched、brk_vanished 当帧 loot_break、Rupee 用 wallet_base、loot_own picked、RECON 敌杀；loot_pair 4 人限制/钱包多源/race 仍待修 | 子代理 drop4p 调查中；RUPEE_SHARE 钱包捷径默认关闭 |
| 6 | 门状态下同步（客机开门主机碰撞未开、堵门/被困） | P2（次要） | 旧 play_anim/移刚体被证伪；DOORNATIVE opt-in 已写（1.9.0 地址 + 首指令校验）未实机；默认关闭 | 用户要求降优先级；保持 opt-in |
| 7 | Linkle 卓拉服换装 host 崩溃 | P1 | 日志 `Dm_CoopM_Armor_002_Head/Upper`；capstone 显示 `operator new(0x18)` 未判空→空 this（堆耗尽/损坏可能）；LOOKCRASH2 收窄绑定未验证；已加 HAIRTEX=0 A/B | 待 A/B 验证；不放弃 Linkle 外观 |
| 8 | 怪物被一人击杀后另一人回去仍看到怪 | P0 | 已实现 KILLS-REJOIN（IN_WORLD 变化重发+15s 兜底）、RECON 记录敌杀、换房清 SK/fardead、fdval 先判 | 未实机验证 |
| 9 | 矿石可见但全员打不动 | P1 | MINERALFIX：无 life 地址矿石 vanish 不当破坏；未实机 | 交付中 |
| 10 | 磁力铁箱不同步 | P1 | MAGNECHEST：RIVERFLOAT 排除 TBox；RIVERFLOAT 与 TBox 关系需按新物理审查复核 | 未实机 |
| 11 | 时停物体飞出后队友视角消失 | P1 | STASISLAUNCH：OBJ_VEL_MAX 25→120，raw_speed 更新 moved_ns；对象速度校验改模长 | 未实机 |
| 12 | 咕咕鸡队友看不到被攻击/过场卡死 | P1 | CUCCOVIEW2：地图 Kokko 本地、运行期 Kokko 共享，Demo013_0 local_reaction；曾修 57.8s story_hold | 未实机 |
| 13 | 进入游戏崩溃/连续崩溃 | P1 | 多因 Linkle 卓拉服；另有 0xC0000409 读档崩溃日志待查；已在 §28/37 记录 | 需新构建日志 |
| 14 | 死亡/读档循环 | P1 | DEATHLOOP 修复（连续死亡计数）此前已做 | 未实机 |
| 15 | 教学机器人本地/同步 | P2 | TUTORIALOWN 排除 Enemy_Guardian_Mini_Practice | 未实机 |
| 16 | 门/箱/Key item 等其他同步 | P2 | 按用户最新反馈排序，暂缓门 | — |
| 17 | 用户体验/交付：桌面整洁、键位分享、README 汉化、文档、自测指南 | P2 | 已完成 README.zh-CN、键位分享、LOCAL-COOP-TEST、analyze_coop_log.py | 已交付 |
| 18 | 神兽 Vah Ruta：静止器定住的物体本机动了、队友那边完全没动 | P0 | 旧构建日志：32884 `DgnObj_AncientBall_05 frozen by our Stasis: ours (claim 1)` → 32913 `released here`，仅本机记录；同局对象表 80 个、`DgnObj_IbutsuWaterPlane*` 576 次 claim、16 槽对象包 | STASISPRIO（stasis/carried 排序最前）+ STASISCLAIM（对方活跃 STASIS 认领优先）+ VAHWATER2 降对象数；未实机（§65） |
| 19 | 神兽 Vah Ruta：冰封喷水口后队友水车停，本机仍喷水/水车仍转 | P0 | `runes.inc::ice_frame` together 只认 CDungeon*/overworld；日志 25605 进入 `MainFieldDungeon/RemainsWater` 后无任何 `cryonis:` 行 | VAHICE：together 改为任意非 overworld 同区（2026-12-18 23:45，§65）；未实机 |
| 20 | 磁力控制的物体剧烈抽搐 | P0 | 新会话 0 条 `held by our Magnesis`（未证明本地抓取检测）；旧局 80 对象/终端体 churn；无包级证据 | MAGPROX（移动中不因靠近被抢）+ obj_active_keep（主动持有再抬 gen）+ MAGSEND（磁力对象优先发）+ MAGDIAG（§68）；未实机；双方同时持有无解 |
| 21 | NPC 原地踏步 | P0 | 新会话 22 min：262 follows / 253 own AI；Zora126 34/33；Zora028/029 重 tracked 42/34；30 个 NPC 抢 16 槽、只发 10 个 | NPCTTL 3s + NPCSEND 16 + NPCKEEP 迟滞 + NPCSTEP 帧率无关 + NPCPUT 不再跳过写 + NPCDIAG（§67/§68）；未实机，“原地踏步”直接机理待 NPCDIAG 采样 |
| 22 | 退出神兽回主世界建 avatar 时崩溃（`no function at f800000070010965`） | P1 | 旧构建 2026-12-18 23:57:48，0xC0000409；§66 / LEAD-16 | 未修；需新构建复现与栈定位 |

## 2026-12-18 03:03 更新（round 23–28 对应修复）
- #1 过场：STORYRETRY（开场通知队列满 2s 重试）、STORYBURST（inbox 4→8 满时淘汰最旧）、STORYACK（ACK 1s 重试）已实现；evanim/astree 动作帧一致性仍待实机。
- #2 四人物理/Magnesis：对象包为其他 guest 预留 4 槽并轮转本地对象（OBJ4P）已实现；RIVERFLOAT 已排除 Iron/Metal/Steel/TBox；未实机。
- #3 怪物：LYNELHOLD（owner 3s 新鲜度 + handback 5s 冷却）、enemy_takeover_clean（清 layer1 Move_*）、wake/kick 守卫；LYNELSTABLE 交接清 weapon loose 指针；未实机。
- #4 动物：fauna 已按 world_players 循环；WILDLIFE4P 让 host 接受任意 world guest 的 poll（单 roster/token 限制仍存）；critters 默认关闭（SAVAGEWIND_COOP_CRITTERS=1 才开）；horse 由 multi_run 按 guest view 调用。未实机。
- #5 掉落/卢比：TBOXDROP（TBox 入破坏/loot 管线、Rupee 钱包基线）、TBOXONE（host 单源共享，guest 只去重）、同区远距掉落进 far 队列、COOP_FRAG_SLOTS 32/敌包预留 4 槽已实现；未实机。
- #7 Linkle：capstone 证实崩溃为 operator new(0x18) 未判空→空 this（HLE 堆耗尽/损坏假设）；LOOKCRASH2 只收窄非头部纹理绑定，未证实；HAIRTEX=0 可 A/B。
- #13 读档 0xC0000409 崩溃：仍需新构建日志定位，未结论。
- 以上最新构建 exe 9d3ecfa444e1072dbc784950374720010329480d9817370cd54545dfa9e1075e，17 模式 + crate 单测通过，待明天实机验证。
- 2026-12-18 03:43 补充：SKHOST（SESSIONKILLS 重发仅 host，§55）、ACKRESET（换房清 story ACK 待重试队列，§56）、TBOXKEEP（guest 破坏 TBox 且 host 未加载时保留本地掉落，§54）、REVIEWFIX（drop_hold_q 越界、drop_far 重试/满队列、主接管 layer1 清理、STORYRETRY 成功后停止重复发送，§53）、ENEMYRESERVE2（敌包预留槽按实际新条目精确计算，§52）、EVANIMCAP（evanim 列表容量 *24，§51）已实现；最新 exe 05322ea020fb03a69958ee7c88cbb45eb1db812c5524ab977fc35893584ac485，17 模式 + crate 单测通过，未实机。

---
后续线索与待验证/待修复项统一登记在根目录 [OPEN-LEADS.md](../OPEN-LEADS.md)（`LEAD-01`–`LEAD-12`，可用 `grep -n "^## LEAD-"` 查找）。
