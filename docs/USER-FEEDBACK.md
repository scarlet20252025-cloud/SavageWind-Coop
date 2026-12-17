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
