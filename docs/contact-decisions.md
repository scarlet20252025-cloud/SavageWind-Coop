# Contact 技术决策与待验证假设

2026-12-17 回顾整理，程序基线 f615e83。下文按已有反馈、源码和测试归纳。备选解释与实验是供接手者复查的建议，未执行的实验不计入测试结果。参见 [测试台账](../FIXES-PROGRESS.md)、[旧问题清单](COOP-CONTACT-REVIEW.md) 和 [三机验收](contact-battle-067.md)。

## 01 守护者红线与实际受击者不同

**证据**　玩家报告瞄准队友却打中自己。runtime/coop/beams.inc 的 beam_aim_at_point 根据光点与玩家的距离选择红线附着对象。beam_watch.inc 的 beam_freeze_ray 则保留发射方向。两者可以不同。截图无法确定哪一帧发生了偏差。

**选择与代价**　f615e83 在 1.35 米有效范围内，优先保留距离比最近者多不超过 0.35 米的锁定对象。直接按红线目标扣血会破坏途中挡枪、闪避和盾反。保留实测射线意味着红线仍可能短时落后。阈值是工程初值，没有三机实测标定。

**如何区分**　用相同站位分别测试静止、交叉和第三人插入射线。对齐发射帧、红线目标、射线起点方向及各端首次受击时刻。若静止时红线一直正确但各端射线不同，优先查发射事件与副本生成。若射线一致而中途有人挡住，不能仅凭受击者不同判定锁定错误。

## 02 多人围攻、换主与死亡

**证据**　玩家观察到怪物抽动、血条未空便倒下。enemies_frame.inc 分别处理控制权、累计伤害和死亡。pvp.inc 还使用前次碰撞采样。换主前后的采样可能来自不同模拟端。现有证据尚不能确定血条异常由重复伤害造成。

**选择与代价**　以敌人、来源、攻击序号关联动作，交接时重置近战轨迹，保留短暂接触保护。仅依赖序号会遗漏换主后重新编号的同一挥击。全局冷却又会误伤不同敌人的并发攻击。strike.inc 的 220 毫秒交接保护和 600 毫秒同攻击保护可能吞掉快速连击。死亡消息只关闭攻击窗口，实际生命沿用累计结算，骷髅散架单独处理。

**如何区分**　先固定控制端，再在同一挥击中途换主。建议采集控制端、动作、序号、原生扣血、补偿扣血、累计伤害和显示血量。若生命只扣一次且显示滞后，查血条刷新。若固定控制端也双扣，先查原生与补偿重叠。若仅换主后出错，复核旧来源迟到事件与轨迹重置。不要先扩大冷却。

## 03 飞行途中换主与拥堵

**证据**　arrows.inc 和 shots.inc 可以在离手后才判定命中。离手时的锁定对象不一定是最后碰撞对象。射弹闪烁也可能是副本寿命问题，命中去重测试无法验证画面。

**选择与代价**　发射时保存攻击信息，碰撞时路由到实际受击者。coop_net_send_flight 只剩一格时保留原命中事件，牺牲附加去重信息。flight_take 按来源保留最近 32 条标记，不能保证跨区、重连或队列耗尽时恰好结算一次。

**如何区分**　分别测试正常队列、仅余一格和完全满载，交叉测试离手前后换主。按射弹 ID 对照生成、移除、发送、接收和扣血次数。若只有画面重复，查副本生命周期。若同一发射被两个来源各报一次，现有按来源去重不足，需验证跨来源的射弹身份。

## 04 宝箱与任务卢比

**证据**　上游 68d15f1 增加卢比分享。定制版 grant_queue.inc 会按连接延迟发放。若单独发送卢比，存在标记仍在等待而货币先送出的路径。这是合并审查识别的风险，未取得现场乱序日志。

**选择与代价**　2eddbb8 将卢比分块并入同批奖励，recon_journal.inc 按位置记录同名分块。仅按名称去重会吞掉多个 999。批量入队占用更多空间，队列入队成功也不能证明对端钱包已写入。

**如何区分**　flow 覆盖最大金额、重复记录和重放。另需实机测试共享钱包开关、队友距离、领取中断和重复重连。若标记与分块完整到达但余额不变，检查领取资格与钱包可写性。若同一标记被两端报出不同金额，检查较短记录是否遗留旧尾块。

## 05 卡死与高空收伞仍待定位

**证据**　玩家报告打鸡后原地走，房主退出后恢复。另一次高空开伞立即收回，传送后恢复。两种恢复操作都会同时改变多个状态，不能据此认定共享根因。421c9a7 的奖励补偿只说明有获取途径，无法证明空中动作不会中断。

**下一步**　分别比较单人、联机、队友离开和区域重载。建议在恢复操作前后记录过场等待、输入许可、位置修正、接地状态、动作切换和滑翔伞持有标记。输入正常且每帧被拉回时优先查位置写入。输入被禁且过场没有退出时优先查等待清理。已有滑翔伞却退出动作时，先查动作取消条件，避免反复补发奖励或强制传送。

## 06 咕咕鸡过场（Demo013_0）：阻塞等待与远端启动路径（2026-12-17 复查，程序 f615e83）

**证据**　2026-12-17 00:53 本机旧版（Travel 构建 `26e4d07`，protocol 126）日志 `Co-op/play/savagewind.log`：`[coop] event now: ... Demo013_0 / Demo013_0` → `[coop] story: waiting for the other player(s) before Demo013_0 / Demo013_0 (mask 03)` → `[hang-watch] no frame for 10 s` → 57.8 秒后 `[coop] story: stopped waiting before Demo013_0 / Demo013_0 after 57.8 s: the other player is gone`，之后才恢复。阻塞等待把模拟线程卡住数十秒属实。
`48bc95a` 起：删除 `story_hold`（`STORY_HOLD_NS`/`wait_mask` 等待循环）；`sync_policy.h` 的 `local_reaction()`（仅 `Demo013_0`）在 `story_shared()` 中返回 false，发送（`story_started` 与 called-cutscene 路径）和接收（`story_ev`）两侧都拒绝，接收侧对旧版发来的 Demo013_0 回 ACK not started；`Kokko` 已从 `animal_name()` 的共享动物列表移除（`enemy_name`/`spawned_seen` 均随之排除）。`story_inbox.inc` 改为 4 槽异步收件箱，满则拒绝并回 not-started；`STORY_WAIT_NS` 为帧驱动的异步超时，不是线程阻塞。
**已跑测试**　2026-12-17 11:52 在当前 `codex/coop-contact` HEAD 的代码（`f615e83`）重新编译 `tests/test_coop_net.c` 并跑 17 个模式全 PASS；其中 `contact` 的 `scenes` 场景测试通过，并断言 `local_reaction("Demo013_0") && !local_reaction("Demo013_01")`。`runtime/` 中已无 `story_hold`/`STORY_HOLD_NS`/`wait_mask` 残留，也没有 `usleep`/`nanosleep`/条件变量等待。
**未测边界**　没有三机实机复测。**本机游戏目录当前安装的仍是旧 Travel 构建**（`Co-op/savagewind.exe` SHA-256 `216b58a8…`，manifest 0.6.6 / protocol 126），不是 0.6.7 Contact（protocol 127，`build/savagewind.exe` SHA-256 `91d515e7…`）；在旧版上复测仍会复现等待。要验证需全员更新到同一新包。现有崩溃日志 `build/crash2332`（23:34）发生在 `Demo331_0` 做饭过场之后、avatar 头部 puppet 重建时（`FATAL: no function at f800000070010965`），没有 Demo013_0 记录，不能归因咕咕鸡；一般性闪退仍未结案。
**下一步**　在 0.6.7 Contact 构建上做三机实机：打鸡触发反击、队友在过场中离开/重连/对话中触发，确认无 `hang-watch`、无 `story: waiting`、无 FATAL；同时观察 `story: ... told the other player` 不应再为 Demo013_0 出现。

## 07 蝙蝠/野生动物与 NPC 同步修复复查（2026-12-17，程序 f615e83）

**复查范围**　`48bc95a` 引入的 `Enemy_Keese`/动物副本去重、`wildlife_spawn_fresh`/`wildlife_follow_range`、`road_rider`/`road_sync_name`、`npc_follow` 坐骑保护与 `horse.inc` 骑手修订；这些改动不在本机已安装的 Travel 构建（`26e4d07`）里。
**证据（代码）**　
- 旧行为：guest 距 host <100m 时立即删除自己所有未受击的 Keese（字符串 `the host's swarms are shown`）；现在该段已删除（[enemies_frame.inc](runtime/coop/enemies_frame.inc) 中已无该分支）。新逻辑：仅当宿主同 id 的 Keese 副本已创建、存活、`following`、出生 ≥150ms、名称一致（`keese_replacement`，`combat_visual.inc:19-22`）且宿主位姿 age<0.35s 时，才在 30m 内一对一删除本机原生 Keese；每个副本只替换一只（`keese_paired`）；没有合格副本就保留本机蝙蝠。`Animal_` 运行时副本需 `wildlife_spawn_fresh`（age<0.65s、heard<0.75s）且在 65m（近期卸载 60s 内 42m）内才创建；跟随距离 85/65/42m（`beam_watch.inc`），Keese 副本创建失败重试由 5s 缩短为 0.75s。
- NPC：`road_rider()`（`social_visual.inc:20-27`，骑马的 `Npc_Road_` 清单）现在同时被 `road_sync_name()`（`road_name`，guest/host 均不再同步骑手）和 `npc_name()` 排除；`npc_follow` 对 `horse_rider_name()` 且远端/本地 AS 含 `Horse`/`Ride` 的旅人释放为本地 AI（"traveller follows local mount"）。`horse.inc`：预挂鞍马匹共享改为需 `SAVAGEWIND_COOP_HORSEOWN=1`（默认由旧的开变成关）；鞍/缰候选需距马体 <0.75m（`horse_tack_matches`）；`RiderMark` 30s 缓存防短时流送缺口；座鞍偏移 >阈值 450ms 重选马；换同型号马会 `horse_forget`。
**已跑测试**　2026-12-17 11:52 在 f615e83 代码上重编 `tests/test_coop_net.c` 的 17 模式全 PASS；`contact` 日志含 `PASS Keese: controller, pending, dead, warmup, stale and following`、`PASS rider: unmounted saddled horse ignored by default, explicit opt-in`、`PASS horse: adjacent saddle, rider mismatch and invalid pose`、`PASS Guardian fixed ray, recovery lock and wildlife streaming hysteresis`，并断言 `road_sync_name("Npc_Road_026")==false`、`"Npc_Road_005"==false`、`"Npc_Road_001"==true`、`"Animal_Donkey_A"==true`。
**构建核对**　仓库 `build/savagewind.exe`（2026-12-17 11:04，SHA-256 `91d515e7…`，即 0.6.7 Contact 构建）含新字符串 `traveller follows local mount`、不含旧 `the host's swarms are shown`；游戏目录当前旧 exe（`216b58a8…`，Travel `26e4d07`）相反，证明旧版仍带旧的蝙蝠“宿主附近即清空全部”逻辑和旧骑手处理。
**残留与未测**　
- NPC/道路同步的归属、距离与 `partner_here` 仍使用 `coop_net_get_remote()`（默认 `partner_pid` 视图）；`npc.inc`/`roadnpc.inc` 无 `coop_net_view`/`coop_net_world_players` 调用。3 人房里额外客机不在主人/NPC 归属决策和 `lock` 判定内，只能借主机转发跟随；这是已知的 partner-only 限制，未在本次修复。
- `npc.inc`/`roadnpc.inc` 帧逻辑没有独立场景测试（现有测试只覆盖纯函数策略和断言）；Keese 去重需要副本进入 `following` 且位姿新鲜，丢包/抖动时有意允许短暂重复；真实三机手感仍待验证。
- 本机游戏目录不是新构建；必须安装 0.6.7 Contact（protocol 127）后才能实测以上修复。

## 08 NPC/道路多玩家归属（NPCMULTI，2026-12-17，提交 c1f20a6，基于 f615e83）

**问题**　`npc.inc` 与 `roadnpc.inc` 的归属、距离、`partner_here` 只调用 `coop_net_get_remote()`（默认 `partner_pid` 视图）；3 人房里额外 guest 不参与 NPC 归属/距离/锁定判断；host 的 `npc_follow` 用合并 `link_for()` 读位姿/标志，可能取到另一个 guest 只报 LOADED 的条目（无 MTXPOS）而释放跟随；host 复制 guest 的 road traveller 只在 partner 在/近时进行。
**改动**　
- `sync_policy.h`：NPC 阈值常量与纯函数 `npc_owner_choice()`（所有 guest 候选；最近者、`NPC_MARGIN`、`NPC_HOLD_NS`、谈话、host 暂停、失去加载立即换主；返回 0=host 或 guest id）；`tests/test_coop_contact.inc` 增 16 组断言覆盖上述分支。
- `npc.inc`：`struct Npc` 增 `owner_pid`；host 用 `coop_net_enemy_candidate()` 遍历所有世界 guest 候选；NPC 条目带 `OWNER` 位（现有 `build_enemies_for` 转为目标 guest 的 `GUEST_RUNS` 并向其他 guest relay owner 位姿，线格式不变）；host 的 `npc_follow` 用 `coop_net_enemy_pose(hash, owner_pid)` 从 owner guest 的 link 读位姿+MTXPOS（guest 读 host 包）；`npc_scan` 的“最近玩家”距离在 host 上遍历 `coop_net_world_players()` 的所有世界玩家。
- `roadnpc.inc`：`road_guest_here()` 按 origin guest 的同区/近距离状态复制和保留额外 guest 的 traveller（host 不再要求 partner 在场/在附近）；`road_talk_pose()` 按 link 查 LOOK 并取其位姿/标志（避免合并标志取到非谈话 guest 的副本）；talk hold 与 talk copy 条目支持任意 guest。
- `enemies_frame.inc`：Keese 副本重建时清零 `keese_paired`（槽位重用边界，先前复查发现）。
**验证**　2026-12-17 12:28 重新编译 `tests/test_coop_net.c` 并跑 17 个模式全 PASS（contact 含新增 `npc_owner_choice` 断言）；完整 `Co-op/build_coop.sh` 构建 exit 0，`build/coop-dist/Co-op/savagewind.exe` SHA-256 `9f8d8888440a3836801b5b678549010fd3f03ff8f98f81825c7fd535aac494c3`，`SavageWind-Coop.zip` SHA-256 `29a0a0a558c93b526e19eb3b95475161a5b166926dca8291eeb5e5a62e99ef9f`（0.6.7，protocol 127）；exe 含新日志字符串 `guest %d runs it now`。未安装到游戏目录（仍为旧 Travel 26e4d07 构建）、未做启动器冒烟、无三机实机。
**边界/未测**　协议未升版（`OWNER` 位只在 host 本地列表，`build_enemies_for` 在发送前清除并转成现有 `GUEST_RUNS`/POS 位），但 **host 与所有 guest 都必须使用含本修复的同一构建**（旧 0.6.7 Contact host 仍只会把 guest NPC 给 partner，旧 guest 收到 owner 为其他 guest 的 relay 仍按原有 GUEST_RUNS 缺失逻辑跟随 host 位姿，不会跑错但 owner 归属仍旧）。NPC/道路帧逻辑无场景级测试（仅策略函数断言），尤其是 road 的 guest→host 复制、talk hold 与三 guest 切换需要实机复测；出问题可先 `SAVAGEWIND_COOP_NPC=0` / `SAVAGEWIND_COOP_ROADNPC=0` 关闭验证。

## 09 咕咕鸡群可见性与房门动画同步（CUCCOVIEW / DOORSTATE，2026-12-17，提交 459784c）

**CUCCOVIEW 现象/证据**　联机实测（0.6.7，NPCMULTI c1f20a6）中本机 `savagewind.log` 显示 `event now: ... Demo013_0 / Demo013_0`（13:55:20、13:57:29），无死锁、无 FATAL；但队员看不到玩家被一群咕咕鸡围攻。原因：`48bc95a` 为消除阻塞等待不仅把 Demo013_0 本地化，还从 `animal_name()` 删掉了 `Kokko`，咕咕鸡（含反击时生成的 `Animal_Kokko_*` 群）不再作为共享动物同步，远端没有这些鸡。
**选择**　恢复 `animal_name()` 中的 `"Kokko"`（enemies.inc）：咕咕鸡重新按动物（Enemy 表，位置/AS 跟随）同步，行动端生成的反击鸡群会以 `SPAWNED` 运行时条目复制到对方；反击过场 `Demo013_0` 仍由 `local_reaction()` 保持本机（不重发 EV_STORY、不恢复 `story_hold` 阻塞等待），所以旧死锁不会回来。代价：双方各自的鸡位置/AI 可能短时不一致、可能短暂重复；抱鸡（`CARRYOWN`）沿用已有保护。
**DOORSTATE 现象/证据**　队友开房门：本机日志 13:57:52 `doors: the other player plays DoorSlideOpenR: TwnObj_Village_SheikerDoor_A_01 opens here (Slide, 0.9 m)`，13:57:56 本机 `closed again (Close_Slide)`（固定 3.5 s 计时）。用户反馈另一边门是关的且出不来、打不开。`doors.inc` 本来就是“只播动画、不动本地门的 AI 和碰撞”（见文件头注释），开门时长/碰撞两端各自不同 → 会出现一端显示开、另一端仍堵死。14:00:11 后 host 状态包停止，本机 14:00:21 记 `host lost (no state packet for 10 s)`，本机无 FATAL；朋友端崩溃需其 `Co-op/play/savagewind.log` / `exit.log` 才能定位，现有证据不能归因于门。
**选择**　在真正的门 AI/碰撞状态同步实现前，`doors_on()` 改为默认关闭的 opt-in：仅 `SAVAGEWIND_COOP_DOORS=1` 时恢复旧的仅动画行为；默认各端门完全本地处理，避免“看着开、走不过/被关在里面”。没有协议变更。
**验证**　2026-12-17 14:07 构建 `Co-op/build_coop.sh` exit 0；`build/coop-dist/Co-op/savagewind.exe` SHA-256 `40a883cc8df4b0085d0a5e4387addacdb9feb6b3c0be063d244c1f7c61ccf301`，`SavageWind-Coop.zip` SHA-256 `e37fded8803b5fe69b6a246df37d30d4f1aefc2f7de89385f79dcaad8a61a228`（0.6.7，protocol 127）；`tests/test_coop_net.c` 17 模式全 PASS。已覆盖本机游戏目录的 Co-op 文件（保留 play/local；`savagewind.ini` 已是 Direct 联机配置（地址与房间码不记录））。
**未测/下一步**　双端都需更新到同一新构建（含本提交）才能共同生效；三机/真实画面验证待做。真正的房门状态同步有待研究门 AI/碰撞接口（不是 play_anim）；朋友闪退需取回其日志再定位。开关 `SAVAGEWIND_COOP_DOORS=1` 仅用于对比旧行为，不建议日常开启。

## 10 地图传送到队友 + 遥控炸弹导致 host 崩溃（MAPTPBOMB，2026-12-17，提交 3721213）

**证据（朋友主机端日志 `savagewind(1).log`）**　14:00 前后：`maptp: A on player 1's arrow: teleport asked for, closing the map` → `avatar despawn 72ec3c0600 -> 1`（队友状态包 stale 3.0 s）→ `tpbuddy: refused (no other player)` → 关闭地图同一帧 `spawn Dm_CoopW_RemoteBombCube ...` 占用 spawn gap → `avatar Dm_CoopLinkS_M ... -> 0`（`spawn_gap_busy` 拦下 = `avatar.actor` 为 NULL）→ `[plat] access violation: read at 0x3a4` → `exception c0000005 accessing 0x3a4`，backtrace `savagewind+10bbb3 (pup_need) ← +d1c90 (bombsnd_frame) ← +59771`。与代码一致：`avatar.inc::pup_need` 在 `p->actor` 为空时直接读 `avatar.actor + ACTOR_MTX`；`pvp.inc::bombsnd_frame` 的 `want` 未检查 `avatar.actor/avatar_alive`。本机 guest 端日志在 14:00:13 记 `objects: BoxWater ... let go`，14:00:14 起 state stale，14:00:21 `host lost (no state packet for 10 s)`，无 FATAL。
**改动**　`avatar.inc::pup_need` 在创建 puppet 前加 `!avatar.actor || !avatar_alive()` 直接返回 false（失败帧重试由调用方下次调用处理；`retry_ns` 未设置故不会等 2 秒）；`pvp.inc::bombsnd_frame` 的 `want` 加 `avatar.actor && avatar_alive()`。两者防御性覆盖同一类“avatar 暂时 despawn（地图传送/状态 stale/读档）而其他每帧 helper 仍被调用”的解引用。房门的 `doors.inc` 默认关闭（DOORSTATE）也随本构建生效。
**验证**　2026-12-17 14:14 完整构建 exit 0；exe SHA-256 `b7db6baca1d3a8b07c9e907cf8476a510b1fc62a7ba9c7f6d1977e7b01a922a7`；zip SHA-256 `96333dff1c0866608c61171370fde657f6f0bae13b4cca9d5b90372a78668222`（0.6.7，protocol 127）；17 模式全 PASS；已覆盖本机 Co-op（保留 play/local）。
**未测**　该崩溃路径为单机日志 + 代码推断，未在双端重现（需 host 做“地图箭头传送到 stale 队友 + 队友同时放置遥控炸弹”）；朋友端需更新到包含 3721213 的同一构建；真正的房门状态同步仍未实现（仅禁用动画假同步避免堵门/困人）。

## 11 房门原生 AI 尝试：未成功，已默认关闭（DOORAI，2026-12-17）

**证据（actor data + 真机测试）**　`TwnObj_Village_SheikerDoor_A_01.sbactorpack` 的 `Actor/AIProgram/SlideDoor.baiprog` 为 Root(`BasicStatusRoot`) → `DoorRoot`（子节点 `Close`/`Open`/`Wait`；SInst：`Open_L_AS`/`Open_R_AS`=`Slide`，`Close_L_AS`/`Close_R_AS`=`Close_Slide`，`CloseWaitFrame`=135）。真机扫描 `actor+0x558` 找到 DoorRoot AI 对象（`LD64(obj+8)==actor`，`+0x50/+0x60/+0x70/+0x80` 四个 AS 字符串；`+0xe8` 为 135.0f；另一个 Action 对象在 `+0x88..` 存字符串副本，不能当 AI 调用）。对 DoorRoot AI 调用 `A_AI_CHANGE_CHILD(ai, "Open", NULL)` 后，`A_AI_IS_CHILD` 立刻显示 `Open 0→1`、`Wait 1→0`；**但 0.1 秒内采样即回到 `Wait=1, Open=0`**（+0.1/0.3/0.6/1/2/4 秒全部 Wait），给 `A_AI_CHANGE_CHILD` 传零参数缓冲区结果相同；没有证据显示门动画或碰撞真正打开（`as_name_slot` 在门上还会崩溃，不能用）。因此之前“真机 OPENED”的结论不成立，已撤回。
**结论/当前状态**　`SAVAGEWIND_COOP_DOORAI` 探针**默认关闭**（仅 `=1` 时才调用 `A_AI_CHANGE_CHILD` 实验，且日志写“child switched (experimental)”不再声称打开）；`SAVAGEWIND_COOP_DOORS` 旧动画假同步仍默认关闭。默认行为=各端门各自本地开/关（不假装同步），避免卡死/被困。真正的门状态同步尚未解决：需要找回游戏自身开门时触发的信号/参数/碰撞对象（例如 `DoorOpenAndClose` 动作需要的 action params、玩家动作通知，或门碰撞障碍的关闭接口），单靠改 AI child 不够。下一步应在本地玩家实际开门时抓取 AI 对象/内存差异，再实现原生触发。
**构建**　更正后的构建（默认无门同步、含 CUCCOVIEW/MAPTPBOMB/NPCMULTI）exe SHA-256 `7c7f579dd48b408fff63e5ec859e876744ed89e49f3b7cce9e1b126717e43189`，zip SHA-256 `0789d8bee13c13780ad3bdb7fc709a5ddb838f8542dd48d3694160924e9a2a4f`；`tests/test_coop_net.c` 17 模式 PASS。

## 12 真实开门探针与滑动门碰撞同步（DOORSLIDE，2026-12-17）

**证据（用户真实开门）**　18:28:03、18:32:30、18:33:00、18:33:09、18:36:02 本地 `savagewind.log` 探针记录：Link 播 `DoorSlideOpenR` 时 DoorRoot AI `Wait→Open`；约 1 秒后回 `Wait`（原生 `Open` 也是短暂状态，不能据此判失败）；关门 `Wait→Close→Wait`。AI 字段：`+0x18/+0x20` 子状态位，`+0xb0/+0xc8/+0xd0` 每次 Open 新指针，`+0xe8` 在 Wait 为 `0x4307000043070000`（两个 `135.0f` = `CloseWaitFrame`），`+0xf0=-1.0f`。Actor data 的 `AttClient Door_Open`（Action Open，Angle/AreaBox）证实由玩家动作触发。
**对照实验**　`A_AI_CHANGE_CHILD(DoorRoot, "Open", NULL)`（含零参数缓冲）只产生 `Wait→Open→Wait` 与 `+0x18/+0x20` 改变；`+0xb0/+0xc8/+0xd0/+0xe8/+0xf0` 未出现，actor 矩阵/刚体位置不变（`1845.13,223.27,956.47`）。结论：裸切 AI child 不等于原生开门，`SAVAGEWIND_COOP_DOORAI` 保持默认关闭；见 `docs/coop-door-reverse-engineering.md`。
**实现（DOORSLIDE）**　`runtime/coop/doors.inc` 对远端 avatar 的 `Door*` AS 找 3m 内门；仅同步滑动门（`Slide` AS / `Sheiker` 名）：`play_anim("Slide")` + 通过 `actor+0x190` → body `+0x78` → wrapper `+0x18` 取刚体，沿局部 X 轴归一化后平移 1.5m（`A_RB_MOVE_KEYFRAMED`），3.5s 后恢复刚体矩阵并播 `Close_Slide`。推/拉/双开门暂不做（避免再次仅动画假同步）；`SAVAGEWIND_COOP_DOORS=0` 可整体关闭，默认开启滑动门同步。
**验证**　单机自动测试（`SAVAGEWIND_COOP_DOORAI_TEST=1`）走完整 `doors_open`/`doors_frame`：刚体位置 `(1845.13,223.27,956.47)` → `(1846.52,223.27,955.96)`（≈1.5m），关闭后逐步恢复原值；actor 矩阵不变（网格动画驱动，碰撞由刚体移动）。最终构建 exe SHA-256 `11fa606ea49b03e1cb0d1e87...`、zip SHA-256 `45bcf7c083ecc1f90953074d...`，17 模式测试 PASS，已安装本机；探针生产默认关闭。
**未测边界**　尚无双人实机走门验证；镜外推/推拉门/双开门未实现；真实 AttClient/Action 触发链仍需继续逆向（当前为看+碰撞体移动实现）。工作记录已提交：`docs/coop-door-reverse-engineering.md`、本文件、`FIXES-PROGRESS.md`、`WORK-SUMMARY.md`。

## 13 DOORSLIDE 实机回归：本地门无法打开，回滚为默认关闭（2026-12-17 19:55）

**现象/证据**　用户用 11fa606e（DOORSLIDE 默认 ON）联机，作为 guest 在卡卡利科村多次出现 `doors: the other player plays DoorSlideOpenL/R ... (Slide + body shift ±1.50 m, 0.9 m away)` 后 `closed again (Close_Slide, body restored)`（savagewind.log 1981/2003、2973/3011、3201/3237、3402/3414、3570/3593）。随后用户进入盔甲店（`Npc_Kakariko012 / SheikahSuitsDemo`）站在门内，截图显示门关闭且无交互提示，无法打开门。日志无 FATAL、无 host lost。
**分析/风险**　手动 `play_anim(door,"Slide")` + `Close_Slide` 虽移动了刚体，但门 actor 的动画/交互状态不是由 DoorRoot AI 的 `Open` 动作启动，可能使门保持“假开/假关”交互状态，导致本地玩家无法触发 AttClient Open；之前的纯动画假同步已有同类风险，刚体平移没有消除交互状态问题。不能把它作为默认开启的修复。
**决定**　`SAVAGEWIND_COOP_DOORS` 改为必须显式 `=1` 才启用（默认关闭 DOORSLIDE 与旧动画路径），`DOORAI` 仍默认关闭；默认行为恢复为各端本地门，不再干涉本地玩家开门。回滚构建 exe SHA-256 `96db668bdf5c707226c18d11de858a3cc7758ca09b835fcbd8708940387d9cb5`（0.6.7/127）；已热替换到本机游戏目录（运行中的旧进程需退出重开，门状态随重载/重开恢复）。
**后续**　若再做门同步，必须从 DoorRoot AI 真正的 `Open` 动作启动（带参数/交互状态）或同步门 AI 状态，而不是只 `play_anim`+移刚体；未找到前不再默认启用门同步。

## 14 任务咕咕鸡被队友视角立即消失（CUCCOVIEW 2，2026-12-17 20:22）

**现象**　用户报告：在卡卡利科把抓起来的咕咕鸡丢进鸡圈后它消失（这是原版 Flown the Coop 任务行为：进圈即记入 Kaka_Kokko 并移除 actor）；但队友视角里咕咕鸡“一丢出去就消失”，且队友自己的任务鸟也会被一人的归还行为带走。
**原因**　CUCCOVIEW 把 `Kokko` 重新加进 `animal_name()`，导致地图放置的任务鸟（Animal_Kokko_*，有 HashId）也与队友共享，成为同一群被同步的敌人；一方把鸟丢进鸡圈后游戏删除其 actor，同步逻辑就把另一方的副本也删掉；反击 Demo013_0 的运行时鸡群本来也是 Kokko，二者未区分。
**修改（CUCCOVIEW 2）**　`animal_name()` 再次移除 `Kokko`：地图放置的任务咕咕鸡各端本地独立（各自抓/丢鸡圈/计数互不影响）。仅在运行时生成路径（`spawned_seen` 与 `enemies_frame` 的 spawned 接收）额外放行 `Animal_Kokko_*`，使 Demo013_0 反击生成的鸡群仍共享可见；Demo013_0 过场继续 `local_reaction` 本机，不恢复阻塞等待。
**边界/验证**　构建退出 0，exe SHA-256 `f9c59a896423a0c97ad344ed47395d2e1d10d06d47ea21e432a6eddc6f58a730`，已热替换本机游戏目录（运行中的旧进程需退出重开）；未做双端实机复测。关联文件：`runtime/coop/enemies.inc`、`runtime/coop/enemies_frame.inc`。

## 15 长距离 tp 到寒冷区域后反复死亡（DEATHLOOP，2026-12-17 20:34）

**现场**　用户从卡卡利科用地图传送（tpbuddy 长距离旅行链：MainField/D-6 / StartPos_CDungeon065→玩家2，随后 438m 远跳）到达雪地玩家2附近（-1018 249 1834，游戏时间约 01:35）；日志显示 avatar 连续 hurt flash、玩家2 倒地/起身，且无 `revive:` 行（downed 模式为 off）；用户反馈反复死亡，和之前一次相同。
**原因判断（高置信）**　长距离传送落到寒冷/敌营区域，角色无防寒装备持续掉血死亡；默认 `host's respawn after Game Over: 0 (partner)` 让每次死亡后 `revive_frame` 把玩家送回仍在危险区域的伙伴身边，再次死亡形成循环（旧 Contact 记录中“传送后死亡循环”的同一类危险场景；本次不是 tpbuddy 反复传送——日志只有一条 tpbuddy done）。
**修改**　`avatar.inc::revive_died` 记录 90 秒内连续死亡次数；`gate.inc::revive_frame` 在默认 partner 重生模式下若 90 秒内第二次死亡，不再把玩家送回伙伴位置，留在存档点并重置 streak。日志 `[coop] revive: died again within 90 s, staying at the save point to break the death loop`。构建 exe SHA-256 `aa9dc2828ddff56b508fef41e69bbe22463ae882945477bba3337f6a71081326` 已热替换本机游戏目录（运行中旧进程需重启）；协议 127。**未双端实测**。
**规避**　主机可在 Options > Co-op 选择 respawn 模式为 last save；或去雪地前穿防寒服/带火把，避免传送后循环。

## 16 卡卡利科战斗教学神殿机器人不攻击/卡关（TUTORIALOWN，2026-12-17 20:55）

**现象**　4 人联机（本机 player 3 guest）进入卡卡利科战斗教学神殿：截图显示“横跳”教学弹窗，`Enemy_Guardian_Mini_Practice` 站立不攻击，教学无法推进。日志：`TutorialDungeon / SideStepWarning_Npc_TutorialDungeon_StepStart`（仅触发方本机事件）与 `enemy Enemy_Guardian_Mini_Practice 373343272` 被当作共享敌人（多次 `plays the host's Wait/Turn`、`looks at ... avatar`，AI off 跟随），机器人 AI 被共享归属冻结。
**原因**　教学机器人由触发者本机的 `TutorialDungeon` 事件流驱动（`story_shared` 不共享 TutorialDungeon），但 `Enemy_Guardian_Mini_Practice` 进入通用敌人共享表，远端玩家/主机拥有其 AI；触发方本机副本只是 follower（AI off），攻击动作永远不会发生，教学卡死。`Demo026_0`（Test of Strength Guardian 登场）仍是各端本机（STORYOWN2），不冲突。
**修改**　`enemy_name()` 排除 `Enemy_Guardian_Mini_Practice`（地图放置/运行期均不共享）；`spawned_seen()` 与 `enemies_frame` spawned 接收路径跳过该名称：每个玩家保留自己的教学机器人，各自触发 TutorialDungeon 时本地 AI 正常攻击。正常 Test of Strength 的 Guardian（非 _Practice）仍共享。
**验证/边界**　构建 exit 0，exe SHA-256 `fa79bf9c63bf69110e89669e4ac5f3236b747a3c3b0e5a818707e362a668cc39`，已热替换本机（旧进程需重启），协议 127；未做多人实机复测，需重启后进入教学神殿确认机器人攻击、弹窗可推进。

## 17 远处队友到来后大怪复活/掉落缺失（BIGKILL，2026-12-17 21:25）

**现象**　队友们先合力杀死大怪 `Enemy_Giant_Middle 1602515170`（日志 32577 击杀，32580 布娃娃，32705 gone），一名在 1302m 外的队友随后用 tpbuddy 传送过来；他看不到击杀掉落物，并且要重新打大怪，其他玩家看他跟空气打架。
**证据**　日志无 `died here: its flag ... goes to the partners` 行：`enemy_death_share()` 在 `gdt_get_bool(w.flag) < 0` 处提前返回（该大怪在此存档里没有名为 `MainField_Enemy_Giant_Middle_1602515170` 的 gamedata revival flag），因此死亡从未作为 EV_WORLD/SESSIONKILLS 发出；晚到玩家本地仍保留自己的大怪，没人告诉它已死。掉落物同步本身只在击杀时给近处/已登记对象，远处/后到队友没有收到掉落事件。
**修改**　`enemies_frame.inc::enemy_death_share` 不再因旗标缺失而放弃广播（仍调用 `sk_record` 且发 EV_WORLD）；`gate.inc` 的 `MainField_Enemy_*` 处理在 `gdt_get_bool(w.flag) < 0` 时按 hash 查找本地敌人并 `fardead_add`，`enemies_frame` 的 fardead/sk_dead 击杀条件接受 `fdval < 0`（没有 game flag 时用 SESSIONKILLS 的 hash 记忆）。有正常 revival flag 的敌人行为不变。构建 exe SHA-256 `e98ef50982219b7b618242e7c7f5bf9dbbd6e6d089b7f2b4e8ff791810f655a8`，已热替换本机（旧进程需重启）。
**未覆盖/边界**　击杀掉落物对晚到/远距玩家仍未补发（掉落物只在击杀方创建并发送给附近对象；需要单独处理 late-join 掉落对账）；未做多人实机复测；需重启新 exe 并让双方用同一构建后复测“远处队友到来是否仍见大怪/KILL 是否按 hash 生效”。

## 18 矿石可见但全部打不掉（MINERALFIX，2026-12-17 21:40）

**现象**　用户截图：一片未挖过的发光矿石（Obj_Mineral_C_01）所有玩家都看得到，但无人能挖/打不动。
**原因**　objects.inc 的 FARBREAK 监测在 breakable 的 life 地址读不到（brk_life_addr=0，部分矿石）时，unhurt 条件要求 life_at 非零，于是对象因卸载/重载消失就被当作被破坏广播（farbreak: ... gone, partner not near）；接收端 brk_apply 写入 life 0，随后清理失败/重载回来的副本保留 life 0，模型可见但伤害无效（日志可见多组 Obj_Mineral_A/C life 0 与 still here...removed）。
**修改**　farbrk_frame 的 unhurt 把 !w->life_at 也算作未受伤（只有紧贴本机 Link 的消失 by_us 或 game gone 旗标才算破坏），无 life 地址的矿石卸载/重载不再误发 break。构建 exit 0；exe SHA-256 9765a9c01d1ad1fa6fd5314d4dd4a894c725e1b03cf5580df95a499fd6a3a79f，已热替换本机（旧进程需重启）。
**边界**　未多人实机复测；已 life 0 的旧矿石副本需重载/重开恢复。

## 19 磁力铁箱与 Stasis 高速物体同步（MAGNECHEST / STASISLAUNCH，2026-12-17 22:14）

**现象** 磁力控制铁箱（TBox_Field_Iron）不同步；Stasis 冻结物体飞出后队友视角直接消失。
**原因** 日志 TBox_Field_Iron 971003604 反复 drifts in the other game: our copy held at their pose (RIVERFLOAT)：RIVERFLOAT 把慢速（<1.5 m/s）的铁箱当漂流物，用 rb_fix 固定我方副本并跟随对方姿态，破坏磁力跟随。Stasis 释放瞬间速度超过 OBJ_VEL_MAX=25，objects_frame 把速度清零且 moved_ns 不再刷新，该物体失去优先发包资格/位置更新，远端副本过期后消失。
**修改** RIVERFLOAT 明确排除所有 TBox_*（铁箱走普通物理对象跟随）；OBJ_VEL_MAX 25→120 m/s（覆盖 Stasis 发射速度），并在清零前保存 raw_speed 用于更新 moved_ns 优先级。构建 exit 0，exe SHA-256 5c5332bca8798eb2714cfb24d61e30b357c9d0989bc3512472e3d30b1b627914，已热替换本机（旧进程需重启）。**未实测**；箱子卢比掉落同步未修改（仍需日志：FOUNDRUPEES 钱包/drops 行）。

## 20 BIGKILL 复查修正（2026-12-17 22:26）

复查 §17 发现两处问题并修正：① enemy_death_share 在复活旗标缺失时也会对 e->spawned 的运行时敌人广播 EV_WORLD（它们本由 SPAWNED 同步移除），已加 `if (e->spawned) return;` 限制只对地图放置敌人；② 接收端 gate.inc 的 wfv<0 分支原来放在“本地敌人已激活则交给敌人同步”的检查之后，晚到玩家大怪已经激活时会提前 return 不杀；已把 wfv<0 的按 hash fardead_add 提前到最前。重新构建并热替换：exe SHA-256 a99a239f555fa776deda1b5fde522513f34a64218a77a8e871d022d9c3265e22（旧进程需重启）。其余近期改动复核：MAGNECHEST 仅排除 TBox_* 的 RIVERFLOAT，走正常 owner 跟随；STASISLAUNCH 将 OBJ_VEL_MAX 提到 120 并在清零前用 raw_speed 更新 moved_ns；MINERALFIX 将无 life 地址矿石的 vanish 视为未受伤；TUTORIALOWN 过滤 Enemy_Guardian_Mini_Practice；CUCCOVIEW2 地图 Kokko 本地、仅运行期 Kokko 共享。

## 21 Lynel 战斗归属抖动与武器交接（LYNELSTABLE，2026-12-17 23:10）

**现象/日志** 当前对局（22:59 启动）Lynel 日志显示：`hit by other player: life 1009 -> 1008 (their damage 992) (the hit was ignored)`、`attached: life 1/2000` 等血量基准错乱；owner 反复 `this side runs it now (AI on)` ↔ `follows the other side (AI off)`；`ewloose ... its weapon no longer carried (we run it now)` 后 22:56 会话曾 `access violation write at 0`（swgame+c276336）崩溃。表现为原地跑步、武器/攻击错乱、偶发 host 崩溃。
**修改** ① 宿主端 `enemy_owner` 增加 2 秒回撤宽限：已交给 guest 的敌人若只是瞬时缺包/状态不完整（bad_guest），先保持 guest 为 runner 最多 2 秒，持续失败才收回（大幅减少 owner 抖动）；② `enemyweapon_frame` 在 `!e->following || e->mine` 时清理 follower 的 `lo_hold/lo_new/lo_ground` 指针，避免 owner 交接瞬间对已删除/过期武器 actor 做 `ew_delete/ew_equip/ew_place`。构建 exit 0，17 个 `tests/test_coop_net.c` 模式全 PASS；exe SHA-256 6053381fec6636e1a0d4b9eefcdecedd7867c0494d17b9627186d7cbb44c284c，zip SHA-256 344b31a32585fa3cd75aa0c150337c5b4dc307db20c9abc41e8f6654d1f2daef，已热替换本机（旧进程需重启）。
**未测边界** Lynel 血量基准错乱/实际命中未单独修复（还需 owner 稳定后再观察）；22:56 崩溃路径尚无本地复现；多人实机待用户测试；若仍崩可临时 `SAVAGEWIND_COOP_WEAPONSYNC=0`。
## 22 Linkle/Zelda 模组 look 穿卓拉服崩溃（LOOKCRASH，2026-12-17 23:28）

**现象/日志** 22:42/22:48/22:56 多次崩溃：日志仍有 `[mods] Linkle`、`co-op look: Linkle`；给模组 look 的额外 avatar 装配卓拉套时出现 `spawn Dm_CoopM_Armor_002_Head` → `Dm_CoopM_Armor_006_Upper`（或 Armor_002_Upper）→ `avatar body hidden under ...` → `access violation: write at 0`，栈 swgame.dll+c276336；读档时也出现 0xC0000409 快速失败。用户复现：林可儿穿卓拉服换装就崩。
**修改** `avatar.inc::armor_frame` 对 `avatar.look > 0`（Linkle/Zelda 等模组 look）默认跳过全部装甲/head puppet（只保留模组本体的 body 模型），除非 `SAVAGEWIND_COOP_LOOKARMOR=1` 显式开启；避免触发 swgame 模组 look 装甲 puppet 装配崩溃。原版 Link（look=0）不受影响。
**验证/边界** 构建 exit 0；17 个 test_coop_net 模式全 PASS；新 exe SHA-256 22cdb1407210f9473ae48b90b72cd66f556ebfb3b519c839954c6b3b11e4f20a，已热替换本机（旧进程需重启）。未实机验证模组 look 换装；模组 look 的装甲外观在远端将不显示（安全优先）。
## 23 LOOKCRASH 改为保留模组装甲外观（LOOKCRASH2，2026-12-18 00:00，未经实机验证）

上一版 §22 直接跳过模组 look 的全部装甲 puppet，用户反对“放弃 Linkle”。改为保留 Dm_CoopM 装甲 Head/Upper/Lower puppet，只跳过非头部装甲的 `hair_tex_bind` 纹理重绑定（假设 Zora Upper/Lower 崩溃发生在加载 body 的 Modl/Tex 文件时）。构建 exit 0，17 模式 PASS，exe SHA-256 a46b9d8162526a33891bc4981e664d2a58e130711ca3039bf9e398902013cfdc，已热替换游戏目录。**注意：这是基于日志的假设修复，尚未本地复现/双端验证；若仍崩请回退 §22 方案或禁用 Linkle 外观。**
## 24 合并上游 v0.6.8（2a406ab，2026-12-18 00:19）

合并 upstream/main v0.6.8（macOS 实验版 #132、Guardian/Stal 交接修复 #133，protocol 127；新增 tests/test_coop_guardian.c）。冲突处理：beams.inc 保留本地 `beam_replica_frame(c, now)` 调用并保留上游 `beam_copies_quiet` 新实现；enemies.inc 保留本地 `enemy_pick_guest(..., bool locked)` + owner_confirm 投票与 firing/committed 锁定，丢弃上游重复的 guardlock_active 定义（本地已有 firing/committed GuardLock 逻辑）；campmates 条件取本地。`tests/test_coop_guardian.c` 补 include beam_watch.inc 后仍因本地 beams.inc 依赖 strikes/Enemy 新字段而无法独立编译，未通过该上游单测；本地 17 模式网络测试全 PASS。构建 exit 0：Co-op/VERSION 0.6.8，exe SHA-256 893bc2b72ac840f17c985d62ef4c23ec18edde6e8986fdd099dc9429557e71a3，manifest version 0.6.8/protocol 127。已升级本机磁盘 Co-op（保留 play/local；启动器当时被运行中进程锁定，跳过）；运行中旧进程需退出重启后生效。提交 7833860。
## 25 重进玩家会话击杀状态同步（KILLS-REJOIN，2026-12-18 00:23）

用户反馈：一名玩家击杀怪物后，另一名玩家回去仍看到该怪，而击杀者看不到。原因：SESSIONKILLS 原本只在玩家位图出现新 id 时重发；同 id 的玩家死亡读档、重连或离开后返回，位图不变，收不到击杀列表；且其它玩家重进世界时没有重新请求。修改 gate.inc::sk_frame：跟踪每个其它玩家的 COOP_FLAG_IN_WORLD（通过 coop_net_view(pid)/coop_net_get_remote），当有人从不在世界→在世界时重发 sk_list；并加 15 秒周期兜底重发（仅在有其他玩家在世界且有击杀记录时），接收端幂等（已有旗标直接返回/sk_record 去重）。同时合并上游 v0.6.8 后保留本地 owner 投票与 GuardLock。构建 exit 0，exe SHA-256 65dcb5039dd746689ebe11327d8bc2f36611069054e90a819456ae181387bda6，已热替换游戏目录；17 模式网络测试 ALL_OK。**未实机验证**；上游 guardian 单测仍因本地依赖未适配未能编译。
## 26 Guardian 单测与本地 beam recovery 语义差异（2026-12-18 00:28）

为适配上游 tests/test_coop_guardian.c 补了临时桩（beam_watch.inc、Enemy 新字段、local_paused/reload_guard/strike_live/world_ev_origin/coop_net_is_host）。测试可编译，但在断言 `!beam_guardian_aiming(1001u)`（发射后立即释放 pre-shot 锁定）处失败：本地 branch 的光束 recovery 窗口（`beam_recovery(beam_launch_ns/end_ns)`）按设计在发射后仍保持瞄准锁定；上游 v0.6.8 单测期望发射后释放。这是本地上游合并的行为差异，不是已验证的崩溃修复；暂不修改本地锁定语义，测试文件恢复上游原样并记录。
## 27 箱子卢比不同步：代码路径复核（2026-12-18 00:30，尚未修改）

复核 FOUNDRUPEES：`gate.inc` 只在 `acq.open == true`（由 chest/quest 的世界旗标采集窗口打开）时把 `wallet - from` 累加到 `acq.rupees` 并经 `coop_grant_wallet` 作为 `CurrentRupee` 项共享；无 acq 时钱包增益只写入 2 秒 `rupee_buf`，过期丢弃。`drops.inc` 的掉落跟踪由 pouch 数量 diff 触发，卢比直接进钱包不进 pouch，因此**被破坏箱子/怪物掉出的独立卢比拾取**不在共享路径内；铁箱被磁力破坏通常没有 chest 旗标/acq。未验证这块日志对应的具体箱子类型；修复需要为“世界内独立卢比 gain”增加不会与商店/出售混淆的 grant（例如带独立合成事件或 Item_Rupee actor 跟踪），在缺少日志验证前不改代码，以免重复发放。
## 28 共同崩溃点 swgame.dll+c276336 的反汇编核查（2026-12-18 00:34）

用 capstone 反汇编 RVA 0xc276336（文件偏移 0xc275736）附近：`mov rax,[rcx]; lea rdx,[rsi+0x89a52c]; mov [rax],rdx`，即把 `[rcx]` 当作指针写入一个 vtable/函数表指针；崩溃时 `[rcx]==0`（write at 0）。同一偏移既出现在 Linkle 卓拉服（Dm_CoopM_Armor_002_Head/Upper）崩溃，也出现在 Lynel ewloose/owner 切回本机后的崩溃（最后日志 `its weapon no longer carried (we run it now)`），说明两者都触发同一个游戏对象内部的空指针/未初始化指针写入，不能仅凭日志顺序归因到某一模型/武器调用。下一步需要捕获崩溃时 host 寄存器（rcx 来源）或按调用栈把该游戏函数映射到 guest 符号/增加参数校验；在未确认前不继续凭直觉改 LOOKCRASH/LYNELSTABLE。
## 29 官方 v0.6.8 更新方法论学习（2026-12-18 00:34）

官方 v0.6.8（#133 Guardian/Stal hand-over fix）值得借鉴的做法：
1. **一个锁贯穿所有交接分支**：新增 `stal_lock`（Guardian 瞄准/Stal 解体）后，在 distance vote（enemy_pick_guest 的 `!locked`）、NOTICE、AGGRO、ALERTSWAP、FIGHTSWAP、LOSTFIGHT、LOOKOUT、CAMPMATES 的每个会改 owner 的分支上统一加 `!stal_lock`，避免某条路径绕过锁造成战斗中换手；本地合并后已核对这些 `!stal_lock` 均存在。
2. **辅助逻辑抽成可测纯函数**：`guardlock_active()` 只读 `beam_guardian_aiming(hash)` 与名字/env；新增 `tests/test_coop_guardian.c` 用合成 actor/内存桩直接 #include `beams.inc` 验证“激光中锁定 → AIM_END 后短暂保留 → 发射释放 / 取消超时释放 / 塔炮清理”。这比只看日志/实机快照更可证伪；我们本地因 beam recovery 语义差异尚未让该测试通过（§26），但测试结构值得采用。
3. **改动单一、文档明确验证边界**：CHANGELOG 把修复、issue 号、作者、协议兼容性（同 protocol 127 可连接但双方应更新）和“未在真机测试”分开写；配置都有 `SAVAGEWIND_COOP_*=0` 关闭开关。
4. **不扩大改动面**：修 Guardian/Stal 时顺手修正了跟随副本的 beam 生命周期（copysrc），但未改消息布局/协议；macOS 作为独立实验目标加 CI 与单独文档，不混入主路径假设。
后续本地修复应尽量按此模式：先用最小纯函数/合成测试复现，再在唯一锁/条件处改动，并明确回滚开关与未测项。
## 30 独立卢比拾取共享（RUPEE_SHARE，2026-12-18 00:40）

针对“箱子掉落的卢比不同步”：新增 `COOP_EV_RUPEE_SHARE 58`（`CoopRupeeShare{count,pad}`，未知类型旧版忽略；protocol 127 不变）。发送端 `gate.inc::world_frame` 在 `!acq.open`、非场景/非暂停/非 spawn_hold 且未开启 Share rupees 时，累计钱包增量（破箱/敌人掉落/地上卢比）到 `stand_pending`，等待 2 秒确认没有 chest/quest 的 acq 旗标认领后，经 `coop_net_send_event` 发送（host 广播给所有 guest，或 guest→host relay）；acq 打开即清零防止与 FOUNDRUPEES 重复，队列满/无对端时最多保留 10 秒。接收端在事件分发中校验 count 1..9999、foundrupees_on 且 !shared_rupees_on，通过 `sinv_rupee_now/set` 加钱包并同步 `rupee_prev/rupee_buf_base`。构建 exit 0，17 模式 ALL_OK，exe SHA-256 36f0d990a114733f21002d5fba1576136649cb3ac9d9723f610969c08e05749e，已热替换游戏目录。**未实机验证**；若售卖/任务在特殊菜单外发钱仍可能被视作独立卢比共享，需按实测日志调整阈值。
## 31 RUPEE_SHARE 重复累计修复（2026-12-18 00:44）

自查发现 RUPEE_SHARE 初版在 `scene_recent` 为真且无 acq 时，`rupee_prev` 按设计保持旧值，几帧内 `wallet - rupee_prev` 相同却被逐帧累加到 `stand_pending`（可能重复/放大卢比）。已把 `event_end_ns/scene_recent` 计算移到钱包块之前，并在独立卢比累计条件加入 `!scene_recent`；2 秒后无 acq 才发送，接收端逻辑不变。构建 exit 0，17 模式 ALL_OK，exe SHA-256 3d66e2d8d70b19b2c0a65ca56b916416e0933bdfdd590553d511de0130bece06，已热替换；未实机验证。
## 32 用户澄清：破箱卢比应在“箱子破坏 + 掉落物”层同步（2026-12-18 00:48）

用户澄清：箱子是被打爆后卢比掉落在地上再自己捡起，本质是箱子破坏与掉落物同步，而不是直接给对方钱包加钱。因此 RUPEE_SHARE（钱包独立增益）改为默认关闭的 opt-in（需 `SAVAGEWIND_COOP_RUPEE_SHARE=1` 才启用），不再默认生效；正确方向是把 `TBox_*`（铁箱/木箱）破坏纳入现有 `loot_break`/`loot_watch`/`drop_new`（`loot_want` 已包含 Rupee、`crate_item` 已含 Obj_Rupee/Item_，但 `wood_crate`/`crate_source` 仅覆盖 Kibako*，TBox 未进入；同时要处理接收端箱子 life 0 自身掉落的去重/幽灵逻辑与卢比拾取检测用钱包而非 pouch）。当前先禁用捷径，下一步按该路径实现并测试。构建 exit 0，17 模式 ALL_OK，exe SHA-256 0086935e46d5bec80da40d8c938098118d0c78c1395594d089d292de3a0ae324，已热替换。
## 33 箱子破坏掉落物同步（TBOXDROP，2026-12-18 00:54，未实机验证）

按用户澄清（破箱→卢比掉地上→拾取，本质是箱子破坏+掉落物同步）：
- `objects.inc::obj_breakable` 纳入 `TBox_*`，使被破坏铁箱/宝箱走本地消失→`brk_vanished`→`EV_OBJ_GONE` 的破坏广播；
- `crate_sync.inc` 新增 `tbox_crate`/`crate_watched`，`crate_source` 对 TBox 在 breaker(share=true) 与 receiver(dedupe watch) 均启用，保持木箱原有逻辑不变；`enemyloot.inc` 过滤改用 `crate_watched`，使 TBox 破坏后新生成的 `Item_/Obj_Rupee` 等掉落进入 `loot_watch`→`drop_new`→`COOP_EV_DROP` 管线；
- `drops.inc` 新增 `Drop.wallet_base`，对名称含 Rupee 的掉落改用钱包差额（sinv_rupee_now）判定拾取，而非 pouch 数量（卢比不进 pouch）；接收端继续由 drops 同步生灭。
构建 exit 0，17 模式 ALL_OK，exe SHA-256 aa0e652387600a0bd9be7d232803bd6be8d45067802b2b196ed02873460b32fa，已热替换游戏目录。**未实机验证**；TBox 打开（非破坏）是否会被 obj_breakable 误判、以及双端同时破坏/两人抢拾卢比的 race 仍需日志确认；RUPEE_SHARE 钱包捷径仍默认关闭 opt-in。

## 34 与既有 Guardian 锁定修复的关联与知识迁移（2026-12-18 00:54）

本地早先已实现 Guardian 瞄准锁：`enemy_owner` 计算 `firing = beam_firing(as) || beam_guardian_aiming(hash)` 与 `committed = strike_live(...)`，`enemy_pick_guest(..., locked)` 作为距离投票约束，并把 `stal_lock` 扩展到 NOTICE/AGGRO/ALERTSWAP/FIGHTSWAP/LOSTFIGHT/LOOKOUT/CAMPMATES；官方 v0.6.8 #133 是同一问题的独立修复：抽出 `guardlock_active()`，把 `!stal_lock` 补到所有交接分支，并新增合成单测 `tests/test_coop_guardian.c` 和 Stal 解体/塔炮清理。两者经验：**owner 必须在同一帧、同一权威函数中计算一次“锁定”状态（瞄准/攻击窗口/解体/激光恢复/Stal 组装），所有分支（距离投票、被谁打、注意到、营火群体、客机健康）只读这个锁；不要在单个规则里各自判断**。迁移方向：
1. `objects.inc` 的 owner 认领（carry/magnesis/stasis/hold/free/post-release）也应统一成 `obj_locked(o,now)` 并在 move/release/recon 所有 claim 路径只检查一次，避免 RIVERFLOAT/MAGNECHEST 这类特殊名过滤反复打补丁；
2. `drops.inc` 拾取冲突（pouch/wallet diff、race、give-back）应统一成“拾取锁定/事务”，不要按名字或 3 秒环形表分别判定（卢比钱包检测就是一例）；
3. `enemyrag`/`enemyweapon` 交接时把 `lo_hold/lo_new/lo_ground/rag_slots` 作为原子状态在 owner 切换时统一清理/交接，并配纯函数单测（如 `owner_vote`）；
4. 任何 session 状态（KILLS-REJOIN、RECON、TBox 掉落）都用“权威日志+对端重放/去重”模式，而非每个现象各加一个特例。
## 35 TBox 掉落筛选纯函数单测（2026-12-18 00:55）

新增 `tests/test_coop_crate.c`，直接包含 `runtime/coop/crate_sync.inc` 验证：木箱 `Kibako_*` 保持仅在 breaker（share=true）开 loot watch；`TBox_*` 在 breaker 与 receiver（share=false 去重）都开启；`fast=false` 关闭；`Obj_Rupee_*`/`Item_Rupee`/`Weapon_*` 能通过 `crate_item` 过滤。运行 `build/test_coop_crate.exe` 通过（exit 0）。这是按官方 v0.6.8 的纯函数/合成测试方式为 TBOXDROP 增加的可证伪检查。
## 36 本机自测方法文档与日志汇总工具（2026-12-18 01:05）

新增 `docs/LOCAL-COOP-TEST.md`：说明官方分屏可作本机 localhost guest 联机自测（`runtime/coop_split.cpp` 给子进程 `SAVAGEWIND_COOP_PEER=127.0.0.1:port`，P2 存档在 `split-player2`；需要第二个真实控制器），以及双实例/自动测试的边界与日志检查点；新增只读工具 `tools/analyze_coop_log.py` 汇总崩溃、TBox 掉落、session kills、Lynel/ewloose、Linkle/LOOKCRASH、网络掉线日志。
## 37 子代理深挖结论与审查修复批次（2026-12-18 01:33）

子代理报告（只读）关键结论：
- **TBOXDROP 审查**：① 开箱 flag 会让 gone.inc 把 TBox 开箱当破坏并远程删除宝箱（高危）→ 已修复 `gone_name` 排除 TBox；② 0.25s 破坏 debounce 晚于卢比自动拾取 → 已在 `brk_vanished` 当帧为 TBox 提前 `loot_break`，`brk_pend_flush` 不再重复；③ TBox 打开后 `gone_flag_on` 会让 unhurt 误判 → 已在 unhurt 中排除 TBox；④ `crate_source` 的 fast(CRATEFIX) 门控把 TBox 绑到 CRATEFIX → 改为仅木箱受 fast 限制，`test_coop_crate` 断言同步更新；⑤ `dropNew`  rupee `wallet_base` 未先置 -1 → 已修；⑥ loot_own/race/钱包多源等更长尾问题记录待继续。
- **Lynel/owner 审查**：owner 抖动来自 host 当前 runner 1s 状态包超时导致 `enemy_pick_guest` 无宽限换主、handback 后无 cooldown；原地跑步有代码证据：follower 镜像留下 slot0 layer1 Move_*，接管时 `enemy_wake` 只重播 layer0 不清 layer1。本轮已加 `enemy_takeover_clean()`（接管清 Move_* layer1 + body_src/body_as）、`enemy_wake`/`enemy_wake_check`/`enemy_kick` 有效性检查，`ew_hold_frame` 顶部对非 following/mine 清 `lo_hold/lo_new/lo_ground`；更长的 owner 1s→3s 统一宽限/cooldown 待继续。
- **Lookle 崩溃**：capstone 追踪到 `swgame.dll+c276336` 对应 guest `0x70014bfea8`（把 vtable 写入 `[x0]`），由 `0x70014ae9f0` 的 `operator new(0x18)` **未判空**后调用构造导致空 this；根因更像堆耗尽/损坏而非纹理槽直接写坏；`hair_tex_bind` 已在崩溃前返回，LOOKCRASH2 仅是可能减少 dye holder 重绑/堆压力，未证实。下一步需按 env HAIRTEX=0 A/B、以及分配/堆诊断（dye holder/其他 HLE 泄漏）定位；当前保留 LOOKCRASH2 但如实标注未验证。
- **门状态**：发现原生门 AI 函式（1.9.0）：`0x700082790c(ai, owner, SafeString*)` Open、`0x7000827e38` Close，内部构造 DynOwner/DynASKey 参数表再 `A_AI_CHANGE_CHILD("Open"/"Close")`；owner 取 `0x700151ec28`，侧别由门矩阵 Z 列与玩家位置决定，SInst +0x48/+0x58（Open）和 +0x68/+0x78（Close）为 AS 键。待实现为 opt-in 原生动作并实测（需验证是否真移碰撞/关回与本地玩家交互）。
- **重进对账审查**：换房会残留 SESSIONKILLS/fardead → 已在 `progress_room_reset` 清 `sk_clear` 与 fardead；`enemies_frame` fardead_take 顺序改为 fdval 先判再消费；host/guest 发送、RECON 不记击杀、sk 上限淘汰等仍待继续。
本轮同时修正 `objects_ev` 速度校验为模长比较（与发送侧一致）、`enemy_takeover_clean` 等。构建 exit 0，17 模式与 test_coop_crate ALL_OK，exe SHA-256 88144317d2f796d539d15b876247c00da9b19fa230aaf7f21f5416a6448f59b8，已热替换；未实机验证。
## 38 owner 选主宽限统一与 handback 冷却（LYNELHOLD，2026-12-18 01:38）

按 lynelsync/rejoincheck 审查：`coop_net_enemy_candidate` 的 view 新鲜度阈值为 1s、非现任客机 heard 为 750ms，与 `ENEMY_FOLLOW_MAX_AGE=3s` 不一致，丢一个包就能让 host 的 owner 投票切主；`bad_guest` 2s 宽限收回后 `no_handoff_until` 未设置，aggro 规则 1.2s 后又能交回。修改：`coop_net.c` 在 `SAVAGEWIND_COOP_OWNERHOLD`（默认开，=0 恢复旧值）下把 view/pos 与 heard 统一为 3s；`enemies.inc` handback 成功收回时设 `no_handoff_until=now+5s`。构建 exit 0，17 模式 ALL_OK（`tests/test_coop_contact.inc` 的 candidate 新鲜度断言同步更新为 3s 语义，并在 3.1s 断言失效），exe SHA-256 c20b72a35846a103b76f5d3730e84476dc3279466f82223af586cb0d7457150b，已装本机；未实机验证。
## 39 原生门 Open 动作 opt-in 实现（DOORNATIVE，2026-12-18 01:45）

按 doorstate 逆向结果，在 `doors.inc` 新增实验路径（默认关闭，`SAVAGEWIND_COOP_DOORS_NATIVE=1` 启用）：门 AI 对象 `door_ai_find`（actor+0x558 树中 AI 页 vtable）→ `door_native_call` 构造 SafeString AS 名（Slide/In/Push_L/R/Pull_L/R，按旧门型/玩家 AS 映射）→ 调用 1.9.0 原生 Open `0x700082790c(ai, owner, SafeString*)`，owner 由 `0x700151ec28()` 获取；首指令校验 `LD32(0x700082790c)==0xa9ba7bfd && LD32(0x700151ec28)==0xf0004ba0`，失败则禁用。未实现 Close 远端同步（依赖门 AI 自身 CloseWaitFrame）；未在真机/分屏验证（需确认 0x82790c 是否真正移动碰撞、是否依赖本地玩家/owner、不同门型 AS 是否正确）。构建 exit 0，17 模式 ALL_OK，exe SHA-256 767f1a25cef6d96706cfe8642942f64fbc98fdbeebadc2174d55fd876fc191f0，已装本机。
## 40 HAIRTEX A/B 开关与 sk 发送进度修复（2026-12-18 01:57）

按 lookcrash 报告加入诊断开关 `SAVAGEWIND_COOP_HAIRTEX=0`：跳过 `armor_frame` 的 `hair_tex_bind`（含 dye holder/纹理重绑），用于 Linkle 卓拉服崩溃 A/B（默认行为不变；此前已实测崩溃由 `operator new(0x18)` 未判空导致，需验证是否与 hair_tex_bind 的 holder 分配相关）。同时修 `gate.inc::sk_frame`：周期 15s 重发不再打断正在发送的 `sk_send_i` 进度（仅当 sk_send_i<0 时触发周期重发；发完更新下一次 resend_ns），避免队列阻塞时反复只发头部。构建 exit 0，17 模式 ALL_OK，exe SHA-256 289966f6c5e5f28dcbf7ca080cbc93f0ca6f83d978a41b3b11975f38e4c7f2d3，已装本机。
## 41 loot_own 已拾取记录与 RECON 敌杀记录（2026-12-18 02:02）

- `enemyloot.inc::LootOwn` 新增 `picked`：本地掉落 actor 先消失（被自己拾取）时不再只写 “gone: kept” 却立即删除记录；保留记录直到对端共享副本到达，到达后发送 `COOP_DROP_PICKED` 并从 drops 表移除该副本，避免两端各一份。
- `gate.inc` 的 `MainField_Enemy_` 分支现在在 host 收到/处理他人/自己的世界击杀事件时调用 `recon_note_world(&w)`，让 RECON 重放也覆盖敌人击杀（此前该分支提前 return，host journal 不记）。重进对账与 SESSIONKILLS 协同，RECON 重放对已死旗标幂等。
构建 exit 0，17 模式 ALL_OK，exe SHA-256 ac5413da521a7c3f7a5de7583c03ec4cc6ce33d19aa983b0482453a4e428a3cd，已装本机；未实机验证。
## 42 卢比掉落 race 钱包分支（2026-12-18 02:07）

`drops.inc` 的 `DropRace`/`drop_give_back` 原仅支持 pouch；现新增 rupee/wbase：`drop_give_back` 对名字含 Rupee 的掉落从钱包扣 1；PICKED 双捡 race 对卢比用钱包差额结算，待归还 race 记录 wbase=当前钱包-1；`drops_race_frame` 对卢比检查钱包而非 pouch。构建 exit 0，17 模式 ALL_OK，exe SHA-256 2dcabf0237317b4ca18a0541d128104b082456b7bd563c52e8fd24526e61a763 已装本机；未实机验证。
## 43 用户最新优先级后的状态同步修复批次（2026-12-18 02:24）

用户明确：状态同步是重点（4 人物理/怪物/动物/过场防卡死/掉落破坏），门次要。已建立 `docs/USER-FEEDBACK.md` 台账，并派 4 个只读子代理（cutscene-sync/physics4p/enemyanimal4p/drop4p）深挖。本轮高置信修复：
- **STORYGUARD**：`story.inc` 内层 Demo 只有在外层 flow 本身是共享过场或 `Npc_*` 时才共享（`Water_Relic/RinelMt` 这类 quest/系统 flow 调用的内层 Demo 不再单独拉对端），`coop.c` 的 `demo_as` 不再无限绕过 spawn hold（30s 上限，超时日志 `spawn hold: over (demo cap)`），`evcalm.inc` 远端状态新鲜度 1s→3s 减少过场中 hide/show 抖动。
- **PHYS4P**：`objects.inc::obj_near_players` 对所有非 overworld 区域（含神兽内 `MainFieldDungeon/Remains*`）同区对象都共享（不再只 CDungeon*），修复神兽/室内某玩家完全收不到对象（Magnesis 不可见）；RIVERFLOAT 排除 Iron/Metal/Steel（+ TBox）避免金属被固定。
- **ENEMY4P**：`enemies.inc` owner 投票的 `worlds` 新鲜度 1s→3s；LYNELHOLD 已有 3s/handback 5s；已有 layer1 清理。
- **DROP4P**：`enemyloot.inc::loot_pair()` 由“恰好 2 人”改为任意 world player（3–4 人房敌人/破坏物掉落才共享）；`crate_item` 补 Armor_/Obj_Heart 但排除 Obj_BreakBox 等；`brk_pend` 溢出不再清空全队列、`BRK_MASS` 6→16；`drop_hold_q` 8→32；`LOOT_WATCH/OWN` 16/32→32/64；`drops.inc` Rupee race 基线修正（不再 w-1 立即误触发；PICKED race 对卢比传 wallet_base）。
构建 exit 0，17 模式 + crate 单测 ALL_OK，exe SHA-256 cf7d415432aad34bd9496dadeb3a91886f711568d73b09394c6393831baf7e2d，已装本机；未实机验证。仍待做：4 人敌包 16 条/分片槽、owner 候选窗口/报告选槽、fauna/wildlife/horse 覆盖额外 guest、drop 70m/周期重播、TBox 完整实测。
## 44 四人敌包预留槽/分片槽/远距掉落入队（2026-12-18 02:28）

- `coop_net.c::build_enemies_for`：multi-world 下 g 已加载/正在跑的本地条目 pass0 预留 4 槽（cap=COOP_ENEMY_MAX-4），使 host 新公告/新 spawn/道路旅客/NPC 有机会进入 guest 的 16 条包（此前 g 自己的条目填满后新公告永远到不了）。
- `COOP_FRAG_SLOTS` 8→32：四人有 3 个发送者时 1280B 敌包拆两片，8 槽分片重组缓冲易互相顶掉。
- `drops.inc::drops_ev`：去掉同区 >70m 直接丢弃；同区任意远距的 drop 在超过 DROP_MAKE_M 时进入 `drop_far_q`（fardrop 开），靠近时生成；非武器也适用。
构建 exit 0，17 模式 ALL_OK，exe SHA-256 5760a5500516fb8c38cc4271c78cad5caf70ff240487199f41b1906749f46808，已装本机；未实机验证。
## 45 story 开场队列满重试（STORYRETRY，2026-12-18 02:36）

`coop_net_send_story` 对可靠事件队列已满的 link 直接跳过，`story_started` 也只在当次尝试发送一次；四人/忙碌时某 guest 漏掉开场，另一端不在剧情中。新增 story_pend[4] 重试队列：首次未发出时保存 EvStory + 可选 CoopStoryReq，story_frame 中每 150ms 重试、最长 2s；接收端 story_in/story_queue/story_done 已有同 flow/entry 去重，不会重复启动；成功后记录 `retry cutscene ... (links xx)`。构建 exit 0，17 模式 ALL_OK，exe SHA-256 06eeb8de1fe92ff3c35cee6b560805eaec13ee01ec8fb32a1ff601a6f48cfdf2，已装本机；未实机验证。
## 46 story inbox 队列扩容与满时淘汰最旧（STORYBURST，2026-12-18 02:39）

`story_inbox.inc` 的 `story_queue` 从 4 扩到 8；队列满时不再拒绝新请求，而是丢弃最旧排队的请求再入队（重复项仍先被 story_same 去重），避免多人同时触发不同过场时新过场被丢。构建 exit 0，17 模式 ALL_OK，exe SHA-256 6d3e49a16fab02aaca03ac74865d48315459d053d7d36aec44216087a0eb8eea，已装本机；未实机验证。
## 47 host 对象合并公平配额（OBJ4P，2026-12-18 02:43）

`coop_net.c::build_objects_for` 原来先把 host 本地对象填满最多 16 条，再轮到其他 guest 的对象；3-4 人房若 host 共享对象多，guest 的 Magnesis 对象永远到不了另外的 guest。修改：检测到其他 world guest 有对象时给 host 本地对象预留 4 槽（local_cap=max-4），并对本地对象也按 turns[G] 轮转，避免固定的前 12 个长期占用。构建 exit 0，17 模式 ALL_OK，exe SHA-256 e5fe7649b880f9499340062f322b39032eb6a4b8071f31d0be3887597bf9eb74，已装本机；未实机验证。
## 48 story ACK 可靠队列满重试（STORYACK，2026-12-18 02:47）

`story_ack()` 用 `coop_net_send_event` 发送 EV_STORY_ACK，失败即丢；虽然当前 peer 不再阻塞等 ACK，旧版 peer 仍可能等。新增 4 槽 `story_ack_pend`：首次发送失败则保存，`story_frame` 每 150ms 重试、最长 1s，成功即清除。构建 exit 0，17 模式 ALL_OK，exe SHA-256 86bce826c39a87297e298d9c9e04c1148fe84c2ce62eff2b707d7510bf884e66，已装本机；未实机验证。
## 49 wildlife 事件接受任意 world guest（WILDLIFE4P，2026-12-18 02:53）

`wildlife.inc::wildlife_event` 原来以 `origin != coop_net_partner_id()` 过滤，host 只处理当前 partner 的 WILD_POLL/ROSTER，3-4 人房额外 guest 的昆虫同步请求被丢弃。改为 wrapper：host 接受任意 `coop_net_world_players(1.0)` 里的 origin，临时 `coop_net_view(origin)` 供 `wild_here`/`wild_scan` 读该 guest 状态，处理完恢复 `coop_net_view(-1)`；guest 仍只收 host origin=0 消息。内部 `wild` 仍是单个 roster/token 状态，`wild.peer != origin` 时重置 token，因此额外 guest 交替轮询时各自重试，不是完全并行独立状态（风险：频繁切换时 roster 可能反复失效，需实测）。构建 exit 0，17 模式 ALL_OK，exe SHA-256 a0dfca642d9cfe06725ec3f7cbb30e843067456538565ad878836baef01e0977，已装本机；未实机验证。
## 50 TBox 掉落共享单源（TBOXONE，2026-12-18 02:58）

按 tboxdrop 审查 P0-3：TBox 两端都 `share=true` 同时打爆会各发一份 GONE+DROP，产生双份卢比/掉落。改为 host 作为唯一 share 源：
- `brk_vanished` 本地发现 TBox 消失：`loot_break(..., share=coop_net_is_host())`；
- `brk_apply` 收到远端破坏导致本地 `brk_kill` 成功：TBox 传 `share=coop_net_is_host()`（host 收到 guest 破坏时由 host 共享掉落；guest 收到 host 破坏时只开 share=false 本地去重 watch，等待 host 的副本并删除本地重复）。
- 非 TBox（普通破坏物/木箱）行为不变。
构建 exit 0，17 模式 + test_coop_crate ALL_OK，exe SHA-256 9d3ecfa444e1072dbc784950374720010329480d9817370cd54545dfa9e1075e，已装本机；未实机验证。
## 51 evanim 列表容量扩容（EVANIMCAP，2026-12-18 03:07）

`EVANIM_MAX` 原为 `COOP_MAX_PLAYERS * 20`，但每个 avatar 实际要加入 avatar 1 + armor 3 + horse 4 + gear/held/glider/glidefx/pouch 等约 21+ 个 actor；满员/多额外 avatar 时会静默截断末尾 puppets，过场时冻结。改为 `COOP_MAX_PLAYERS * 24`。构建 exit 0，17 模式 + crate 单测 ALL_OK，exe SHA-256 549166c12a46f9af833e7316566f068c7f170bf3a7e51e57742411a7acd6f432，已装本机；未实机验证。
## 52 敌包预留槽按实际新条目数计算（ENEMYRESERVE2，2026-12-18 03:21）

自查 ENEMY4P：原来只要 pick/pass0 就把 cap 固定为 COOP_ENEMY_MAX-4，即使没有新条目可发也会白白少发 4 个已加载敌人，导致这些敌人的位置在 guest 端停止更新。改为先统计本地条目中 `!g_has` 的实际数量，reserve=min(fresh,4)，cap=16-reserve；无新条目时仍可发满 16 个已加载敌人。构建 exit 0，17 模式 + crate 单测 ALL_OK，exe SHA-256 c2a446d01f4ddf1b1190b36c63515ca8c7845bb3415ab3636f4c366f81953a49，已装本机；未实机验证。
## 53 回归审查高危修复（REVIEWFIX，2026-12-18 03:26）

recent-review 子代理复审 c56bbaf..e1c9e78 发现并修复：
- **drop_hold_q flush 栈越界**：队列扩到 32 但 flush 局部 `CoopDrop q[8]` + memcpy 8 条后循环读 q[8..31]（UB/丢 24 条）→ 改为与 drop_hold_q 同尺寸并限制 n。
- **远距掉落重试落入 spawn_now**：同区 d>DROP_MAKE_M 时，若 id 已在 far 队列或队列满，之前会落到 spawn_now 在 60m 外生成后立刻被游戏删除；改为已有条目更新位置直接 return，满时淘汰最旧再入队，永不落到远距 spawn_now。
- **Lynel 接管 layer1 清理未应用到主分支**：`enemy_takeover_clean()` 之前只插到 STAL fate 分支（1302 行），主接管分支（1834+）没调用；已补上。
- **STORYRETRY 成功仍每 150ms 重发**：`story_pend_frame` 在 sent!=0 时未清 active，导致重复 EV_STORY/ACK 拥塞；已改为成功即 inactive；story_reset_room 清 story_pend（ACK 队列因声明顺序暂未在 reset 清，可由 1s TTL 自愈）。
- 未改/已知限制：TBox guest 破坏且 host 未加载时，guest 的 share=false 掉落等待 6s 会 unmatched 删除；`build_objects_for` 预留 4 槽因 max=32、local≤16 实际不影响首包（guest 对象仍在第二包）；wildlife 单 roster 跨 guest 切换会令 poll.previous 失配；记录为后续。构建 exit 0，17 模式 + crate 单测 ALL_OK，exe SHA-256 0ff8b19a0f91784c5dfb2deccb9de55a1e9f4a265625519936979ab077afab32，已装本机；未实机验证。
## 54 guest 破坏 TBox 且 host 未加载时保留本地掉落（TBOXKEEP，2026-12-18 03:30）

recent-review 指出：guest 破坏 TBox 时 open 的 `loot_own` watch 是 `share=false`，若 host 根本未加载该 TBox，则 host 不会 `brk_apply`->`loot_break(true)` 生成共享副本，guest 的本地掉落在玩家 25m 内等待 6s 后会被 `unmatched` 路径删掉。修复：`enemyloot_frame` 的 `unmatched` 删除条件对 `o->foe` 以 `TBox_` 开头的本地掉落不再删除（继续保留在本地）；若 host 后续确实共享副本，现有副本匹配逻辑仍会删除本地重复。构建 exit 0，17 模式 + crate 单测 ALL_OK，exe SHA-256 66a70b97401f768886d096dbabac5fab4d77a17d1e4e3638bb3f13d2d3982a83，已装本机；未实机验证。
## 55 SESSIONKILLS 周期重发仅由 host 执行（SKHOST，2026-12-18 03:36）

rejoincheck 审查指出 `sk_frame` 不分 host/guest：guest 也每 15 秒把整份 SESSIONKILLS（最多 2048 条 EV_WORLD）经可靠通道发给 host，再被 host 广播；3-4 人房每个 guest 都这样做，和真正击杀的即时 EV_WORLD 重复，阻塞 GRANT/事件队列。修改：`sk_frame` 周期/出现重发只在 `coop_net_is_host()` 时执行；击杀的即时 EV_WORLD 仍在 `enemy_death_share` 发送并由可靠队列重试，host 收齐后在 `sk_frame` 对返回玩家重放。构建 exit 0，17 模式 + crate 单测 ALL_OK，exe SHA-256 289572deaa87da374c6189c418ba03e204bfc0d9829cefaea682df13cedaade1，已装本机；未实机验证。
## 56 story ACK 队列房间重置清理（ACKRESET，2026-12-18 03:40）

上轮尝试把 `EvStoryAck`/`story_ack_pend` 声明前移失败后回滚；本次完整移动 `#define EV_STORY_ACK 13` + `EvStoryAck` typedef + `story_ack_pend` 声明到 `story_reset_room` 前，并在房间重置时一并 `memset`，避免旧房间的 ACK 重试带入新房间。构建 exit 0，17 模式 + crate 单测 ALL_OK，exe SHA-256 05322ea020fb03a69958ee7c88cbb45eb1db812c5524ab977fc35893584ac485，已装本机；未实机验证。
## 57 复盘审查后修复（STORYTARGETS / KILLRETRY / DIEWAKE clean / stage limit / STORYPROMOTE，2026-12-18 09:06）

两路子代理复审 HEAD d2bdb7c 的发现与修复：
- **STORYRETRY 多 guest 漏发**：新增 `coop_net_story_links()`（host 为可用 guest link 位图，guest 为 bit0）；`story_pend` 记录 `done` 位图，`story_started` 仅在未覆盖全部 targets 时入队，`story_pend_frame` 累计已发 links，全部覆盖才清 active；不再在任一 sent!=0 时提前清掉。构建后当前重试行仍向全部 link 发送（接收端去重），但不会因为只发成功一个 guest 就停止重试。
- **STORYPROMOTE（已回滚）**：尝试使 story_promote 重置 at=now，但既有 tests/test_coop_contact.inc 明确断言 promote 保留原 at；为不破坏既有测试契约已回滚，保留测试原语义。
- **KILLRETRY**：`enemy_death_share` 的 EV_WORLD 发送失败（可靠队列满）会丢失击杀；SKHOST 后 guest 不再周期重发整表，故 host 永远不知道。新增 `kill_send_pend[8]` 重试队列，`enemies_frame` 开头每帧重试；失败时日志“(queue full: will retry)”。
- **DIEWAKE 接管清理**：DIEWAKE 分支补调 `enemy_takeover_clean(c,e)`（之前仅 1302/1836 分支）。
- **敌包 stage1 占满预留槽**：`build_enemies_for` 的 stage1（其他 guest 上报）循环改用 `stage_limit=MAX-new_reserve`，避免在 stage2 本地未加载新敌人之前占满 16 槽。
- 构建 exit 0，17 模式 + crate 单测 ALL_OK，exe SHA-256 ce45cb9ec479df6b4fd0fcd25e845faec84a54cee6e63a520e8f626005e69956，已装本机；未实机验证。
- 仍待处理：wildlife 每 guest 独立 token/roster、enemyweapon 交接残留武器 actor、story_ack_pend/story_pend 槽满按最旧淘汰、ACK 部分 link 成功语义、TBOXDROP 长时间/跨区边界。
## 58 合并上游 v0.6.9（protocol 128）与学到的经验/新问题（2026-12-18 10:26）

- **上游新增**：v0.6.9 `a37f491` 基于 `cfa2ede`/`b987bdb`/`3418c8c`/`818b379` 等：shrine/Divine Beast 小钥匙共享（`SMALLKEY`，EV_ITEM 名 `SmallKey`）、伙伴水花（#31）、Yiga reveal 崩溃修复（#135/#136）、倒地/复活可靠性（#134/#137）、Guardian 激光 `BEAM_LASERS` 6→32（#138）、自动 <=1200B MTU UDP 分块等；`Co-op/VERSION` 0.6.9，`COOP_VERSION=128`。
- **合并冲突**：`runtime/coop/gate.inc`（acq_send 的 FOUNDRUPEES/SMALLKEY 块、rupees_share_on 与 SMALLKEY 邻近、ownplayed `peer_world_taken`）与 `runtime/coop_net.c`（版本号与 kill_probe include）。解决：保留本地 `include "coop/kill_probe.h"`，采用 `COOP_VERSION 128`；gate 保留 `rupees_share_on()` + 上游 SMALLKEY/FOUNDRUPEES 发送；上游 OWNPLAYEDITEMS 分支改用本地 `reward_route()->taken`（本分支用 `pending_routes.inc` 的 per-origin RewardRoute 替代上游静态 `peer_world_taken/peer_world_chest/peer_world_map`）。**新问题/待验证**：上游 `peer_world_*` 与本地 `reward_route()` 语义不完全等价，需实机/后续审查确认新 EV_ITEM/SMALLKEY/OWNPLAYEDITEMS 路径的 chest/map 标记；已在 OPEN-LEADS LEAD-13 记录。
- **测试**：新增/改测试桩（`test_coop_guardian.c` 增 owner_pid/beam_launch_ns/strike/spawned/guest_runs/world_ev_origin/coop_net_is_host + include beam_watch/strike；downed 两测试补 travel_guard include 与 coop_net_* 桩；`test_coop_flow.inc` 版本断言改 `COOP_VERSION>=127`）。结果：17 模式 + `test_coop_crate` + upstream `test_coop_downed`/`test_coop_downed_die` 全 PASS；**`test_coop_guardian.c` 仍失败**在 `assert(!beam_guardian_aiming(1001u))`（上游测试期望 shot 后立即释放 pre-shot grace lock；本分支 `beam_shot_send` 设置 `foe->beam_launch_ns=now` 以保持 550ms beam recovery 锁，见 `runtime/coop/beams.inc` 与 48bc95a）。这是已知本地语义 vs 上游测试契约差异，不能靠改测试掩盖，列入 LEAD-13 待实机/设计决定。
- 构建 exit 0，exe SHA-256 66d8df4f29d42b99ac614784d56810706518572c46f796192fa807f3c6afcf05，已安装本机游戏目录（0.6.9/protocol 128，保留 play/local）；全员必须同步更新到 protocol 128。
- **经验**：上游并发大改时，代码自动合并可能把新变量（`peer_world_taken`）与本地旧结构（`reward_route()`）混在同函数；必须逐冲突块按语义合并并用全部上游测试验证，不能只看“无冲突标记”。协议号改变会影响好友互连与日志/测试断言。
## 59 合并上游 v0.6.9.1（protocol 128，RUPEESAVE）与学习点（2026-12-18 11:22）

- 上游 `abf658b`（v0.6.9.1，仍是 protocol 128）：`runtime/coop/sharedinv.inc::sinv_rupee_set` 在写内存两份钱包缓冲前先调用游戏自己的 `gdt_set_s32(c, "CurrentRupee", target)`，使共享/找零后的钱包数值随存档落盘、读档后不被回滚（GitHub #131 后续修复）。新增 `SAVAGEWIND_COOP_RUPEESAVE=0` 可退回只写内存的内存模式（默认开）。
- 合并无冲突（仅 sharedinv.inc / VERSION / CHANGELOG / COOP-HOWTO）；构建 exit 0，17 网络模式 + crate 单测 ALL_OK；exe SHA-256 28b95feb3527c61d7acbc8c0db4008eab4c80338ed134c8d78cd15da1b551c2d，已安装本机（0.6.9.1 / protocol 128，保留 play/local）。
- **经验/新问题**：这仍是“写入必须走游戏自己的持久化 setter，不能只改缓存/内存”的同一类引擎逻辑（与 STAMSAVE 同型）；本分支的 RUPEE_SHARE（默认关）与 FOUNDRUPEES 钱包分享需注意不要在 `gdt_set_s32` 前/后被旧的自写覆盖；后续若启用 RUPEE_SHARE 需补同类持久化。好友必须同样更新到 0.6.9.1（protocol 仍 128，但建议统一版本）。
## 60 从上游 Recomp issue 学习：过场 30fps 冻结与其它线索（2026-12-18 11:29）

查阅 Revivedx/SavageWindRecomp issues，下列与本 fork 问题同类：
- **#196/#455/#533（已修复，极有价值）**：`Electric_Relic`/`Demo347_0` 的 Master Kohga 过场在 120fps（55–70fps）卡死，因为 `Demo_WaitForASTriggerEvent` 等待的动画触发只存在于动画跨过该帧的那一次 update；并非游戏逻辑卡死。基础 `runtime/hle/framepace.c` 已有 `events_at_30[]` 列表把 `Electric_Relic`（Kohga 房间范围内）与 `Demo347_0` 降到 30fps；**本 fork 发现 `Water_Relic`（其内 `RinelMt` 是 Lynel 场景）不在表内**。已照同一引擎逻辑把 `{"Water_Relic", 0,0,0}` 加入 `events_at_30[]`（整段 Water_Relic 流程 30fps，与主机/120fps 无关），针对用户“人马过场几乎卡死全员/鬼畜抽搐”提供引擎层修复；需要实机确认 Water_Relic 其它对话/场景也正常。
- **#1341/#1466/#1656**：Linkle 模组换装崩溃被上游归为 mod 问题（转 SWMM+），与本地 LEAD-01 的 HLE 分配失败/模组资源方向一致，但没有给出可直接合入的引擎补丁。
- **#1638**：原版“箱子/地面快速交换武器时把刚丢的捡回/没拿到新武器”的 bug 在 Recomp nightly 202612131650 修复（按下到拾取期间只认选中的武器）；本 fork 基础 runtime 是 0.7.1-beta.1，尚无该 nightly 补丁，可能与“物品拾取不同步/箱子交换”相关，需评估移植（不能直接改 co-op drops 了事）。记录为 LEAD-14。
- **#1054/#1011**：Stasis+ 冻结 boulder 的 `exception c0000005` 与本 fork STASISLAUNCH/时停飞行器问题同域，提示高 FPS/物理/刚体在大位移时仍需实机验证；#1158 堆损坏、#640 长局崩溃/内存泄漏多已在 0.7.0/0.7.1-beta.1 修复，本 fork 若长局仍崩需先排除 co-op 自身 HLE 泄漏（LEAD-01）。
- 构建 exit 0，17 网络模式 + crate 单测通过；exe SHA-256 6d0156abc54d4100820bc636bee12b6138b3cf40c01c2df4e851538e534749a2（0.6.9.1，protocol 128），已装本机；未实机验证。
## 61 Lynel 卡 RoarLoop 约 40 秒（LYNELROAR，2026-12-18 22:08）

**证据**（本机 `Co-op\play\savagewind.log`，21:54 启动的 0.6.9.1 会话）：
- 5465 行 `Enemy_Lynel_Senior 1288562591: this side runs it now (AI on), our hit replayed` + `taken over after our hit: replayed as kind 15 power 31`；
- 5469/5471 `wake: still RoarLoop, hit replayed again (1)/(2)`，5481 `wake: still asleep (AS RoarLoop) after 2 extra hits`；
- 之后约 40 秒（`vk t=337.9` → `378.2`）该 Lynel 一直停在 RoarLoop，本地玩家可继续伤害；5973 行 `follows the other side (AI off; its own AS was RoarLoop)`，5975 行主机 `Damage` 才让它恢复动作。
**原因假设/引擎逻辑**：接管发生在镜像播放 `RoarLoop` 时；本地 AI 的 action 等待自己的 AS 结束/触发，而 `stuck_check` 只覆盖 `Attack/HipDrop/Turn/Throw/PullOut/Catch/SmallDamage` 单次动作，不含 `Roar*`，`wake_check` 又把 RoarLoop 当“非战斗”重放两次 hit 后放弃，导致本地 AI 在 RoarLoop 里空转直到换主/被主机打。
**修改**：`runtime/coop/enemies.inc::stuck_oneshot()` 加入 `strstr(as,"Roar")`，使接管后 3 秒仍停在 Roar* 时走既有恢复序列（给回 own_as → stop_anim → enemy_kick）。构建 exit 0，17 网络模式 + crate 单测 ALL_OK，exe SHA-256 3f4e6105a90323d6916e86d5562ec189402218b4d9fbaedd657ed4c586631974，已热替换（运行中的旧进程需退出重开）。未实机验证；若仍卡，检查 `stuck in RoarLoop ... its own AS given back / the slot stopped / hit` 日志。
## 62 取消死亡自动传送队友为默认（RESPAWN-SAVE，2026-12-18 22:27）

用户报告房主复活后自动传送队友随后卡死；查看日志为 `maptp: A on player 0's arrow: teleport asked for` → `tpbuddy: travel to MainField/I-4 / StartPos_CDungeon005` → `travel done after 24.1 s` → `far jump 493 m ...` → `far jump failed ()`（随后日志继续，进程 Responding=true）。用户要求取消“死亡后自动传送到队友”设定。
- 现有选项 `Options > Co-op > Respawn after Game Over` 已有三档：Partner's location `COOP_RESPAWN_PARTNER(0)` / Death location(1) / Last save point(2)，host 决定并同步给 guest；本机 `savagewind.ini` 原来是 `coop_respawn = 0`。
- 修改默认值：`runtime/settings.c` 默认及解析非法值改为 2（Last save point）；`runtime/ui/coop_menu.mm` 与 `runtime/coop/downed.inc` 的兜底也改为 `COOP_RESPAWN_SAVE`；本机 ini 改为 `coop_respawn = 2`（备份 `savagewind.ini.bak-before-respawn2`）。这样死亡后默认停在最后存档点，不再自动传送到队友；仍可在游戏菜单手动改回 Partner's location（如需）。
- 构建 exit 0，17 网络模式 + crate 单测通过，exe SHA-256 be70ae0afced12866df70bf09bfec9e2e325c84fb7a0a03375e262cf09b5cc54，已热替换（运行中旧进程需退出重开；若进程退出时把 ini 写回旧值，重开后请再确认 `coop_respawn = 2` 或在游戏选项里选 “Last save point”）。
- 说明：日志里的传送本身来自地图上按 A 传送到玩家 0（maptp/tpbuddy），不是死亡复活直接传送；但既然默认复活模式是 Partner's location，也会触发同类远距传送，已一并改为最后存档点。`far jump failed` 后进程仍响应、日志继续，暂未确认是永久卡死；如仍复现需保存当时最后日志。
## 63 Vah Ruta 静态水体排除与神兽晚到/通关同步（VAHWATER / BEASTLATE，2026-12-18 22:47）

**VAHWATER 磁力不同步**：当前会话日志在 Vah Ruta（RemainsWater）里出现 84 行对象 claim，绝大多数是 `DgnObj_IbutsuWaterPlane_NoneModel*`（50+30 个不同 hash 反复 taken over）/ `DgnObj_IbutsuWaterBody/Lump/Leg/Head/Nose` / `DgnObj_FenceDynamic_B` / `BoxWaterCancelIceMaker` / `Obj_HeartUtuwa_A_01` / `DgnObj_WallSpike_B_01` / `DgnObj_RemainsDownloadTerminalBody_A`。这些是神兽静态/机关/终点物件，共同步为物理刚体后互相 claim 刷屏（34 个 shared objects），淹没真正的磁力目标。`objects.inc::obj_name` 的 skip 前缀扩为：`DgnObj_IbutsuWater`、`DgnObj_RemainsDownloadTerminal`、`DgnObj_WallSpike`、`DgnObj_FenceDynamic`、`BoxWaterCancelIceMaker`、`Obj_HeartUtuwa`。**风险**：若其中某个在特定神兽里真可移动/需要同步，后续需按实测恢复；神兽机关本体（开关、旋转部件）仍由 switch/beast/water 模块同步。
**BEASTLATE 晚到队友/通关同步**：日志显示玩家 2(guest) 三人房在 Vah Ruta 击杀 boss 触发 `Demo044_0 / ClearRemainsWater`，`beast: catch-up 1/3 ... 0 progress flags sent`（随后 23338 只同步了 1/5 terminal），另一队友晚进/重进时 catch-up 仅发 terminal/Access_AllTerminal/Appear_PGanon，且 `Die_PGanonWater==1` 时跳过 Appear，没有把 `Die_PGanon`/`Clear_Remains`/`IsGet_App_*Relic`/`Enter_Remains` 发给队友；并且 host 在神兽外时 `beast_here()<0` 导致 catch-up 完全不运行。修改 `beast.inc::beast_catchup_frame`：① 新增 `beast_remote_in_area`/`beast_local_has_progress`，host 在 MainField 也可向仍在 Remains<Beast> 的玩家发送该神兽进度；② 发送旗标扩展为 terminal*5 + Access_AllTerminal + Die_PGanon(若死) + Clear_Remains + IsGet_App_<B>Relic + Enter_Remains + Appear_PGanon(仅 Die 未置位)；③ 保留 10 秒×3 轮限流。删 `DgnObj_IbutsuWater...` 静态对象与神兽进度应共同缓解“晚到后卡死/无法同步”。
构建 exit 0，17 网络模式 + crate 单测 ALL_OK，exe SHA-256 4cbe053e93484db9501ab7bb950c265d5b450272d6cd4e8c6435fb30c62edbb8，已热替换（运行中旧进程需退出重开）；未实机验证。**未解决**：死亡时从 Sidon 骑乘/Water_Relic 事件中掉出后恢复的问题，需要死亡当时双方日志（downed/revive/event now/tpbuddy）再定位。
## 64 存档差异导致进度分叉的体系性缓解：RECONALL（2026-12-18 23:05）

用户指出神兽流程暴露出模组“存档差异导致进度完全错开无法同步”的机制问题。根因链：
- 原版 co-op 主要靠即时 `EV_WORLD`/`EV_ITEM` 事件同步进度；`shared progression` 是 host 可选且默认关闭（本机/朋友默认 Off）；`session_world_flags` 只是本会话所见过事件的列表，不是权威全集；
- `RECON` journal 原先只记录 host 的 `acq_send`（收购/宝箱）和从 guest 收到的世界事件；host 自己完成的 quest/神兽旗标（`Water_Relic_Step*`、`Die_PGanonWater`、`Clear_RemainsWater`、`IsGet_App_*Relic`、`Access_AllTerminal*`、终端、塔/符文等）若没走 acq_send，就不进日志；
- guest 原先只在 host session 变化或自身 session 变化时请求 `EV_WORLD_REQ`；同一 session 内读档/死亡重进/回到世界不会重新要快照，于是本地存档回滚后进度分叉。
- 本轮在 `recon_transfer.inc` 修改：① `recon_scan_local_flags` 每秒扫描 `named[]` 已知进度旗标（跳过 `MainField_Enemy_`、`Location_`、`Open/Enter_Dungeon`、`TBox_`、`MainField_Obj_`），值为 1 时用 `recon_note_local` 写入 host journal（上限仍 RECON_MAX=512，按 `named` 顺序逐批）；② guest 侧 `was_in` 检测到离开世界（读档/复活）或重新进入世界时清 `recon_requested/recon_requester`，强制重新请求 host 快照；③ 既有的 force replay（`world_force_apply` 绕过区域/距离）负责把差异应用到 guest，并保留 BEASTLATE 的神兽 catch-up 作为同区快速路径。
- 构建 exit 0，17 网络模式 + crate 单测 ALL_OK，exe SHA-256 6ba32c84e16a3c6fc6e9181874a1b2fedd183b91dbce25bf750f1b3785e731a6，已热替换（运行中旧进程需退出重开）；未实机验证。**注意**：journal 仍只有 512 槽；如 `named` 条目很多，旧条目会被淘汰/新条目可能暂时没入日志（扫描循环持续补齐）；`world_force_apply` 对每个旗标调用原有 `world_event`，个别的 quest 事件副作用仍需实机确认。
## 65 Vah Ruta 静止器/冰封喷水口同步（VAHICE / VAHWATER2 / STASISCLAIM / STASISPRIO，2026-12-18 23:45）

**用户反馈（12-18 23:28）**：神兽 Vah Ruta 内（1）静止器定住的物体「我这里动了队友那里完全没动」；（2）用冰封住喷水口后队友水车停了，本机还在喷水、还在转；（3）怀疑是之前「物理判定修改」导致。

**日志证据**（本机 `Co-op/play/savagewind.log`；游戏进程 32716 于 21:54 启动 = 11:29 构建 `6d0156ab…`，**不含** 22:08 后的 LYNELROAR/RESPAWN-SAVE/VAHWATER/BEASTLATE/RECONALL）：
- 25605 行 `local area MainFieldDungeon/RemainsWater` 之后全日志没有任何 `cryonis:` 行；本机 cryonis 行只在 24953–25219（进入神兽前）。`runes.inc::ice_frame` 的 `together` 只接受 `CDungeon*` 或 overworld 120m 内：`MainFieldDungeon/RemainsWater` 两者都不满足 → 冰柱从不发送，收到的副本也会被 `!together` 分支拆掉。
- 共享对象表峰值 80（`objects: 80 forgotten`）：`DgnObj_IbutsuWaterPlane*` 576 次 claim、`DgnObj_RemainsTerminalBody_A` 55 次（`taken over here (moved 8.48 m off; claim 30)` / `is the other player's now (claim 31)` 交替）、`DgnObj_FenceDynamic_B` 42、`DgnObj_WallSpike_B_01` 50、`DgnObj_IbutsuWaterPulleyLift_B_01` 36。根因是 `e6edaeb`（PHYS4P）把对象共享的「同区」判定从 `CDungeon*` 扩到所有非 overworld 区域（`!overworld`），Vah Ruta 的静态水体/终端/机关全部进入物理对象表；每个对象包只有 `COOP_OBJ_MAX=16` 槽，`objects_frame` 只让 2 秒内动过的对象进前 12（`priority_limit`）+ 4 槽轮转，静止器对象在 80 个对象中被挤出优先槽。
- 32884 `objects: DgnObj_AncientBall_05 4083263771 frozen by our Stasis: ours (claim 1)` → 32913 `stasis: … released here (at -0.00 35.01 13.99)`（t=4858.8 → 4868.9，约 10 秒）；之后 32978/33022、33060/33087、33330/33371、34604/34644 重复。本机是玩家 2（guest），日志里只有本机的 frozen/released，没有 `frozen by the other player's Stasis`。**数据缺口**：没有队友日志，无法证明队友端收到/没收到；不能把假设当结论。
- 22:49 `3503682`（VAHWATER）的跳过前缀 `DgnObj_IbutsuWater` 过宽：把真正会动的 `DgnObj_IbutsuWaterPulleyLift_B_01`（水车带动的升降机构，4 个，36 次 claim）也排除了；同时漏了 `DgnObj_RemainsTerminalBody_A`（终端本体，应由终端旗标/beast.inc 驱动）；`DgnObj_DungeonEntrance_A_01` 也不在 `DgnObj_Entrance` 前缀下。

**修改**（`runtime/coop/runes.inc`、`runtime/coop/objects.inc`）：
- **VAHICE**：`ice_frame` 的 `together` 改为「任意非 overworld 区域，同区玩家即算在一起；overworld 仍要求 120m 内」，与 PHYS4P 的对象共享规则一致。神兽内冰柱会发送、复制、跟随、破坏。
- **VAHWATER2**：`obj_name` 的 skip 由 `DgnObj_IbutsuWater` 收窄为 `DgnObj_IbutsuWaterPlane/Body/Lump/Leg/Head/Nose`；保留 `DgnObj_IbutsuWaterPulleyLift` 共享并加入 `obj_is_shrine_hazard`（平静机关，非 owner 的 guest 不抢）；新增 skip `DgnObj_RemainsTerminalBody`、`DgnObj_DungeonEntrance`。
- **STASISPRIO**：`objects_frame` 发送排序中 `stasis`/`carried` 对象永远排最前（不再受大量对象挤占）；这两个状态也不再要求 `moved_ns` 在 2 秒内。
- **STASISCLAIM**：接收端采纳对方认领的条件增加「对方带活跃 `COOP_OBJ_STASIS`（或 `CARRIED`）且本机没有主动持握/冻结/磁力时，即使 gen 相等/略旧也接受对方为 owner（保留两端较大的 gen）」。**可证伪假设**：若 host 端也独立持有同代 claim（例如自动 claim/先碰过），原平手规则按低 pid（host 0 胜 guest 2）会忽略 guest 的静止器；本机日志看不到 host 端，因此列为候选原因。实测若两条 `log` 里仍没有队友端 `frozen by the other player's Stasis`，需要队友日志按 `stasis:`/`frozen_there` 对齐再判。

**取舍/边界**：`DgnObj_IbutsuWaterPulleyLift` 恢复共享后可能仍有本地水流/物理与 owner pose 打架；加入 `shrine_hazard` 只禁止非 owner guest 的被动认领，owner（host）仍可 claim，未实机。`DgnObj_RemainsTerminalBody` 的激活视觉改由终端旗标同步驱动，若某终端体本身需要物理位移（未发现证据）需恢复。

**验证**：`Co-op/build_coop.sh` exit 0（无 error/warning）；17 网络模式全部 PASS；`test_coop_crate` PASS。exe SHA-256 `5be788a0dca015229da17acfc6327945e3500bb3ef431366ed261efae02a96b3`（0.6.9.1，protocol 128），已热替换。**未实机**：神兽内 Cryonis 副本能否触发 `BoxWaterCancelIceMaker` 停水/停水车；静止器 3 人跨端发射；PulleyLift 平静机关是否抖。**必须退出重开**（运行中的 21:54 进程仍是旧 exe）且双方更新到同一构建。

## 66 Waterblight Ganon 战斗抽搐/黑屏与退出神兽后的崩溃（GANDAMAGE / SHCEND，2026-12-19 00:03）

**用户反馈（12-18 23:54）**：三人打完水咒盖侬后除用户外另两人黑屏卡死；战斗中极卡、水位疯狂上下抽搐涨落、物理结构抽搐、盖侬招式完全不同步。23:57:48 本机又崩溃。

**关键前提**：23:54 任务管理器显示本机 `savagewind.exe` 仍是 PID 32716（21:54 启动，11:29 构建 `6d0156ab…`）。这一整局（含 boss 战）都是旧构建：22:08–23:45 的 LYNELROAR / RESPAWN-SAVE / VAHWATER+BEASTLATE / RECONALL / VAHICE 全部未加载。23:57:48 崩溃后 23:58 启动的 PID 33380 才加载 23:45 构建 `5be788a0…`。

**日志证据**（`E:\肥鱼不乐园\botw-coop-research\collected-logs\crash-20261218-2357\savagewind.log`，56291 行，进程 32716）：
- 崩溃：`exit.log` 23:57:48 退出码 `0xC0000409`；日志 56247 `FATAL: no function at f800000070010965 (lr=7001096d10 _ZdaPvRKSt9nothrow_t+20a4f0)`，x8=`f800000070010965`；guest frames `7001524f1c 700151f66c 70015151ac 7000ef6454 7000f94638 7000eb08a8 7000eb0204 7002645d40 700264c4c4`。此前 15 行：56135 `local area MainField`（离开神兽回到主世界）→ 56232 `spawn Dm_CoopLinkS at 3325.39 245.26 -484.46` → 56235 `spawn Dm_CoopA_Armor_002_Head` → 56243 `look: … 3 texture(s) of Model/LnkV.Tex bound` → 56244 `bmod: 2369 allocated (0x140 bytes each), 0 reused, 0 released, 0 pooled` → 56245 `look: avatar body hidden under "Dm_CoopA_Armor_002_Head"` → 56246 `looks: avatar of player 0 in colour 6 (stain 5: 1 native-dyed + 0 cloth-tinted, body)` → FATAL。最后 RomFS：`Model/LnkV.sbfres`、`PlayerVAnimation.sbfres`、`Dm_CoopA_Armor_002_Head.sbactorpack`、`CoopV_001.sbfres`。**性质**：guest 的间接调用目标损坏（高 32 位 `f8000000` + `70010965`），属 LEAD-01（HLE/对象损坏）与 LEAD-06 域；不是本轮改动的文件。本轮未修，需新构建复现后定位。日志已复制保存于上述目录（未提交）。
- 战斗抽搐：对象表 80 个、`DgnObj_IbutsuWaterPlane*` 576 次 claim、`DgnObj_RemainsTerminalBody_A` 55 次 4–9 m 跳变；`beast: the other player turned part…` 1747 行、`shrine: Open_Dungeon007 opened here…` 2857 行、`uplog Enemy_SiteBoss_Spear …` 248 行。水位/物理抽抽与 23:45 VAHICE/VAHWATER2 所修的对象洪水同源（旧构建仍在运行，所以仍复现）；23:45 构建已排除静态水体/终端体。
- 黑屏：45368/45371 用户收到别人的 `Demo044_0 / ClearRemainsWater`，因 67 m `too far` 未开；45517 用户本机开 ClearRemainsWater，另两人 ACK `not started there`（45530/45575）；46030 起别人反复触发 `Demo044_0 / PGanonAppearAgain`，用户本机 46429 跟着开 `Demo712_3 / Demo712_3`、48139 `Demo712_3 / Die`；52369 仍在收到别人的 `ClearRemainsWater`（too far 54 m）。`Die_PGanonWater` 用户侧 48521（t=7001）`turned on here`、48585 发出 `items: none`；但用户侧直到 53379（t=7236）才收到别处的 `Die_PGanonWater`。Boss 在 48666/49450/55938 反复 `attached: life 1/800`（PGanonAppearAgain 重播 + boss 重挂）。**假设**：另两人卡在各自死亡/过场/读档（黑屏）期间，世界状态未能应用 `Die_PGanonWater`，导致 boss 反复重挂；**数据缺口**：没有另两人的日志，不能定案。
- Boss 卡动作：52340 `Enemy_SiteBoss_Spear 781518966: this side runs it now (AI on), mid-fight: kicked awake` → 52345 `wake: awake (AS Damage_Last_Loop)` → 54999/55134/55554 `target change waits for its action to end (AS Damage_Last_Loop)` 直到日志末（≈80 s）。

**修改**：
- **GANDAMAGE**（`runtime/coop/enemies.inc::stuck_oneshot`）：加入 `strstr(as, "Damage_Last")`；接管后 3 秒仍停在该状态时走既有恢复（给回 own AS → stop → kick）。与 §61 LYNELROAR 同类。
- **SHCEND**（`runtime/coop/gate.inc::shrine_door_watch`）：`door_retry` 只在 `MainField` 才清重试并调用 `shrine_door_send`，否则保留到 20 秒超时。根因：死亡读档后 `reloadsync` 恢复 `Open_Dungeon007`，flag watch 误判为“新打开”并设 retry；`shrine_door_send` 在非 MainField 早退却不更新 `door_sent_ns`，watch 每 250ms 清 retry 再调一次 → 2857 行日志/无意义循环。
- 崩溃（`no function at f800000070010965`）本轮**未修**：只有旧构建实例，指向 guest 间接调用目标损坏，属 LEAD-01/06；已记入 OPEN-LEADS LEAD-16。

**验证**：build exit 0；17 模式 PASS；crate PASS。exe SHA-256 `7eb1c0174d030270a7868e28e8430c7514021009d57a7afd71777913e951d658`（0.6.9.1 / protocol 128），已热替换。**未实机验证**；当前 PID 33380 仍是 `5be788a0`（23:45）构建，要拿到 GANDAMAGE/SHCEND 需再退出重开。日志采集：`collect_coop_logs.ps1`（三人都要，只有一端无法证明跨端）。

## 67 NPC 原地踏步 / 跟随状态抖动（调查中，2026-12-19 00:23，**未改代码**）

**用户反馈**：`npc也还是原地踏步`（当前会话，PID 33380，加载 23:45 构建 `5be788a0…`），要求从底层逻辑严谨推断，不要凭直觉乱改。本轮只做代码审查与日志统计，不构建、不安装、不改行为。

**机制（`runtime/coop/npc.inc`）**：
- host 用 `npc_owner_choice()`（`sync_policy.h`：距离、`NPC_MARGIN=20m`、`NPC_HOLD_NS=10s`、4m 谈话强制、host 暂停）为每个 NPC 选 owner；owner 自己跑 AI，每包把矩阵位置/朝向/AS 放进敌人包（NPC `HashId`，`NPC_SEND_MAX=10`，敌人/动物之后抢 16 槽）。
- 非 owner 端：`npc_follow()` 置 `ENEMY_SKIP_AI`，位置按 30%/帧（>8m 瞬移）平滑到远端 `p` 并 `npc_put`；AS 不同则 `play_anim(remote as)`；per-frame job 由 `thaw_call` 放行推进骨骼并在每个 job 后 `npc_reapply()` 写回 `shown`。
- `lock`：本机玩家距 NPC <`NPC_TALK_R=4m`（离开 <5m）或本机有事件（`evcalm_held()` 或 `framepace_in_event()`，NPCEVENT 后任意事件）时，强制本机 `mine=true` 自己跑 AI。

**当前会话实测（`Co-op/play/savagewind.log`，00:00–00:22，~1300 s）**：
- `follows the other side` 262 次 / `own AI again` 253 次；`Npc_Zora126` 34/33，`Npc_Zora002` 20/19，`Zora007/008/011/012` 15–16/15–16。释放原因以 `no position from the other side` 最多，其次 `this side runs it now`、`our player is close / in an event`。
- 262 次跟随开始时的双方距离有 33 次 ≥0.5 m，最大 40.0 / 38.1 / 37.2 / 34.5 / 23.5 m → 跟随前两端已各自跑过 AI、位置分叉，跟随一开始 30%/帧滑过去。
- `Npc_Zora028/029` 在同一位置（36–38 m）被反复 `tracked` 16–18 次 → 在 `NPC_SYNC_MAX=16` 的容量边界被踢出/加回。

**已确定的状态机缺陷（代码+日志）**：
- A. `NPC_MAX_AGE=1.0 s` 同时用于“远端姿态新鲜度”和“host 的 GUEST_RUNS 标志新鲜度”。敌人早已因同一现象（丢一包/缺一槽即两端同时跑 AI）用 `LYNELHOLD` 把 `ENEMY_FOLLOW_MAX_AGE` 从 1 s 提到 3 s（`coop_net_enemy_candidate` 注释），NPC 仍是 1 s；3 人房经 host 中继 + 16 个 NPC 抢 10 个名额，1 s 必然反复释放。
- B. `NPC_SYNC_MAX=16` 但 `NPC_SEND_MAX=10`，且 NPC 条目排在敌人/动物之后抢 16 槽。城镇里 tracked 常达 16，第 11–16 名无处发送；`coop_net_enemy_candidate` 候选要求 guest 的 LOADED 报告在 3 s 内持续到达，候选一闪失 host 就立即强制换主（`cur>0 && !cur_ok`，绕过 10 s hold）。`Npc_Zora126` 的 follows↔own AI 每 6–20 s 一次即此。
- C. `lock` 只在本机生效：guest 玩家靠近/本机事件时 guest 自己跑 AI，host 不知情仍可能判定自己跑 → 同一 NPC 两端 AI 并跑、位置分叉；事件/离开后恢复跟随即滑动。

**“原地踏步”的直接机理（尚无位置采样证实，列候选）**：
- 只有跟随者会“动画在走、位置不动”：AS 被强制成远端 Walk/Run，位置钉在 `shown`。若远端 `p` 未前进（远端也在跟随/被钉住、多端互指），或本端位置写回未生效（per-frame job 不全经过 thaw/reapply），即原地踏步。
- 明确可疑点：`npc_follow` 的 `same` 用“远端 p 与已平滑的 `shown`”的距离（`d2<0.0004` 即 2 cm）决定是否调用 `npc_put`，而不是比较 actor 实际位置；慢速移动时 `shown` 已收敛到 2 cm 内，`npc_put` 不再调用。若该 NPC 的 job 不经过 `npc_reapply`，actor 就会停在原地而 AS 在播 Walk（阈值随帧率：110 fps 约 0.66 m/s）。是否如此需实测 `npc_reapply` 是否覆盖该 actor 的 job。
- 另一可能：`host` 端 owner 自身是跟随者（candidate/flag 抖动）却仍被另一 guest 当作 owner 姿态源。

**下一步（未做）**：先加非侵入诊断（following 的 NPC 每 0.5 s：actor 实际矩阵位置 / `shown` / 远端 `p` / AS / AI 位 / body 是否存在；谁清了 AI 位），跑一局钉死“原地”是哪一端、哪个量；同时把 A/B/C 按既有 enemies 模式修正（3 s TTL；发送名额与 tracked 对齐、归属优先保送；`lock` 让 host 知情避免双 AI），每条配 `sync_policy.h`/`test_coop_contact` 纯逻辑测试，构建、17 模式 + crate 后再交付。另：00:06 的 MAGHOLD2/MAGPROX 等磁力归属改动只在源码、未安装、未提交，等一并按证据复核。

## 68 NPC 同步状态机加固 + 磁力持有对象归属（2026-12-19 00:45，**仅离线验证**）

**背景**：用户 00:12 报 `npc也还是原地踏步`，并明确 `目前要实机验证这些很困难，你先把能做的和能检查的都做到完美，别只凭主观臆断`。本轮只做可从代码/日志证明的修正 + 纯逻辑测试；不声称已修好“原地踏步”的观感，也没有多机实机。

### NPC（§67 的 A/B/C 三条确定缺陷 + 两条加固）

- **NPCTTL**：`NPC_MAX_AGE` 1.0 → **3.0 s**（移入 `sync_policy.h`，同时管“远端姿态新鲜度”和“host 标志新鲜度”），与敌人 `ENEMY_FOLLOW_MAX_AGE=3`（`LYNELHOLD` 对同一“丢一包→两端同时跑 AI”的修复）对齐。证据：当前会话 22 分钟 262 次 follows / 253 次 own AI，主因 `no position from the other side` 在 1 s 过期。判定提取为纯函数 `npc_host_runs(known, age, flags, max_age)`，`tests/test_coop_contact.inc` 有断言（2.99 s 仍跟、3.0 s 释放、GUEST_RUNS / 未加载 / 未听过不跟、旧 1.0 s 窗口会释放）。
- **NPCSEND**：`NPC_SEND_MAX` 10 → `NPC_SYNC_MAX`（16）。`npc_frame` 发条目分三档：0 我们正在跑的（POS+MTXPOS+AS）、1 host 上 `guest_runs` 的（GUEST_RUNS+OWNER 路由）、2 其余（LOADED 标志，供候选投票）；16 条敌人包被截断时先保前两档。`enemies_frame` 在 host 长表（48）里补上没进前 16 的 NPC 条目（`npc_added`），3 人房 `build_enemies_for` 才能把它们的标志发给对应 guest。证据：当前会话 unique NPC 30 个、同时 tracked 16 个，而每包最多发 10 个 → 第 11–16 名永远无标志/位姿，候选/归属来回翻。
- **NPCKEEP**：`npc_scan` 选表加迟滞 `npc_keep_pick()`：已知且存活条目带 5 m 选表加权（score = dist - 5），新 NPC 必须近 ≥5 m 才能顶掉旧条目；`Npc_Zora028/029` 一个会话被重 `tracked` 42/34 次（16 槽边界抖动、每次都丢 follow 状态）应不再发生。纯逻辑测试覆盖：新 1 m 更近不顶、已知 10 m 抵住新 8/c 与 9 m、新 4 m 可顶、全选最近。
- **NPCSTEP**：`npc_follow` 的 30%/帧 改为帧率无关 `npc_follow_step(dt) = 1 - 0.7^(dt*60)`（与敌人 `follow_step` 同式；30/60/120 fps 一秒后残差相同，测试断言 60 fps 一步 = 120 fps 两步、30 fps 一步 = 60 fps 两步）。`npc_frame` 自己取 `plat_now_ns` 差值（clamp 0.002–0.1 s）供平滑用。
- **NPCPUT**：去掉 `same`（远端与“已平滑 shown”<2 cm 且朝向近同 → 跳过 `npc_put`）的跳过逻辑，following 每帧都写 `npc_put`。旧判断比较的是 p 与 shown、不是 actor 实际位置；慢速移动时 shown 会收敛到 2 cm 内导致写停，若该 NPC 的 job 未全部经 `npc_reapply`，actor 停住而强制的 Walk/Run AS 继续播 → 正是“原地踏步”的一类可能机理。每帧一次写与 `npc_reapply` 做的事相同、成本可忽略。**注：这是消除一类可能，不等于已证明现场“原地踏步”就是它；仍需 NPCDIAG 实测钉死。**
- **NPCDIAG**：`npcpos`（仅 `SAVAGEWIND_COOP_NPCLOG=1` 或 `coop npc` 时输出，常规日志无额外量）增加 `shown` 位置、`ai on|off`（实际 skip-AI 位）、`body`、owner 的远端 `p/as/age/flags`，用于下一次采样直接区分“远端 p 不动/本地写回未生效力/多端互指”。

### 磁力（承接 00:06 未提交改动，本轮复核并补测试）

- **MAGPROX**：`moving_claim_ok` 移除 `my_d < 2.0 && 更近者` 例外，改为纯函数 `obj_moving_claim_ok(shrine_calm, remote_moving, local_active)`：远端正移动 body 时只有本地主动交互（carry/Stasis/Magnesis/gyro）可拿，旁观者靠近不再抢。依据：旧例外让旁观 follower 用 proximity 抢成更高 gen；持有者因 Magnesis 拒绝 adoption 却保留旧 gen → 两端同时 owner/发不同位姿 → 抽搐（机理推断，无包级证据）。
- **MAGHOLD2 / HOLDREASSERT / STASISCLAIM2**：主动持有（Magnesis / 搬运 / Stasis / gyro）在远端 claim gen ≥ 本地时再抬一代 `gen=max+1`，统一为 `obj_active_keep(local_owner, theirs, remote_gen, local_gen)`（含 16-bit wrap 测试）；避免“持有者旧 gen、对方新 gen”双 owner。
- **MAGSEND**：`struct Obj` 增 `mag` 标志（每帧重算），Magnesis 持有的对象与 Stasis/carry 同列发送优先级（`priority_limit` 内先发、不受 2 s moved 窗口限制），防止在 16 槽对象包里被挤掉导致跟随端样本断流。
- **MAGDIAG**：本地 Magnesis 抓/放时打一行 `magnesis: our rune holds <ptr> (shared object: <name|not in the shared table>) / released`，常规日志仅状态变化时各一行，用于验证 `MagneConnect` `+0x331/+0x318` 偏移与对象匹配（该偏移仍只有代码/注释来源，没有独立反汇编证据）。
- **已知未解边界**：两名玩家同时用 Magnesis/搬运抓住同一物体时，`obj_active_keep` 会让双方 gen 交替 +1（谁都不放），本轮无确定性仲裁（缺 wire 上的 active 标志、协议不动）；仅单方主动持有时成立。上游对象表 80 个的场景已由 VAHWATER2 减轻，未实机复测。

### 验证与产物

- 新增纯逻辑断言：`PASS npc: TTL window, frame-rate independent follow step, keep hysteresis`；`PASS object ownership: active re-assert and no passive claim of a moving remote body`（在 `test_coop_net contact` 内）。
- `Co-op/build_coop.sh` exit 0（日志 `botw-coop-research/build-20261219-npc.log`）；17 个模式（contact flow multi-handover multi-objects rejoin multi multi-guest multi-world multi-world-guest multi-target multi-target-guest multi-dish multi-dish-guest multi-objects-guest events sim sync）全 PASS；`test_coop_crate` exit 0。
- exe SHA-256 `1e55c9ee3a119be8562a1ec1c76d367de80777caa001d15d6f1948f2da60c05d`（0.6.9.1 / protocol 128）；已热替换安装、提交并推送（见提交记录）。
- **未实机验证**：所有 NPC/磁力行为改变；`coop npc`/NPCLOG 需开发模式/环境变量重启才能采样；用户当前进程仍是 23:45 构建 `5be788a0…`，需再退出重开才会加载本构建。

## 69 FRP 流量异常与数据包发送节奏优化（NETSAVE，2026-12-19 04:03；NETSAVE2 修订见 §70）

**用户问题**：`上行 frp 服务器流量消耗非常大，检查数据包要不要优化；如果是联机造成的就优化`；随后补充 `尽量不破坏联机体验`。

**调查结果（确证是联机主力）**：FRP 仪表盘（frps 0.71.1）在 03:53 查询（联机 UDP 代理；本机 `play/savagewind.ini` 的 `coop_host`/`coop_port` 指向该代理；地址、代理名与房间码不在此记录）：
- 全服当日 `totalTrafficIn = 554,784,048 B`，`totalTrafficOut = 1,133,025,230 B`。
- 联机 UDP 代理：`todayTrafficIn = 543,446,572 B`、`todayTrafficOut = 650,871,968 B`，合计 **1,194,318,540 B ≈ 1.19 GB**（查询时代理 offline；`lastStartTime 12-19 01:10:15`、`lastCloseTime 01:12:46`）。该代理一项占全服务器当日入流量的 **98.0%**、出流量的 **57.4%**（第二大出流量为网站代理约 480 MB）。
- 结论：FRP 消耗的大头就是联机游戏流量。**计数口径注意**：这是仪表盘日累计值，且 FRP 进程在 04:02 曾重启/变更状态；把 1.19 GB 精确对应到某一次约 1 小时联机并未做 session 隔离测量，只能说明量级与主因，不能当作固定 GB/小时承诺，也不能把全服出流量都归给联机。
- 优化在同一线协议（protocol 128、线布局完全不变）内做。

**发送端预算（发送线程 50 ms=20 Hz；每包另加 8 B tag）**：
| 包 | 大小（不含 tag） | 旧发送条件 | 每秒每流旧成本（含 tag） |
|---|---|---|---|
| `CoopPacket` 状态 | 1464 | 每个 tick | 29,440 B |
| `CoopEnemyPacket` 敌人/NPC | 32+72×16+48×2=1280 | `ep.count \|\| ep.hour >= 0`（hour 几乎总已知）→ 每 tick，即使 count=0 | 25,760 B |
| `CoopAsTreePacket` 动画树 | 32+256=288 | `local_astree_set && peer_session && ok` → 每 tick，内容多数未变 | 5,920 B |
| `CoopEventPacket` 可靠事件/ACK | 32+124×8=1024 | 有未确认事件每 tick；**收到任何事件后 2 秒内即使 0 条也每 tick 发空 ACK** | 最高 20,640 B |
| `CoopObjPacket` 物理对象 | 32+48×16=800 ×最多 2 | 有归属对象时 | 16,160–32,320 B |
| `CoopPosePacket`/`EnemyPose`/`Fauna`/`Voice` | 232/432/696/192 | 仅布娃娃/濒死/动物集合变化/说话帧 | 事件型 |

旧构建单流常见 80–96 KB/s（不含对象；含对象最多再 +16–32 KB/s）。3 人房按 4 条流（host→2 guests 各一份、2 guests→host 各一份）建模；旧日志 `state packets sent` 60,834 包 / ~2,940 s ≈ 20.7 Hz（含 ASFLUSH），可解释状态包流量。

**修改（`runtime/coop/net_budget.h` 新文件 + `runtime/coop_net.c`，04:03 首版）**：
1. **空敌人包**（`ep_due_for` + `net_enemy_due`）：`count>0` 仍每 tick；`count==0` 时仅在“刚变空”、“hour 变化”和 **1 秒心跳** 时发送（`rest.inc` 读 remote hour 要求 age<5 s，1 s 心跳足够；接收端 `take_remote_enemies` 按 hash 合并、不靠空包清表）。空场景每流从 25,760 B/s 降到约 1,288 B/s（省 ~24.5 KB/s）。host 对额外 guest 各自计状态（按 pid）。
2. **事件 ACK 洪泛**（`WorldLink.ack_next_ns` + `net_event_due`）：`ack_until_ns` 窗口仍为收到事件后 2 秒，但**纯 ACK 包**改为：首次在下一 tick 发出（`ack_next_ns=0`），之后每 500 ms 至多一次（`NET_ACK_EVERY_NS`）；有未确认事件时仍每 tick 全量发送（重传逻辑不变；ACK 丢失触发对方重传，本端收到任何 `count>0` 的重传包都会把 `ack_next_ns` 归零、下一 tick 立即再 ACK，不会死锁）。**无新事件/无重传的安静窗口**内空 ACK 从约 40 包/2 s 降到 ≤5 包/2 s（最高 20.6→2.6 KB/s）；事件频繁或重传时 ACK 会相应增加，不能把 5 包当硬上限。
3. **AS 树包**（`astree_changed`/`astree_sent_ns` + `net_tree_due`，**04:03 首版仅比较 `as[]`/`seq[]`，§70 已改为整结构比较**）：首次改动的发法与其风险见 §70。
4. 未改：状态包 1464 B @20 Hz（最大剩余项）、对象包 800 B、事件/敌人包固定尺寸；未改 `COOP_VERSION`（仍是 128，与现有 0.6.9.1/0.6.9.2 包兼容，仍建议全员用同一构建）。

**预计效果（模型计算，未实机测量；§70 修订为仅“整棵 AS 树不变”时成立）**：单流（不含对象/布娃娃）：静止、无输入/速度/fx 变化且无敌人/未确认事件时，约 34 KB/s（旧 ~82 KB/s，**-58%**）；有移动输入或附近有敌人/NPC 时约 58 KB/s（旧 ~82 KB/s，**-29%**）；对象流量大时降幅按占比缩小。3 人 4 条流的 FRP 总流量按同比例下降；旧版写的 `0.5–0.85 GB/小时` 仅在该、未经实测的假设下成立，不再作为承诺。
**后续可做（未做）**：`CoopObjPacket` 按 `count` 变长（1 个对象 80 B 而非 800 B；需协议变更+接收端支持）；状态包在站立/菜单时按量化比较去重（位置/朝向/速度阈值，带心跳；风险高于本轮，未做）；`CoopFaunaPacket`（696 B，~5/s）仅在集合变化时发；FRP 层传输/压缩配置（属服务器侧，本次未动）。

**验证（04:03 首版）**：`net_budget.h` 断言加入 `tests/test_coop_contact.inc`（`PASS net budget: enemy packet / event ack / AS tree send pacing`）；`build_coop.sh` exit 0；17 个循环 UDP 模式全 PASS；crate PASS。首版 exe SHA-256 `cc5a0789a17f6686a70717c3f86c2c474d753485c8f44f76c50f9eaf04aa6b59`；已安装/提交/推送（`ba653dc`）。**未实机**：需下一次 3 人联机后在 FRP 仪表盘对比 `todayTrafficIn/Out` 与日志 `state packets sent`。

## 70 合并上游 v0.6.9.2 + 学习其经验 + NETSAVE2（保体验修订与 NETSAVE=0 回退，2026-12-19 12:55）

**用户要求**：`尽量不破坏联机体验`；`官方又更新了，记得合并并学习经验`。

### 70.1 合并上游 v0.6.9.2
- `upstream/main`：`abf658b..7f31bd9`，新提交完整 SHA **`7f31bd9b5553abce147d9f6929fae03b977cb42a`**（tag `v0.6.9.2`，2026-12-18 16:39:38 -0300，作者 Jaumjvrs；9 files, +190/-16）。
- 用 `git merge --no-commit --no-ff upstream/main` 合入，保留分支血缘；上游作者与历史保留。`Co-op/VERSION` 升为 **0.6.9.2**，protocol 仍 **128**。
- 上游 changelog：Guardian 在两次射击间改瞄更近玩家且 laser 在受击者本机命中；多拿一个灵魂球；商旅复制过远被删后立即重建导致骑手无马；玩家被误认附近商旅的马为自有马而多出跟随马；伙伴狐狸/山羊复制过远只在一端出现。
- 两处文本冲突及本 fork 语义适配（**保留 fork 既有的 per-origin 奖励路由与 NPCMULTI**）：
  1. `runtime/coop/gate.inc`：ORBNAME 写入 `reward_route()->shrine`（`CompleteTreasure_Dungeon` 后第 17 位起截 15 字符），不重新引入全局 `peer_clear_name`；`Clear_Dungeon` 仍优先取原文的 `reward_route()->shrine`；入口 `orb_enter.name` 比较逻辑不变；`gdt_set_bool` 失败时的 deferred 重放保留。
  2. `runtime/coop/roadnpc.inc`：保留 fork 的 `road_sync_name`（排除 `road_rider`；`road_rider` 在 `social_visual.inc`）与 host 多 guest `road_guest_here` 循环（`for (i = 0; i < n; i++)`，**不能**恢复上游 `i < n && peer_near`）；上游新增 `road_near`（商旅人员 100→90 m、动物 40 m）、`road_retry[32]` 5 s 冷却、`ROADRIDER` 默认不发送无马骑手全部保留；fork 旧局部 `retry[32]` 已删除、统一用上游 `road_retry`。

### 70.2 上游修复的机制与可复用经验（学习）
1. **AVAIMPOS**（`runtime/coop/avatar.inc`）：在 avatar 写 actor matrix 后把 `wpos` 复制到 actor `+0x430` 感知/瞄准位置（Guardian sight check 的 raycast 读它而不是视觉矩阵；否则可能指向 `(0,0,0)`）。默认开，`SAVAGEWIND_COOP_AVAIMPOS=0` 回退。经验：**同步了可见模型不代表 AI/物理查询位置同步**；同一实体有视觉、物理、感知多个位置源，要逐个对齐。
2. **GUARDIANPICK**（`runtime/coop/enemies.inc` + `enemies_frame.inc`）：仅 `Enemy_Guardian_A*`（Stalker 与 rooted Fixed，因 offsets 只在该类核对：eye `+0x15a8`、sight timers `+0x18c0/+0x18c4`、log `+0x14d8`、eye `+0x48/+0x49`）。候选为 fresh、IN_WORLD、同区、非 DIE 的 avatar；最近者胜，60 m 范围、5 m 粘滞、至少保持 6 s、尊重 `tgt_avoid_until`；非 partner 需 `multitarget_on()`；`beam_guardian_aiming()` 为真时不切目标（避免中断 lock-on 导致永不发射）；LOSTAIM 新增 `gaiming` 排除；切换用 `enemy_set_target` 并清 sight timers。开关 `SAVAGEWIND_COOP_GUARDIANPICK=0` 关，日志 `SAVAGEWIND_COOP_GPICKLOG=1`。Scouts/Mini/Skywatcher/Turret 不套用这些 offsets，继续旧 GUARDIANAIM。**风险注记**：函数前注释写 “NOT WORKING YET, so OFF by default (=1: on)”，并记载 12-18 在 Buzzina 的 `Fixed_Moss` 试验目标 `+0xc50` 每次 pick 后归零、未瞄/射 avatar；但调用点实际用默认开的 `env_on`，changelog 又写已修复。本 fork 保留上游默认 on，**不自作主张关闭也不把 release 文案当验证**，见 LEAD-19。经验：同一 class 才能套 offsets；目标选择不能打断射击/锁定状态；注释与代码冲突时以代码为准并列为实机验证项。
3. **ORBNAME**（`gate.inc`）：`CompleteTreasure_DungeonNNN` 可能先于 `Clear_DungeonNNN` 携带 orb；只从 Clear flag 记录神庙名会把本神庙的球误算给另一神庙、再叠加本地奖励。默认开，`SAVAGEWIND_COOP_ORBNAME=0` 回退。经验：**奖励先后顺序与幂等键不能只看最终 flag**，要按最早出现的相关事件/flag 判断归属并去重。
4. **ANIMALNEAR**（`enemies_frame.inc`）：运行时动物复制半径 `Animal_*` 由 100 m 改 45 m（上游实测 fox/goat 约 2 s 被游戏删除、约 30 s 才重试）；默认开，`SAVAGEWIND_COOP_ANIMALNEAR=0` 回退。经验：**复制/重建对象必须落在游戏自身保活距离内**，生产半径与引擎删除半径要对齐。
5. **ROADNEAR / ROADRIDER**（`roadnpc.inc`）：商旅人员复制半径 100→90 m（动物 40 m）；引擎删副本或 spawn 失败记入 `road_retry` 5 s 冷却，避免删除→重建抖动；默认不再让 host 发送没有马的骑手（骑手与坐骑成对）。`SAVAGEWIND_COOP_ROADNEAR=0`/`ROADRIDER=0` 回退（fork 的 `road_sync_name` 已排除骑手，ROADRIDER=0 不保证完整恢复上游旧行为）。经验：**删除/重建循环要有退避**；骑手与 mount 必须作为一组判断/共享生命周期。
6. **HORSEMINE**（`horse.inc`）：未骑乘扫描只发布“本 session 曾实际骑过、actor/id 均相同”的马（`horse_mine` 在 riding 时记录）；不再靠鞍具/3 m 内无 rider 猜。默认开，`SAVAGEWIND_COOP_HORSEMINE=0` 回退。经验：**不要用邻近或外观猜用户实体所有权**，记录实际交互并以 ID 强绑定。
7. 上游各项均带 `SAVAGEWIND_COOP_*=0` 回退开关，便于 A/B 与回滚；新增合成断言与既有 beam/combat 测试覆盖纯逻辑，但不等于真实引擎 AI 已验证。

### 70.3 NETSAVE2：保联机体验的修订（`runtime/coop_net.c`、`net_budget.h`）
- **问题**：04:03 首版 AS 树只以 `as[]`/`seq[]` 判断变化，其他字段变化最多等 500 ms 心跳。`CoopAsTree` 还含 `f[20]`/`normal`/`vel`/`bools`/`str[11]`/`charge`/`combo`/`horse_aim`/`charge_lv`/`fx[18]`/`fx_mask`/`eat`/`eat_seq`/`champ`，影响动画选择/混合与输入、水花/涟漪/尘土效果、蓄力、进食、Champion 技能。延迟这些违反“尽量不破坏联机体验”。生产端 `astree_build` 与 publish 均先 `memset` 整个结构，padding 确定，可安全整结构比较。
- **改法**：
  - `coop_net_set_astree`：整 `CoopAsTree` `memcmp` 判 `whole` → 任意字段变化置 `astree_changed`，正常 tick 发送（20 Hz，和以前一致）；仅 `as/seq` 变化才触发 ASFLUSH 的 `astree_urgent`（不把每帧 vel/fx 抖动也升到 ~60 Hz 的 urgent state/tree/pose）；真正不变（静止/菜单等）时降到 500 ms 心跳。发送后清 dirty 改为整 payload 与当前 `local_astree` 相等（避免清掉发送期间的新变化）。`astree_sent_ns` 仍为全局。
  - 拆分 `tree_ok`/`tree_pace`/`want_tree`，修复首版让 extra guest 的 tree 发送误依赖主 partner session 的边界（extra 用 `tree_ok && tree_pace`，main 用 `send && want_tree`）；`pose_ok`/`send_pose` 保持 main/extra 各自语义。
  - 新增 `SAVAGEWIND_COOP_NETSAVE=0`（`netsave_on()`，进程内缓存，改后需重启）：关闭三项 pace，恢复“空敌人/纯 ACK/未变树每 tick”的旧发送节奏；wire/协议 128 不变；不新增 INI/UI 选项。空敌人 1 s 心跳、ACK-only 500 ms、2 s 窗口、pending 每 tick、状态 20 Hz、非空敌人 20 Hz、对象/pose 均未降低。
  - 修正 `net_budget.h` 注释：删除服务器地址/代理名/端口等私有信息，补充 NETSAVE2 说明。
- **修正后的流量预期（模型，未实测）**：只有**整棵 AS 树完全相同**（完全静止/无输入/无速度或 fx 变化）且附近无敌人/NPC、无未确认事件时，单流才约 34 KB/s（旧 ~82 KB/s，-58%）；只要玩家在移动/采集/战斗导致 f/vel/fx 变化，树仍按 20 Hz 发，约 58 KB/s（-29%）；对象多时降幅更小。原 `0.5–0.85 GB/小时` 只在该静止假设下成立，不再当承诺。需要下一局真实对比仪表盘日计数增量与日志。
- **仍开放的理论边界（未改/未新增专项测试）**：`ep_due_for` 的 per-pid static 状态未建 session key（新 session 空场景最多等 ≤1 s 心跳）；`due` 在发送前推进时钟，发送失败等下一窗口；tree 任一目的地成功即更新全局 clock/清 dirty，无逐 peer 重传；ACK 的 `ack_next_ns` 在 build 阶段推进，实际发送还受 peer/world/`send_light` 门控，可能导致下一次 ACK 比 500 ms 晚；`NETSAVE=0` 仅代码审查未实跑；`CoopAsTreePacket` 的接受阈值等消费侧时效未逐一复测。

### 70.4 过程与教训（本 fork 编译错误）
- merge 后 `tree_ok` 在 extra 段重复定义（原 `:4443` 与新 `:4425`），`pose_ok` 被误删（extra pose 发送 `:4518` 报未声明）。原因是 `grep ... | head` 截断输出后误判变量无后续引用。两次修错后恢复 `pose_ok` 独立声明、`tree_ok`/`send_astree` 拆分；**不得用被 head 截断的 grep 判定变量是否被引用**，出现编译失败先看完整错误再改。

### 70.5 验证、版本与发布状态
- 完整构建 `Co-op/build_coop.sh` exit 0，构建输出 `0.6.9.2, protocol 128`。
- 新 exe SHA-256 **`2a20c89087f6e97373a73d3af64ffd8f39cba429b404507ecdbd0a4dc47b2660`**（`build/coop-dist/Co-op/savagewind.exe`，0.6.9.2 / protocol 128）。
- 测试：新编译 `tests/test_coop_net.c` 17 模式全 PASS（contact 模式含 `PASS net budget: enemy packet / event ack / AS tree send pacing`、beam/combat/reward 等上游合成断言）；`tests/test_coop_crate.c` PASS（CRATE=0）。
- 本轮已完成：源码合入与冲突适配、文档更新、安装到本机 Co-op（保留 `play`/`local`/settings/mods）、需全员换 0.6.9.2 同 SHA 构建、合并提交 `a6223fd` 推送 origin 双分支、交付包更新（其中合并提交 SHA 见 `git log --first-parent -1`）。未实机：GuardianPick 目标获取是否真的瞄准射击（上游注释自相矛盾）、感知位置、灵魂球恰好一份、商旅/动物复制半径与 5 s 重试、玩家马归属、rider 成对、NETSAVE2 在移动场景是否维持 20 Hz 及实际流量下降幅度。全部合成测试通过不等于实机验证。

## 71 合并上游 v0.6.9.3 / v0.6.9.4（#125 / #114 / #124 / #126 / #72 / #144 / ORBCATCH，2026-12-20 12:45，合并提交 7c19bd8）

### 71.1 范围与上游修复

- 用户：“又更新了”，要求合并并学习经验（承接上一轮 `尽量不破坏联机体验`）。上游 `upstream/main` 从 `7f31bd9` 到 `64458a9`（8 commits，30 files +2325/-145，tag `v0.6.9.3`、`v0.6.9.4`）；用 `merge --no-ff` 合入 `codex/coop-contact` 保留上游作者历史，合并提交 **7c19bd8**；`Co-op/VERSION` 升到 **0.6.9.4**，protocol **128** 不变。
- 上游修复（独立于本 fork，直接对应本会话历史问题）：
  - **#125（3+ 玩家崩溃/竞态）**：自 0.6.3 起 2+ 伙伴在屏时每帧泄漏一点 HLE 内存，120fps 约 10 分钟耗尽后关闭；`multi.inc` 把 `multi_in/multi_ctx` 改原子访问、`multi_mine` 改 `_Thread_local`、新增 `multi_foreign()`（`coop.c`，在 astree/nodepos/avatar 的 worker hook 跳过外来线程）；reload 后未用的 avatar context 现在 `bmod_release()` hn 节点并保留不可释放的 HLE 句柄（chem/bolt/fik/wbinds/glide/mg/mag/...），取代 fork 原先 hn_keep/chemfx_keep 的临时保护；`coop_net.c` 的 relay（AS tree/pose）改为释放 mutex 后再 `coop_sendto`，消除网络线程锁内发包阻塞。
  - **#114（神兽加入/地图点）**：在神兽内的玩家向所有已连接玩家发 `Location_Remains<Beast>` 与 `Enter_Remains<Beast>`（加入时与新玩家加入时），不依赖 Shared progression / Shared cutscenes；`sharedinv.inc` 的 `sinv_loc_peer`/`sinv_loc_frame` 对神兽地图点放行，并在死亡 reload 用 `session_beast_loc` 恢复（`reloadsync_apply`）。
  - **#124（神兽 Boss 缺失/黑屏）**：`beast_catchup_frame` 跟踪同神兽的全部远端玩家（不只主 partner），新玩家加入重置 3 轮 catch-up，并新增 `IsGet_App_<Beast>Relic`；`beast_join` 被拒时 500ms 后重试而非永久丢弃；`castle_enemy_radius` 对全部 `Enemy_SiteBoss_*` 用 250m（含四神兽）。
  - **#126 SAVEGUARD**：`hostsave.inc` 新增 `coop_save_busy()`（BOTW GameSaveMgr/SaveMgr 正在保存/读档，15s cap）；gate/sharedinv/memories/beast 等在保存期间延后 out-of-band GDT 写入；savestuck 增加 gdt c18/saveProhib 与线程转储。
  - **#72 / #31（神社计数）**：只统计本体 120 个 `Dungeon000..119`（排除 DLC 120..135）；离开神龛后立即（1s 节流）修复 `DungeonClearCounter`/king 旗标；`runtime/coop.c` 非联机/单独读档时也调用 `shrine_count_frame`。
  - **#144 / #31（奖励幂等/灵魂球）**：`world_event` 对**任意**已在本地为 1 的 flag 不再发物品（覆盖 hashid==0 的剧情/任务，如 Water_Relic_ArmorSend 双卓拉服；`FARQUEST` 分支被通用检查取代删除）；`ORBNAME` 遇 `CompleteTreasure_DungeonNNN` 时额外检查 `Clear_<name>` 是否已开（`RewardRoute.clear_done`），已在本地清过则跳过宝珠；神龛内 `orb_wait` 同神龛最多 1 个宝珠；`world_frame` 增加 `orb_enter` 在事件前的种子读数与 `preserve_orb`（宝珠不被误记到刚结束剧情 flag 的 pouch 差值）；`menu_share` 增加事件期 `dedup_event`/`had` 以扣除本地场景自己给的同一奖励；`CHESTOWNFLAG` 在 `chest_mine_pouch` 先发仍在开着的剧情 flag、让箱子物品留在箱子（`acq_send` 顺序）；`world_flag_priority`/`world_flag_open_acq` 按优先级保留同 tick 的奖励 flag，`acq_allows_item` 只允许 `Clear_Dungeon*` 携带 `Obj_DungeonClearSeal`。
  - **ORBCATCH（#31 后续）**：新 `runtime/coop/orbcatch.inc`（含于 gate.inc）：记录 Shared progression 补开但未随带宝珠的神龛（`Clear_DungeonNNN`，不含 `Clear_Remains` 兽），本地已得该神龛宝珠则取消；5s 静默后结算，`Orbs = shrines - paid`，`paid` 为同批补开时同步升到伙伴水平的心/精力所花 4 颗/步（兽的心脏容器不计）；`sharedinv.inc` 在应用升级时 `orbcatch_upgrade`，应用循环中 `orbcatch_take` 补发；`SAVAGEWIND_COOP_ORBCATCH=0` 关闭。
  - **Yiga #135/#136**：`enemies.inc` 记录 reveal unit/state/dying 检查（`PROC_STATE==3`、`+0x178<0`、unit detached）；`enemies_frame.inc` 删除/跳过被 reveal 持有的 Yiga；`commands.inc` 重置 yigarep。
  - **0.6.9.2 既有内容**：Guardian 改瞄更近玩家、AVAIMPOS、商旅/马/动物半径与 HORSEMINE、ORBNAME（已在上一轮合入）继续有效。

### 71.2 冲突与语义适配（保留 fork 行为）

- `gate.inc`：
  - 保留 fork 的 per-origin `reward_route()`（`pending_routes.inc` 新增 `clear_done` 字段），不引入上游全局 `peer_world_taken/chest/map`、`peer_clear_name/peer_clear_done_before`、`peer_ev_*` 或 `peer_ev_*` 保存/恢复；`world_event_from` 保持 `reward_route()` 按 origin 独立。
  - ORBNAME/CompleteTreasure 写 `reward_route()->shrine` 并设置 `reward_route()->clear_done`；宝珠接收用 `reward_route()->shrine`/`clear_done`；`orb_wait` 采纳上游“同祠最多 1 颗”及 `had` 语义，保留 fork 的 `orb_due`/`retry_ns` 重试逻辑。
  - `menushare` 采用上游 `dedup_event/had` 与新 `menu_share_push` 签名（chest/map 来自 reward route）；`world_event` 采用上游通用“flag 已为 1”幂等检查与 `already %s here` 日志，删除被取代的 FARQUEST 独立分支（QUESTBUSY 保留）；保留 fork 的 `gdt_set_bool` 失败 defer + `world_pend_add_ex`。
  - `world_frame` 合并 fork 的 RUPEE_SHARE `stand_pending/scene_recent` 与上游 `prev_orbs/preserve_orb`；`orb_enter` seeding 自动并入；保留 fork 的 `world_pend_frame`/RECON/plateau 逻辑。
  - `world_flag_open_acq`（上游新增）在 flag-only 分支额外调用 `recon_note_local(&w, NULL, 0)`，让 host 的 RECON journal 也记录被降级为纯 flag 的奖励。
- `beast.inc`：合并 fork 的 **BEASTLATE**（host 在 MainField 也可向神兽内的晚到队友发进度，11 类 flag：terminals 0..4、Access_AllTerminal、Die_PGanon、Clear_Remains、IsGet_App_Relic、Enter_Remains、Appear_PGanon（仅本地 Boss 未死））与上游 **#114/#124** 公告、全同区 peers 追踪、新玩家加入重置轮次、三轮 catch-up；统一用 `target` 区域、`peers_here` 掩码和 `rounds` 控制；保留上游 `beast_join` 重试/暂停/spawn_hold/保存保护。
- `story.inc`：保留 fork 的 **STORYGUARD** 策略（只共享外层为共享 `Demo*`/`SDemo_*` 或对白 `Npc_*` 中被调用的过场；`Water_Relic`/`RinelMt` 等 quest flow 的内层 Demo 保持本地，避免 Lynel 过场全员冻结）；采纳上游 solo 检查同时比对 `of` 与 `oe`（清除只在 entry 出现的 ClearRemains 等）。fork 的 `story_started` 无 `Cpu *c` 参数（已移除上游阻塞式 `story_hold`），将上游新增调用改回 5 参。
- `multi.inc`：`MULTI_SWAP` 取并集，保留 fork 的 `gearsnd_h/actsnd_h/snd_step_map/astree_noshield` 并加入上游 `gearlag`；休眠重置采用上游形式（`bmod_release` hn 节点 + 保留 chem/bolt/fik/wbinds 等 HLE 句柄 + `*m = multi_pristine`），删除 fork 的 hn_keep/chemfx_keep 兼容块；原子字段/线程保护自动并入。
- `commands.inc`：保留 fork 的 `progress_room_reset()`/recon/beam/kill 清理块，追加 `share_boot_reset()`；上游 `wb5_mem/gearsnd_h/actsnd_h` 与 yigarep 清理自动并入。
- `build_coop.sh`：保留 fork 从 `COOP_VERSION` 动态读取 `PROTOCOL`（不采用上游硬编码 `PROTOCOL=128`，避免今后再次漂移）；复制列表取并集（fork 的 `launcher_common.ps1`/`setup_coop.ps1` + 上游的 `look_clips.py`/`armor_dye.py`）。
- **事件号 58 冲突修复**：fork `kill_probe.h` 使用 `COOP_EV_KILL_QUERY=58`/`KILL_CONFIRM=59`，而 fork `coop_net.h` 的 RUPEE_SHARE 也用 58；本次把 `COOP_EV_RUPEE_SHARE` 改为 **63**（60 PLATEAU、61 STRIKE、62 FLIGHT 已占用；RUPEE_SHARE 默认关闭）。protocol 仍 128，无 wire 布局变化。
- **上游新测试适配 fork**（只为让 fork 头/桩可编译，不改断言）：`tests/test_coop_beast.c`、`test_coop_shrine_korok.c` 删去与 fork `coop_net.h` 重复的本地 `EvWorld` typedef（同为 116B，字段序不同但仅按名访问）；`tests/test_coop_share_idempotency.c` 增加 fork gate.inc 依赖桩（Enemy.spawned/strike、StrikeTrack、reload_guard、flight_in/flight_take/enemy_area、fardead_hash/n、revive_streak、hostsave_owns_lock、korok_hold_reset、story_reset_room、coop_net_player_session/my_id/dish_session/send_grant、tp_poke），并让 `coop_net_send_grant` stub 记录 EV_WORLD/EV_ITEM 以便测试的 `sent_ev_n` 计数与上游一致。

### 71.3 学习到的经验

1. **3+ 玩家长时间崩溃/卡顿要查每帧小泄漏与跨线程共享**：#125 的 HLE 每帧泄漏在 120fps 约 10 分钟耗尽，与之前“3 人神兽内打完 Boss 后异常/卡顿”的报告高度相关；dormant context 重置要 `bmod_release` 节点并保留不可释放的 HLE 句柄；网络 relay 不要持锁 send。
2. **奖励幂等不止“箱子/神庙”：任何 flag 已开就不能再发物品**：#144 将检查推广到无 hashid 的剧情/任务（双卓拉服）；奖励发送方同 tick 多 flag 时按优先级保留主奖励（`world_flag_priority`），物品只允许绑定正确来源（`acq_allows_item`）。
3. **先到的是 CompleteTreasure，不一定是 Clear**：宝珠归属必须结合两者；神龛内暂存与离开时 balance（`orb_due`）+ 上游同祠去重/ORBCATCH 扣已付心/精力，避免重复或漏发。
4. **Shared progression 补开内容要补齐其附带奖励**：ORBCATCH 是状态差额补偿而非广播重放；账要扣掉已花掉的宝珠，5s 静默窗口内收到的自有宝珠可撤销补发。
5. **存档期间不要旁路写 GDT**：SAVEGUARD 把 co-op 写入推迟到游戏保存/读档完成，避免存档与进度共享竞争（#126）。
6. **神兽/地图/Boss 流程要独立于 Shared 选项、覆盖 3+ 玩家并可重试**：#114/#124 的公告、全 peers catch-up、失败 500ms 重试。
7. **实体生命周期尊重引擎**：被 reveal action 持有的 Yiga 不可删除；复制距离须在引擎保活半径内、被删/失败要退避；骑手与坐骑成对；马所有权靠真实骑乘记录。

### 71.4 验证与边界（仅离线）

- 完整构建 exit 0（无 error），输出 0.6.9.4 / protocol 128；exe SHA-256 `2c8f4bec9f1d000eefa3a3bdf61c79b61e3a4986a04c041ad194c26980e8c9e2`。
- `tests/test_coop_net.c` 17 模式全 PASS（含 net budget、上游 beam/combat/reward/crates/scenes 等合成断言）；`test_coop_crate` PASS。
- 上游 CI 新增测试在本 fork 上全 PASS：`test_coop_downed`、`test_coop_downed_die`、`test_coop_multi`、`test_coop_beast`（含 #114/#124 公告与 retry、solo entry 检查）、`test_coop_yiga_reload`、`test_coop_shrine_korok`、`test_coop_share_idempotency`、`test_coop_orbcatch`。
- **已知 FAIL**：`tests/test_coop_guardian.c` 第 304 行 `assert(!beam_guardian_aiming(1001u))`（LEAD-13 既有契约差异：fork `beam_shot_send` 设 `foe->beam_launch_ns=now` 保留 550ms beam recovery 锁，上游测试期望 shot 后立即释放）；本轮未改行为、未改断言。
- 首次构建因 fork `story_started` 为 5 参而上游调用改 6 参报 `too many arguments`；按 fork 签名修正并重编成功（非功能 bug）。
- **未实机**：3+ 玩家长时间稳定（#125 HLE/relay）、神兽地图点/加入/Boss 重现（#114/#124）、Yiga、保存保护、神社计数、奖励幂等/宝珠补发（#144/#68）、ORBCATCH。无多人回归，无 FRP 流量对照（NETSAVE2 见 §70/LEAD-18）。

## 72 v0.6.9.4 合并后深度审计与修复（AUDIT-694，2026-12-20 13:45）

### 72.1 触发与范围
- 用户（合并后）：“再认真检查一下用别的bug，别像上次那样出现那么严重的问题” → 对 HEAD 3de5307（v0.6.9.4 合并完成态）做三路只读审计 + 人工复核：①奖励/保存/神兽（per-origin reward_route、ORBCATCH、SAVEGUARD、BEASTLATE）；②事件号/分发/网络与 NETSAVE2；③多玩家 HLE/线程/GuardianPick。
- 审计未发现必然 P0（越界/死锁/悬空 guest 指针证据），但确认了合并适配回归与高风险默认值，已修复并补回归测试。只读审计没有改代码；修复在本轮实现，见 72.2。

### 72.2 已修问题（本轮代码）
1. **共享宝箱/任务卢比双发（P1，合并回归，严重经济 bug）**：`gate.inc acq_send()` 既把钱包碎片放进 grant（`acq.n = coop_grant_wallet(acq.items, acq.n, acq.rupees)`），又保留了上游 0.6.9.4 的独立 `EV_ITEM` 卢比循环 → 接收端两份都入账（100→200）。`FOUNDRUPEES` 默认开，任何带钱包增量的共享旗标都会触发。修复：删除独立循环，仅保留日志；钱包碎片只随 grant 发送（也进入 RECON journal）。新增 `tests/test_coop_share_idempotency.c` A5：`acq_send(rupees=2500)` 只产生 3 个 `CurrentRupee` 碎片且总和 2500；修复前为 6 个/5000。
2. **GUARDIANPICK 默认值（P1，体验风险）**：上游 `guardian_pick` 函数头注释明确 `NOT WORKING YET, so OFF by default`，记录 12-18 在 Fixed_Moss 上目标 `+0xc50` 0.4s 内归零、不瞄/不射 avatar；但调用点用 `env_on()` 实际默认 ON，且 `git log -S GUARDIANPICK` 显示注释/代码自 7f31bd9 后没有后续修复提交。fork 改为**显式 opt-in**（`SAVAGEWIND_COOP_GUARDIANPICK=1` 才启用），默认回到既有 `GUARDIANAIM`（Guardian 不中途改目标、只瞄本机 Link）。保留上游代码与 LEAD-19 实机验证项。
3. **休眠 extra avatar 重置漏保存 fork 句柄（P1，HLE 泄漏）**：`multi.inc` 的休眠清理块保存/恢复了一长串 HLE 缓冲，但遗漏 `MULTI_SWAP` 中 fork 自有的 `gearsnd_h`/`actsnd_h`（`avatarsnd.inc` 的 `hle_alloc(0x20)` 句柄）。每次 extra 玩家离场/超 300m 被 park 并再次重建都会重新分配、旧句柄无法回收。修复：保存并在 `*m = multi_pristine` 后恢复两者。
4. **房间/会话重置漏新上游状态（P1）**：`gate.inc progress_room_reset()` 未清 `orbcatch`（`orbcatch_drop` 故意不清 `got[]`，只有 `orbcatch_reset` 清）、`session_beast_loc`、`menu_share_q`。跨房间/换主机/换存档会把旧房间的待补宝珠/已得宝珠标记/神兽地图恢复位带入下一房间。修复：增加 `orbcatch_reset()`、`session_beast_loc = 0`、`memset(menu_share_q, 0, ...)`。新增 A6 断言（修复前 orbcatch 残留）。说明：该 reset 的触发条件仍是网络 session 变化（`coop_net_dish_session(0)` 的 `ours`/`host`）；同一房间内的读档/死亡重载故意保留 `world_pend`/`orb_wait` 等待重试（原有设计），host 同一会话内手动换存档不会重置，列为已知边界。
5. **BEASTLATE 多神兽并发（P2，影响 3+ 玩家）**：原 `beast_catchup_frame` 只有单个 `sent_area/rounds/next_ns`；host 在 MainField 且有多个神兽进度、不同 guest 分别在多个神兽时，只服务编号最小的一个，其余永远不发。改为每个神兽独立 area/peers/rounds/next_ns 状态与 `beast_catchup_send` helper；并在 catch-up 增加 `Location_Remains<Beast>`（s32 地图标记，同 #114 公告，不经 bool 检查）。`tests/test_coop_beast.c` 新增 `test_beast_late_two_beasts`，并将 stub `coop_net_world_players` 改为返回 `fake_peers_mask`（原 stub 恒 0，导致 BEASTLATE 路径不可测）；修复前仅 Water 收到、Fire 缺失。
6. **#126 SAVEGUARD 覆盖 fork 延迟写入（P2）**：`world_pend_frame`（重放 EV_WORLD→GDT 写）、`orb_wait` 结算（写 pouch）、`korok_hold_frame`（重放）在 `coop_save_busy()` 期间仍执行；现在三处都等待保存结束（`world_pend` 不消耗 force tries）。
7. **加固**：`COOP_EV_RUPEE_SHARE==63` 增加 `_Static_assert` 不与 KILL_QUERY/KILL_CONFIRM(58/59) 冲突且 ≤0xff；接收 RUPEE_SHARE 要求 `pad==0`；修正 `coop_net.h` 过时 “protocol 126 unchanged” 注释。

### 72.3 审计确认但未改/需实机或后续
- **test_coop_guardian.c:304 仍失败**（LEAD-13，既有 550ms beam recovery 锁 vs 上游立释放契约）；未改语义/断言。GuardianPick 默认关闭后该锁仍被 `firing`/LOSTAIM 使用。
- **bmod 节点池**默认仍关（`SAVAGEWIND_COOP_BMODREUSE=0`）：`bmod_release` 在 park/重建周期会丢弃节点（估算每次约 101×0x140≈32KiB）而非复用；pool 开启的注释记载过可把仍在活动 actor modifier list 的节点复用导致二次挂链的严重风险，缺实机证据前不默认开启；列为残余泄漏风险，需在 4 人远距离进出场景观察 `bmod: ... allocated/reused/released` 与 HLE 水位。
- **multi worker TOCTOU**（`multi_in`/`multi_ctx` 原子与普通读混用、`multi_col_near` 普通读）：审计未证明可导致崩溃/越界（字段定长），列为并发加固项。
- **protocol 128 与上游相同**：fork 专用事件 56–63（RECON/KILL/PLATEAU/STRIKE/FLIGHT/RUPEE_SHARE）在同版本上游构建中会被忽略，且未来上游若分配 56–63 会撞号；全员必须使用同一 fork 构建/SHA，不能只对 protocol 版本。
- **低概率/上游同源**：`ORBNAME=0` 时 ORBCATCH 可能与 ORBWAIT 双发宝珠（默认 ORBNAME 开不触发）；`Appear_PGanon*` 进入 RECON journal 后非本神兽玩家重放 8 次无效重试（日志噪声）；`BEASTLATE` host 自身没有 `Location_Remains` 标记时设置是否一致待实机；`GuardianPick` 需 RE 真实目标获取后再评审默认开；保存期间 `gate_frame` 其他 fork 子函数（如 `tower_late_frame`/`shrine_door_check_frame` 等）未全部加 `coop_save_busy`，与上游同构，如再遇保存竞争继续审计。

### 72.4 验证（仅离线）
- 全量发布构建 exit 0：`0.6.9.4 / protocol 128`，exe SHA-256 `91abc0f203221a1ca63a41a8695407791bd0605bd1762aa8c7a447c3bcb742c1`（`build/coop-dist/Co-op/savagewind.exe`；日志 `botw-coop-research/build-20261220-audit.log`）。
- 17 网络模式（contact … sync）`NET_ALL_OK=1`；`test_coop_crate` `CRATE=0`；`test_coop_downed/downed_die/multi/beast/yiga_reload/shrine_korok/share_idempotency/orbcatch` 全 PASS（新增 A5/A6、test_beast_late_two_beasts）。
- `test_coop_guardian` 仅剩已知 line 304 失败（LEAD-13）。
- **未实机**：没有多人联机验证；卢比只入账一次、GuardianPick 默认关、多神兽 catch-up、房间重置、保存等待仍需 3–4 人验收。

## 73 上游 v0.6.9.5 合并与合并后审计（FARSHARE / FARARROW / AUDIT-695，2026-12-20 22:02）

- 合并 `upstream/main` 区间 `7f31bd9..64458a9`（v0.6.9.5，tag 对应提交 **f3823dd**，作者 Jaumjvrs）；merge commit **495ba57**，应用 **0.6.9.5 / protocol 128**，exe SHA-256 `67bc3c0848547d7737322df9078bcfc1a074f66ed352b8d3510e669b041ab396`（`build/coop-dist/Co-op/savagewind.exe`）。保留上游提交血缘，merge 而非 cherry-pick。
- 上游 patch 8 文件 +163/-41：`runtime/coop_net.c`（FARSHARE，敌人分包重构为 `pack_local`/`pack_relayed`）、`runtime/coop/looks.inc`（FARARROW，远距队友箭头）、`tests/test_coop_farhost.inc` 新增、`tests/test_coop_net.c`（`multi-farhost` + `multi*` 模式 `SAVAGEWIND_COOP_MTU=0`）、`Co-op/CHANGELOG.md`/`COOP-HOWTO.md`/`VERSION`、`.github/workflows/coop-tests.yml`。

### 73.1 上游 #145 修复内容与学习点
1. **FARSHARE（3+ 玩家、host 远离两名 guest 同打一处敌人）**：旧行为下 host 自己附近的村民/动物等无关条目占满 16 槽 enemy 包，两名 guest 互相听不到谁在跑同一敌人，于是**两人都运行**；另外 host 曾打过的敌人只剩 damage 条目、无 owner/LOADED，发给 guest 后同样两边各跑一份。上游新逻辑（`farshare_on()` 默认开，`SAVAGEWIND_COOP_FARSHARE=0` 关）：
   - `pack_local`/`pack_relayed` 拆开：`build_enemies_for` 先发 g 已加载的本地条目、再发 g 已加载的其他 guest 报告条目（pass 0），然后其余（pass 1/2）。
   - `shared_by_guests(g, hash, now)`：g 与另一 guest 都加载该敌人时，host 本地仅剩 damage 的条目会按 `relay_owner` 补上 `LOADED|GUEST_RUNS`（属于 g）或 `LOADED`+`relay_pos`（别人跑、g 跟随），避免“damage-only 无 owner”导致双跑。
   - 学习点：**固定 16 条包是共享资源**，多人分身时优先传“所有权/谁在跑”的信号，而不是 host 附近无关条目；**只有 damage 的残缺条目必须补全归属**，否则接收端只能按“host 没有”处理并自己跑一份；排障要按 (host 位置, guest 数量, 敌人数, 是否 host 曾打过) 分类复现。
2. **FARARROW（伙伴箭头覆盖所有队友）**：`rav[]` 只保存本端已创建 avatar 的玩家，额外玩家只在 `MULTI_KEEP_M` 内才建 avatar，导致约 250–300m 外的队友没有箭头（host 只给一个队友画）。新增 `looks_far_players()`（`SAVAGEWIND_COOP_FARARROW=0` 关）：对 `coop_net_players(3.0)` 中未出现在 `rav[]` 的玩家，每帧用发送状态填临时 `RemoteAv`（无 actor、无名牌/遮挡），仅用于从 `rs.pos` 画屏内/屏幕边缘箭头。学习点：**UI/箭头列表不能只从渲染模型保活列表派生**；“可见 actor 集合”和“已收到状态的在线玩家集合”要分开建模，无 actor 条目不可流入 raycast/名牌/骨骼等需要 actor 的路径。
3. **FARARROW 审计低优先级缺口（上游同源、未修）**：`looks_far_players` 的 far 条目 `actor=0`，`in_tag_frustum_ok()` 要求 `ra->actor`，因此当 `SAVAGEWIND_COOP_ARROWONSCREEN=0`（旧规则）且 `coop_arrow_head=1` 时，屏幕内 ≤15m 的无 actor 队友不会得到任何箭头（默认 `ARROWONSCREEN=1` 的 `onscreen_mark` 正常）；仅影响该非默认组合。

### 73.2 合并冲突与测试适配
- 唯一冲突：`runtime/coop_net.c`（fork 的 `build_enemies_for` 槽位保留/`merge_damage` 与上游拆分函数冲突）。合并保留 fork 的 `merge_damage`/`ENEMYPICK` 顺序和上游 FARSHARE 分支，最终函数为 fork 版 `pack_local`/`pack_relayed`（带 `cap` 参数）。
- `tests/test_coop_farhost.inc`：fork 的 `relay_owner` 要求 view ready（`COOP_FLAG_IN_WORLD`），上游测试未置该位；给测试 fake guest 的 `views[g].st.flags` 补 `COOP_FLAG_IN_WORLD`（只改测试夹具，不改断言；生产代码随后增加 not-ready 回退，见 73.3）。
- `tests/test_coop_net.c`：上游 `main()` 对 `multi*` 模式自动 `SAVAGEWIND_COOP_MTU=0` 与 fork 的分片测试适配自动合并；`events` 模式原断言 `relayed.e[0].hash==12345` 依赖旧顺序，改为按 hash 查找（AUDIT-695 调整了 spawned 与本地 fresh 的优先级顺序）。

### 73.3 合并后审计（AUDIT-695）：确认并修复的缺陷
1. **P0 `pick` 模式 `stage_limit` 截断 g 已加载条目（fork 回归/既有 ENEMYRESERVE 缺陷，直接破坏 #145）**：fork 原 `new_reserve=min(fresh,4); stage_limit=16-new_reserve`，并把 `stage_limit` 作为 `pack_local(pass0)`（g 已加载的 host 本地条目）和 `pack_relayed(pass0)` 的 cap；当 g 已加载条目超过 12 时第 13 条起被丢弃，g 的包缺条目/无 `LOADED` → guest 认为 host 不跑该敌人 → **双跑**。子代理探针：合并初版 `foes=13/16` 仅 12/13、12/16；三人同区 host 本地 40 条时 g1 缺 4 条已加载 host 条目；上游 f3823dd 同探针 13/13、16/16。**修复**：所有 `pick` 包 cap 一律 `COOP_ENEMY_MAX=16`，不再为“4 槽 reserve”截断 g 已加载条目；ENEMYRESERVE 仅剩“高优先级条目填不满 16 时的剩余槽位自然留给 host-local fresh”。回归：`farhost_case` 13/16 foes、`farhost_local_known`（16/16 已加载 host 条目到达且无 `GUEST_RUNS`）。
2. **P1 其他 guest 的 run-time SPAWNED 敌人被 host-local fresh 挤掉（上游同源顺序缺陷，fork 合并后更易触发）**：原 pick 顺序 `local0 → relay0 → local1(fresh, cap16) → relay1(spawned, cap≤16) → relay2`；host 本地未加载条目≥4 时 `local1` 直接填满，`relay1` 的 spawned 条目永远发不到 g，g 看不到另一 guest 生成的敌人。**修复**：pick 顺序改为 `local0 → relay0 → relay1(spawned) → local1(fresh) → relay2(damage)`，全部 cap 16；非 pick 顺序不变。回归：`farhost_spawn_prio`（host 20 条 fresh 时 g2 的 spawned 仍进 g1 包）。代价：host-local fresh 条目不再保证 4 槽，16 槽被更高优先级占满时等待；优先保证“不要双跑/生成敌人可见”。
3. **P2 无 ready view 时 `relay_owner` 返回 -1 → FARSHARE/relayed 条目不带 owner，两边都跑**：fork 的 `relay_owner` 要求 `views[L]` 新鲜且 `coop_enemy_player_ready`；两 guest 都死亡/过场/状态丢包 >3s 时返回 -1，FARSHARE 分支不设 `LOADED`/`GUEST_RUNS`。**修复**：`relay_owner` 在无 ready 候选时回退——保留当前 owner（若仍 loaded），否则选第一个 `link_on&&link_loaded` 的 guest；不会给未加载的敌人分配 owner。回归：`farhost_noready`（views 无 `IN_WORLD`，3/3 仍一人 run 一人 follow）。
4. **FARARROW stale 去重缺口（低，已改）**：`looks_far_players` 无条件把 `rav[]` 中所有 pid 从 `live` 清掉，但 `rav_update` 的 fresh 阈值是 1s，而 far 列表是 3s；1–3s 抖动时 `rav` 行因 `fresh=false` 被外层跳过、far 列表又不含该 pid → 箭头/名牌窗口断档。**修复**：仅对 `rav[i].fresh` 的条目去重，让 stale 窗口由发送位置的 far 条目兜底。无 looks.inc 单测；仅全量构建编译验证。
5. **未修/残余设计限制**：
   - 上游同源 P3：guest→host 每包最多 16 条，guest 本地 >16 个已加载敌人时，host `wl` 对未进前 16 的条目 `heard` 3s 过期 → `shared_by_guests`/`pack_relayed` 不再认识它们，FARSHARE 可能失效；彻底修需协议/排序扩围（当前 protocol 128 不改布局），记 LEAD-22。
   - `farshare_on()==0` 只关 host-local damage-only 的 FARSHARE 分支；fork 的 relayed pass0 提前顺序不回到上游旧序（与 fork 0.6.9.4 前行为一致）。
   - `test_coop_guardian.c:304` 仍失败（LEAD-13 既有 550ms beam recovery 契约，未改断言/行为）。

### 73.4 验证（仅离线）
- 完整构建 exit 0（0.6.9.5 / protocol 128，无 `error:`），exe SHA-256 `67bc3c0848547d7737322df9078bcfc1a074f66ed352b8d3510e669b041ab396`；日志 `E:/肥鱼不乐园/botw-coop-research/build-20261220-v695.log`（已知 warning：`relay_skipped` 未使用、`near_margin` 未使用等既有告警，非本轮新增）。
- 网络测试 18 模式（原 17 + `multi-farhost`）`NET_ALL_OK=1`；`test_coop_crate` `CRATE=0`；独立测试 `downed/downed_die/multi/beast/yiga_reload/shrine_korok/share_idempotency/orbcatch` 全部 PASS；`test_coop_guardian` 仅 line 304 已知失败。
- `multi-farhost` 新增覆盖：12/13/16 foes、host_hurt 13 foes、host 已加载 16/16 条、spawn 优先、无 ready view 归属回退。
- **未实机**：没有 3–4 人真实联机验收 FARSHARE、FARARROW、FARARROW=0、AUDIT-695 优先级；FARARROW 无合成单测（`looks.inc` 不在网络测试 TU）；不声称此前黑屏/物理抽搐/流量问题已实机解决。

## 74 武器轮盘误判“掉落”与陨石杖火球不可见（MENUDROP2，2026-12-21 00:26）

### 74.1 用户反馈与现场
- 2026-12-21 00:05 用户反馈两条：陨石杖火球看不到；玩家的武器有的时候会被莫名其妙丢出来。当时本机是 player 1（guest），另 2 人在线；运行进程 33124 于 22:09:26 启动，加载磁盘 22:02 的 0.6.9.5 构建 `67bc3c08…`（不是旧进程）。
- 活日志 `E:/Games/The Legend of Zelda Breath of the Wild v0.7.0/Co-op/play/savagewind.log` 里的武器轮盘假掉落：
  - `:21740` 附近 `liveworld: weapon wheel open: the world keeps running` / `tree: game paused (menu)`；`:21753` `drops: Weapon_Spear_050 dropped from the menu while it is open (actor ..., the one Link held, 0.7 m from us, 0.61 m from a bone) ... shown to the other player now`；`:21754` 已告诉对方；`:21763` 菜单关闭；`:21808` `our Weapon_Spear_050 ... never left the pouch: not a drop`；`:21809` `vanished here: told the other game`。整个过程中背包没有减少：**这是假掉落**，队友屏幕会看到一把被丢出/落下的武器复制品然后突然消失。
  - `:22936` 第二次同类事件（同样的 `Weapon_Spear_050`，`the one Link held`，0.7 m / 0.61 m 骨骼），`:22937` told，`:22995/22996` 菜单关闭并 came to rest，`:23157` 又 came to rest，`:23166` vanished here。
  - 对照真实菜单掉落：`:48896` 1.6 m / 1.57 m、`:82426` 3.5 m / 3.40 m、`:83363` 1.6 m / 1.49 m、`:84039` 1.9 m / 2.05 m，之后都由 pouch 变化确认。
- 机制：`drops_menu_watch` 对任何 `local_paused()` 菜单都启动扫描；打开武器轮盘时游戏把在手的武器 actor 摆到离 Link 约 0.7 m、离最近骨骼约 0.61 m（轮盘姿势），而旧 `menu_seen` 仅拒绝水平距离 <0.7 m、`was_held` 骨骼距离 <`GEAR_NEAR_M`（0.6 m），于是 0.7/0.61 m 被判为菜单掉落并广播；菜单关闭后 pouch 没减少，drop 又在 actor 替换/消失时撤回。**这是“武器莫名其妙丢出来”的可复现假掉落路径**（仅本端日志证明来源；队友屏幕观感仍需对方日志/录像证实）。

### 74.2 修复（MENUDROP2）
- `runtime/coop/drops.inc` 的 `drops_menu_watch`：`g_site.pause_state & 0x04u`（武器轮盘位，见 `liveworld.inc` 的 `LW_UI_BITS`）时把 `paused` 视为 false，不把轮盘当掉落菜单扫描（轮盘里没有丢弃操作，且会移动在手武器 actor）。
- `runtime/coop/sync_policy.h` 新增 `drop_menu_shape_ok(dx, dz, bone_dist, was_held)`：要求水平距离 >=1.2 m 且骨骼距离 >=1.0 m（曾被持有的装备）/ >=0.8 m（新出现的 actor）。`menu_seen` 改用该 helper，保留上界 `DROP_NEAR_M=4.0 m`。
- 真实菜单掉落 1.6–3.5 m / >=1.49 m 全部通过；0.7 m / 0.61 m 的轮盘姿势被拒绝。若真实掉落贴墙而落在 1.2 m 内被漏过，菜单关闭后现有 pouch 变化 → `left our Link` / "looking for it on the ground" 兜底仍会分享。
- 测试（`tests/test_coop_contact.inc`）：新增断言覆盖轮盘 0.7/0.61 拒绝、4 个实测真实菜单掉落点接受、1.2 m / 1.0 m 边界与 0.8 m 新 actor 边界；contact 输出 `PASS drops: weapon-wheel pose and real menu-drop shapes separated`。

### 74.3 陨石杖火球不可见：原因定位，未修
- 玩家法杖弹丸是 ActorInfo 的 Bullet actor `FireRodLv1Fire / FireRodLv2Fire / FireRodLv2FireChild`（elink `FlameBallLv2`，slink `FlameBall`），**没有 bfres/mainModel**，是纯特效 actor；同族 `IceRodLv1Ice/IceRodLv2Ice`、`ThunderRodLv1Thunder/ThunderRodLv2Thunder`。
- `runtime/coop/shots.inc` 只跟踪“靠近本端正在跑的敌人 5 m 内的敌方弹丸”（`shot_foe`），并把 2 m 内靠近本端 Link 的当作我方而忽略（`SHOT_OURS_M` 的注释即“our own rod's shot”）；`shot_view_kind()` 对 fire/ice/shock 返回 `COOP_SHOTV_NONE`（注释“fire / ice / shock balls are effects with no model: not shown yet”）。`runtime/coop/arrows.inc` 只处理弓箭。因此**玩家的法杖弹丸没有发送路径，也没有接收端显示**，队友看不到是必然结果；这与上游 issue #92 第 3 条（元素武器/法杖的 fire/ice/thunder VFX 缺失）一致。敌方火/冰/雷弹同样只同步命中伤害，不显示飞行图像。
- 未直接改动的原因：需要接收端视觉副本。原生 `FireRodLv2Fire` 是 Bullet actor，直接 `spawn_now` 可能带自己的 AI、移动、伤害（可能对本地敌人/玩家重复造成效果），而现有 overlay puppet 都是模型副本，没有对应 fireball 模型可复制（纯 elink 特效）。当前用户正在游玩，不能中断做隔离 A/B；没有验证过的 bullet 生成逻辑不发布，避免用新崩溃/新不同步换“能看见”。
- 下一步（LEAD-23）：在隔离测试或停服后先验证 A) 接收端 `spawn_now("FireRodLv2Fire", pos)` 是否成功显示、是否自带 AI/伤害/物理；若显示正常再验证关 AI（或直接每帧矩阵跟随）并加玩家法杖弹丸的发现/位置/结束/命中同步事件；B) 若 A 不显示，则做特效专用 puppet（`elink: FlameBallLv2` + 触发键）并验证渲染。需覆盖 3 人、多发（陨石杖同时多颗）、弹墙/消失/跨区边界。

### 74.4 本次验证
- 完整构建 exit 0（0.6.9.5 / protocol 128），exe SHA-256 `92c6b526ab3a12ea44726d00f9fca1614f91a631c3e7e83ee0dfafda857f686c`；构建日志 `E:/肥鱼不乐园/botw-coop-research/build-20261221-menudrop.log`。
- 18 网络模式（含 `multi-farhost`）`NET_ALL_OK=1`；crate `CRATE=0`；contact 新增 drops PASS。
- **未实机**：MENUDROP2 需要重启到新构建后，在武器轮盘/切武器时观察队友端不再出现假武器复制品；火球问题未修（LEAD-23）。

## 75 木柴/火堆同步修复与手持材料残留加固（WOODFIX / HELD2 / HELDMATCH，2026-12-21 02:05）

### 75.1 用户反馈与证据
- 2026-12-21 01:16 用户反馈：木柴总是不同步，队友经常看不到自己放的木柴，点燃的也是。当前日志仍来自 22:09 启动的进程 33124（0.6.9.5 初版 `67bc3c08…`），本机为 guest 1，三人房。
- 活日志 `E:/Games/The Legend of Zelda Breath of the Wild v0.7.0/Co-op/play/savagewind.log`：
  - `:151108–151131`：对方丢下 `Obj_FireWoodBundle`（id `c000004a`）本机 `made here`，随后 `:151175 gone here by itself`（点燃时游戏把木柴包换成 `FireWoodFromBundle`，旧 drop actor 消失，本机按 drop 消失处理）；`:151131` 本机 `FireWoodFromBundle 0 lit here ... sent`，`:151188 FireWoodFromBundle 0 lit here too`（只点亮了本端副本或重复匹配）。
  - `:152972` `Obj_FireWoodBundle x2 left our pouch (19 -> 17): looking for it on the ground` → `:153279` 无地面物品：位于 `:152858` 死亡、`:152907` 读档之后，是同一区域读档的假爆点，不是真正丢包（见 75.2）。
  - 更早窗口 `:30540–30557`：本机收到 5 个 lit 事件，只有 2 个 `Obj_FireWoodBundle 0: the other player's fire lit here`，其余 3 个是 `FireWoodFromBundle 0 lit here too`（匹配到已点燃对象），随后 5 个 Obj 都消失；成堆木柴相距约 0.8–0.9 m 被合并/误匹配。
  - `:151586`、`:152983` 的 `fire: ... never matched here; dropped` 是固定营火 hash，不是木柴。
- 源码机制（`runtime/coop/fire.inc`）：
  - `fire_seen` 对已在表中的对象只置 `seen`，**不刷新位置**；木柴副本被碰动/物理移动后 `fire_match` 仍按首次位置 2.5 m 匹配。
  - `fire_match(hash=0,pos)` 在 2.5 m 内取最近任意火对象，不排除已被其他 pending 占用/已点燃的 `FireWoodFromBundle`，也不优先未点燃的 `Obj_FireWoodBundle`，多个事件会消耗在同一个对象上。
  - `fire_ev` 将 hash=0 且距离 <1 m 的事件并入同一 pending（覆盖 pos），把相距 0.8–0.9 m 的不同木柴合并。
  - 接收端 `fire_ev`/`fire_pending_frame` 只会匹配**已有**火对象，永远不会创建火堆；对方点燃后本机 drop 消失时（`gone here by itself`）便无对象可点。
  - 发送端 `fire_seen` 对新 `FireWoodFromBundle` 要求进入区域 >5 s 且 5 m 内无 pending 才立即发送，否则等后续状态变化（可能永不发送）。
- 读档假爆点：`drops_frame` 只在区域变化时重置 `drop_pouch_n=-1`；离世（`!here`）短暂返回时不重置，同区读档回退的背包数量被当作新的 `left our pouch`。

### 75.2 WOODFIX 修复
- `runtime/coop/fire.inc`：
  - `fire_seen`：已在表对象每次扫描刷新 `pos`。
  - 新 `FireWoodFromBundle`（hash=0）：不再受 `fire_area_since > 5s` 限制；仅当 3 s 内有同位置 5 m 内、want=1 的 pending 时视为对方点亮（`injected_ns`），否则立即发送。
  - `fire_match(hash,pos,want,for_k)`：排除被其他有效 pending 占用的对象；`want=1` 时优先未点燃的 `Obj_FireWoodBundle`（`fire_match_rank`）。
  - `fire_ev`：hash=0 只合并同一状态且距离 <0.2 m 的重复事件（`fire_event_dup`），不再合并 0.8–0.9 m 的不同木柴；hash 事件按 hash+area 合并。
  - `fire_pending_frame`：hash=0、want=1、事件已到 0.5 s 仍无匹配对象时（`fire_spawn_missing`），在 `spawn_hold` 结束后 `spawn_now(c,"FireWoodFromBundle",pos)` 并用既有 `fire_set_chem(..., true, blue)` 点燃；创建失败/无化学 1 s 间隔重试至多 4 次，无 burnable 化学则删除该 actor；日志 `made FireWoodFromBundle ...`。每个 pending 记录 `target`，避免重复占用。
- `runtime/coop/drops.inc`：`!here` 时 `drop_pouch_n = -1`，回到世界重新基线，消除同区读档假丢包。
- 纯逻辑 helper 在 `runtime/coop/sync_policy.h`，断言在 `tests/test_coop_contact.inc`：`PASS firewood: bundle event merge, match rank and missing campfire`。
- 保留：固定营火/火把/锅的 hash 路径、15 s settle 逻辑不变；旧客户端（未含 WOODFIX）与新端仍 protocol 128，但 0.6.9.5 fork 与上游混合时不会创建缺失火堆。

### 75.3 手持材料残留（HELD2 / HELDMATCH，部分缓解，仍待实机确认）
- 用户 01:45 追加澄清：手持炸弹/装备正常；问题在食材等材料（背包 Hold 举起的 CarryBox 物品）；无论看别人还是看自己，手持材料后走远，材料留在原地浮空，人物保持手持动作。当前日志该时段（00:5x）未再出现 `Dm_CoopW_Item_*` 新建，`look: holding` 需 `coop_look_log`，无法直接定位该次现象的端别；此前 `:131564–133800` 可见 `Dm_CoopW_Item_Fruit_A` 等 puppet 反复创建（槽序变化致删建抖动），avatar 位置当时仍在更新。
- 本段代码加固：
  - `runtime/coop/avatar.inc held_items_frame`（HELDMATCH）：按物品名匹配/复用 puppets，不再按 slot 下标一一对应（发送端 slot 顺序随 actor 遍历改变时会反复 drop/create）；`gear_world` 读不到 avatar 骨骼时删除手持 puppets 而不是留旧矩阵（最多 10 条日志），避免材料停在最后位置。
  - `runtime/coop/objects.inc obj_near_players`（HELD2）：MainField 不再以 120 m 排除同区玩家——此前持物者走远 >120 m 时 `together=false`，发送端 `coop_net_set_objects(NULL,0)` 且不再跟随，远端副本冻结在最后位置，parked 副本被 unpark 回 `ro.pos`（拿起处）。对象发现仍在 120 m 内；claim/park 半径不变。`obj_player_pos` 取不到 pid 时回退本机位置 `me`。
  - 断言 `PASS objects: same-area peer list keeps far world players`。
- 未证实：材料浮空的直接根因（是远端 avatar puppet 冻结、观察端 bone 读取失败、还是背包 Hold 的本地状态问题）本段无对端日志/录屏；LEAD-24。

### 75.4 验证
- 完整构建 exit 0（0.6.9.5 / protocol 128）；1 条既有 warning `runtime/coop/objects.inc:1511 unused variable 'near_margin'`。
- 18 网络模式（含 `multi-farhost`）`NET_ALL_OK=1`；`test_coop_crate` `CRATE=0`；独立测试 downed/downed_die/multi/beast/yiga_reload/shrine_korok/share_idempotency/orbcatch 均 EXIT=0；`test_coop_guardian` 仍为已知 line 304 契约差异（LEAD-13，未改断言/行为）。
- exe SHA-256：`d087406892708838ae4b63ab341748531e62400553598550de76c9e29e523805`。
- **未实机**：木柴包/营火两端可见（尤其 >120 m 走远后、连续放多个相距 <1 m 的包、点燃后队友端生成火堆）；食材材料手持走远不残留；对象 >120 m 持续同步。全员需同一 fork 0.6.9.5 SHA，重启加载新 exe。

## 76 多 guest 野生动物轮询归属隔离与故事队列淘汰修复（WILDORIGIN / STORYOLDEST，2026-12-21 02:19）

### 76.1 LEAD-02：Host 的 wildlife 单 roster/token 被不同 guest 交替覆盖
- 复核代码（`runtime/coop/wildlife.inc`）：WILDLIFE4P 后 host 接受任意 world guest 的 `COOP_EV_WILD_POLL`，但 host 只有一份 `wild.roster` / `wild.received` / `wild.peer`；处理新 origin 的 poll 时 `if (wild.peer != origin) wild.roster.token = 0;`，随后 `wild_scan` 的“guest 抓到→host 删除原虫”和 `wild_host_race`（CATCHONE）都用 `poll->previous == wild.roster.token` 判断上一轮 offer。3–4 人 guest 交替 poll 时，A 的 next poll 看到的 host roster 已属于 B（或被清 token），删除原虫与竞速仲裁被静默跳过；host 只保留最后一位 guest 的列表。
- 修复（WILDORIGIN）：新增文件级 `wild_host_roster[COOP_MAX_PLAYERS]`、`wild_host_at[COOP_MAX_PLAYERS]`，host 处理 origin 的 poll 前载入该 origin 上一次成功发回的 roster/时间再调用 `wild_host_race` 与 `wild_scan`，发送成功后写回该 origin 槽；`RT_ON_RESET` 清空。`wild_prev_ok(previous, sent_token, sent_ns, now_ns)`（sync_policy.h）统一校验“previous 非 0、等于该 guest 收到的 token、4 s 内且时间正向”，wild_scan 与 wild_host_race 共用（race 原先没有年龄检查，现在一致要求 4 s 内）。guest 侧逻辑/线格式/协议不变。
- 测试：contact 新增 `PASS wildlife: per-guest previous token and freshness`（token 匹配、4 s 边界、首次 poll previous=0、别家 token 不匹配、未发放、时钟逆序）。

### 76.2 LEAD-08 子项：story 满队列总覆盖 slot 0
- 复核代码（`runtime/coop/story.inc`）：`story_pend_add` 在 4 个槽都 active 时固定 `k = 0`，`story_ack_send` 在 4 槽都 active 时也固定 `k = 0`；slot 0 不保证最旧，可能淘汰刚入队的新条目而留下更老的（所有槽都很快超时，但会改变已排队的重试目标）。
- 修复（STORYOLDEST）：新增 `slot_oldest(at, n)`；两处满队时按各自 `at` 选最旧的槽覆盖；`story_pend_add` 覆盖时打印 `[coop] story: pending queue full, dropped oldest retry <flow> / <entry>`。其余 ACK 重试/目标位图行为不变。
- 测试：contact 新增 `PASS story: full queue evicts the oldest pending entry`（乱序/升序/降序数组）；未新增完整 story 队列集成用例，满队覆盖路径仅代码审查 + helper 断言。

### 76.3 验证
- 完整构建 exit 0（0.6.9.5 / protocol 128）；18 网络模式（含 `multi-farhost`）`NET_ALL_OK=1`；`test_coop_crate` `CRATE=0`；独立测试 downed/downed_die/multi/beast/yiga_reload/shrine_korok/share_idempotency/orbcatch EXIT=0；`test_coop_guardian` 仍为已知 line 304 契约差异（LEAD-13，未改断言/行为）。
- exe SHA-256：`cb26c5c4ba6450c8a0dc36e9ca08484e48842b42c454f7e18c15bda6692f756a`。
- **未实机**：3–4 人交替捕捉/同时捕捉同一虫子的 WILDORIGIN 效果；story 满队淘汰顺序；均只有代码与合成断言证据。

## 77 补齐 store 期间对 GDT 的延迟写（SAVEGUARD-2，2026-12-21 02:32）

### 77.1 问题与证据
- LEAD-21/§72.3 记录的残余：fork 自有的若干 gate 写入路径没有 `coop_save_busy()` 守卫。本段逐函数检查 `runtime/coop/gate.inc` 与 `plateau_frame.inc`，以下函数会在 `gate_frame` 或自身节流中直接调用 `gdt_set_bool` / `give_shared_item`，却没有等待 BOTW 保存结束：
  - `ownplayed_frame`：合作场景未播放时写对方要求重放的 flag；保存期间仍累计 `free_ns` 并可能写 GDT。
  - `tower_late_frame`：加载期间记下的 `MapTower_NN` 在回到世界后立即设置。
  - `towerterm_frame`：把 `MapTower_NN` 的塔座 `MainField_FldObj_DownloadTerminal_A_01_<hash>` 置 1（2 s 节流）。
  - `questbusy_frame`：held 的限时挑战完成 flag (`QUESTBUSY`) 在平静后写 GDT。
  - `shrine_door_check_frame`：`Open_DungeonNNN` 场景未设置时补写。
  - `plateau_frame`（`plateau_frame.inc`）：滑翔伞/英杰武器与祝福补发路径可 `give_shared_item` / `progress_mark`（写 GDT）。

### 77.2 修复
- `ownplayed_frame`：`free_now` 增加 `&& !coop_save_busy()`（保存时间不计入自由游玩，也不会在保存期间写 flag）。
- `tower_late_frame`、`towerterm_frame`、`questbusy_frame`、`shrine_door_check_frame`：入口 `if (coop_save_busy()) return;`（保留待写状态；`towerterm_frame` 守卫在 `last_ns` 更新之前）。这些函数都是周期重入且幂等，等待后下一帧继续。
- `plateau_frame`：顶部等待条件增加 `|| coop_save_busy()`（共享进度/世界/重载 guard 的清理分支不受影响）。
- 与既有的 #126 SAVEGUARD 一致：只影响 GDT 写入时机，不改变写入顺序、内容或协议；`coop_save_busy` 定义仍由 `runtime/coop/hostsave.inc` 提供。

### 77.3 验证
- 新增测试 `tests/test_coop_share_idempotency.c test_a7_save_busy_defers_gate_writes`（stub 的 `coop_save_busy` 改为可控）：保存中调用 `tower_late_frame` 不写 `MapTower_03` 且保留待写位，保存结束后写入并清位；输出 `PASS test_a7_save_busy_defers_gate_writes`。
- 完整构建 exit 0（0.6.9.5 / protocol 128）；18 网络模式 `NET_ALL_OK=1`；crate 0；独立测试 downed/downed_die/multi/beast/yiga_reload/shrine_korok/share_idempotency/orbcatch EXIT=0；`test_coop_guardian` 已知 line 304 未变。
- exe SHA-256：`9c5a45d0ae59a56b4d23d2f6912a5698205efbd70e7614852b8bd20498e481cd`。
- **未实机**：真实保存期间上述 flag 的延后行为；其余 `gate_frame` 子函数（`gate_pending_frame` 事件触发、`shrine_ride_*` 等）未全部审计/加守卫，列入 LEAD-21 残余继续跟进。

## 78 远距无 actor 队友的“头顶箭头”补全（FARARROW-HEAD，2026-12-21 02:41）

### 78.1 证据
- LEAD-22 残余：`SAVAGEWIND_COOP_ARROWONSCREEN=0`（伙伴箭头模式 Always）且 `coop_arrow_head=1` 时，远距队友（FARARROW 在 `rav[]` 之外用发送位置补出 `far_av`，`actor == 0`）如果实际已在屏幕内且距离 ≤15 m（≤`LOOKS_TAG_FAR`），既没有 `edge_arrow`（`offscreen || occluded || dist > 15` 全假），头顶箭头条件 `in_tag_frustum_ok(ra, dist, z, x, y)` 又要求 `ra->actor`，结果完全没有箭头。
- 代码位置：`runtime/coop/looks.inc` `in_tag_frustum_ok` 与 `looks_tags_frame` 的 `if (want_head && !edge_arrow && !offscreen && !occluded && in_tag_frustum_ok(...))`。

### 78.2 修复
- `sync_policy.h` 新增 `arrow_head_frustum(dist, tag_far, z, x, y)`（`dist <= tag_far && z >= 0.3f && |x| <= 1.2f && |y| <= 1.2f`，不要求 actor）。
- `looks_tags_frame` 的头顶箭头条件改用 `arrow_head_frustum(dist, LOOKS_TAG_FAR, z, x, y)`；有 actor 的条目判定等效，无 actor 的 far 条目现在在屏幕内且 ≤`LOOKS_TAG_FAR` 时也能拿到头顶小箭头。屏幕外/遮挡/图外条目仍走原 `edge_arrow` 分支，不重复画。
- 测试：contact 新增 6 条断言并输出 `PASS arrows: overhead arrow frustum accepts far entries without an actor`（≤60 m、边界 60 m、>60 m、z<0.3、|x|/|y| 超 1.2）。

### 78.3 验证
- 完整构建 exit 0（0.6.9.5 / protocol 128）；18 网络模式 `NET_ALL_OK=1`；crate 0；独立测试 8 个 EXIT=0；`test_coop_guardian` 已知 line 304 未变。
- exe SHA-256：`41cef75e3fb8492f17df48196b8ed19b7598dd82f5c1277d20e0abed3d5e45e8`。
- **未实机**：无 actor 的远距队友在屏幕内出现头顶箭头；`looks.inc` 不在网络测试 TU 内，只有 helper 断言与代码审查。

## 79 Guardian 瞄准/恢复锁拆分与炮塔解冻（GUARDBUSY，2026-12-21 02:52 / 11:00）

### 79.1 LEAD-13：`test_coop_guardian.c:304` 契约差异的解决
- 原因：上游测试 `test_owner_aim_grace` 在 `beam_shot_send()` 后立即断言 `!beam_guardian_aiming(hash)`（shot 释放 pre-shot aim grace）；本 fork 的 `beam_shot_send()` 还把 `foe->beam_launch_ns = now` 用于 550 ms 的 recovery 锁，而 `beam_guardian_aiming()` 把 recovery（`beam_launch_ns` / `beam_end_ns`）也并入了返回 true，导致测试失败（LEAD-13）。
- 决定：不删除 550 ms recovery 保护，也不改测试断言，而是拆语义：
  - `beams.inc: beam_guardian_aiming(hash)` 只表示“瞄准中”：活跃 aiming laser（本机 runner 或流式 lview）及 pre-shot `aim_grace`；shot 后立即为 false（满足上游测试）。
  - 新增 `beams.inc: beam_guardian_busy(hash)` = `beam_guardian_aiming(hash)` 或 `beam_recovery(beam_launch_ns/beam_end_ns, now)`（550 ms 发射后/瞄准结束恢复锁）。
  - `enemies.inc` 中需要防止换主/改目标的四处改用 busy：`guardian_pick` 入口 `if (beam_guardian_busy(...)) return;`、LOSTAIM 的 `gaiming`、host `GUARDLOCK` 的 `firing`、`gpick` 调试日志。
- 结果：`test_coop_guardian.c` 全部断言保持原样并通过（`test_owner_aim_grace`、`test_follower_aim_grace` 等）。

### 79.2 同时发现并修复：partner 离开后冻结的 GuardianBeamCannon 不解冻
- fork 在 `beams_frame` 中写的是 `if (rav_n) beam_copies_quiet(c, me, now);`（git 历史显示该条件来自上游 0.6.8 前版本，当前 upstream 为无条件调用）。`beam_copies_quiet` 在 `!beam_copies_near(me)` 时会 `copysrc_thaw` 所有冻结炮塔并清表；但 `rav_n == 0`（伙伴离开/断线）时该函数根本不调用，处于 `ENEMY_SKIP_AI` 的 GuardianBeamCannon 不会被解冻，直到另一个远程玩家出现。上游测试 `test_turret_thaw_on_rav0_and_leave_world` 直接暴露了它。
- 修复：改为无条件 `beam_copies_quiet(c, me, now);`（与当前 upstream 一致）；随后测试通过。

### 79.3 验证
- 完整构建 exit 0（0.6.9.5 / protocol 128，merge v0.6.9.6 前）；exe `c22bfea583f7f5439535a8945c7cf794ad1b0331aa0530504184044843f8940d`（将被 0.6.9.6 合并构建取代）。
- 18 网络模式 `NET_ALL_OK=1`；crate 0；独立测试 downed/downed_die/multi/beast/yiga_reload/shrine_korok/share_idempotency/orbcatch **guardian** 均 EXIT=0；`test_coop_guardian` 输出 `PASS all Guardian sync tests`。LEAD-13 关闭。
- **未实机**：Guardian 炮塔解冻、aim/busy 拆分后的实机目标/换主行为。

## 80 合入上游 v0.6.9.6：仅换甲外观的加载崩溃修复与伙伴装甲 puppet（d78be19，2026-12-21 11:04）

### 80.1 上游范围与机制（读取完整 diff）
- 上游 `f3823dd..d78be19`，tag `v0.6.9.6`，单提交；应用版本 0.6.9.6，protocol 128；5 文件 `+36/-14`：`Co-op/CHANGELOG.md`、`Co-op/COOP-HOWTO.md`、`Co-op/VERSION`、`Co-op/build_overlay.py`、`runtime/coop/avatar.inc`。本 fork 无冲突自动合并（`--no-ff --no-commit` 后仅这 5 个上游文件改动）。
- **修复（#146，仅换甲模型的外观）**：`build_overlay.py::patch_look_rstb` 原先对某个 look 子目录若没有 `Pack/` 就 `continue`，跳过下方对松散模型（loose armor models）的遍历，这些模型保留原 RSTB 大小 → 装备该护甲时资源查找崩溃（`c0000005 write at 0x8`）。现在即使没有 Pack 目录也继续遍历松散模型并增长对应 RSTB 项；`OVERLAY_VERSION` 更新为 `2026-12-21-lookrstb`（启动时触发 overlay 重建）。
- **改动（#146，伙伴端装甲 puppet）**：`avatar_puppet`（`armor_puppet`）在 `avatar.look == 0`（例如仅改装甲模型的外观没有 `_M` 人物模型，avatar 保持 Link 的 figure）时用 `partner_look()` 选择 `Dm_CoopM[_]/Dm_CoopM<A..>_<armor>` 副本，存在则用，否则回退 `Dm_CoopA_<armor>`。上游注明“尚未在真实联机中看到渲染：最小测试 overlay 中游戏拒绝创建该装甲件”。
- 经验：资源大小表（RSTB）与模组文件走查路径必须覆盖“仅有松散模型、没有 Pack 目录”的结构；跳过目录会让后续依赖该表大小的加载崩溃。`Co-op/VERSION` 与 CHANGELOG/HOWTO 均升到 0.6.9.6；与 0.6.9–0.6.9.6 同协议 128（但本 fork 事件 56–64 等要求全员同 fork SHA）。
- 与 fork 关系：`armor_puppet` 的 fork 改动区域未被触碰，自动合并保留；`Co-op/build_overlay.py` 的补丁应用到 fork 的 overlay 重建步骤。

### 80.2 验证
- 完整构建 exit 0（0.6.9.6 / protocol 128）；exe SHA-256 `4339af42bcc3bcb37efdb6baf7d94793a224d2affd1abd4e8f154d78a96c62c2`。
- 18 网络模式（含 `multi-farhost`）`NET_ALL_OK=1`；crate 0；独立测试 downed/downed_die/multi/beast/yiga_reload/shrine_korok/share_idempotency/orbcatch/guardian 全部 EXIT=0（`test_coop_guardian` 在 GUARDBUSY 拆分后全 PASS，LEAD-13 关闭）。
- **未实机**：仅换甲外观（无 Pack 目录的护甲模组）装备不崩、伙伴端显示其装甲模型；ARMOR 合并后的 `partner_look()` puppet 选择；`OVERLAY_VERSION` 变更后首次启动的 overlay 重建。

## 81 传送时游泳/攀爬状态保护与烹饪锅火焰保护（TPSWIMGUARD / COOKPOTGUARD，2026-12-21 19:55）

### 81.1 用户反馈（2026-12-21 19:36–19:46）
- “火球还是看不到”（LEAD-23 未实现，见下）；“手持物品的问题也没修”（附截图：队友端 avatar 保持持物姿势、物品留在原处；仅本机日志，接收端为队友，缺其日志）；“游泳状态传送队友会遁地，卡游泳状态”；“烹饪的时候食物拿在手上，然后站在烹饪锅前不能烹饪，是不是你引入的新bug”。

### 81.2 TPSWIMGUARD（`runtime/coop/tpbuddy.inc`）
- `tp_local_anim_ok()` 原先允许游泳/攀爬（`COOP_ANIM_SWIM_WAIT..COOP_ANIM_CLIMB`、climb down/left/right）以及 FALL/GLIDE/JUMP。近距传送只写位置 cell（`tp_poke`），远距由 `control_tp` 写位置；**不重置动作状态**：游泳动作在位置写完仍继续，把 Link 拉向水下地形/地下并卡在游泳状态（用户报告）。本次改为只允许 `revive_ground_anim(local_anim_now)`（站立/行走/战斗等已确认可安全离开的状态，与复活同表）；游泳/攀爬/下落/滑翔时请求被拒绝（菜单显示 busy，日志 `tpbuddy: refused (busy: ...)`），上岸/落地后再传送即可。
- **取舍**：这是保护性拒绝而不是真正支持从水中直接传送；需要更多游戏状态重置机制才能安全地边游泳边传送。未实机。

### 81.3 COOKPOTGUARD（`runtime/coop/fire.inc`）
- `fire_is_cookpot(name)`（`Item_CookSet*`）：
  1. `fire_match` 对 `hash == 0` 的运行时火事件（掉落的木柴被点燃/熄灭）**不再匹配烹饪锅**：木柴事件不得借用/点燃旁边的锅；
  2. `fire_pending_frame` 对烹饪锅**忽略对方发来的 out 事件**（只记录一行 `is a cooking pot: the other player's out is ignored here`），绝不由远端熄灭本机锅；显式 map-hash 的 lit 事件仍可点亮锅。
- 目的：防止远端锅火/雨天/重载/烹饪序列的 out 状态把玩家正站在旁边准备烹饪的锅熄灭（玩家手持食材在锅前却无法烹饪的可能路径之一，尚未证实就是本次理由；锅火同步本身在 2026-11-19 已有，本次修补其匹配与 out 语义，不是新增降级）。
- 未改：锅火焰点燃仍走同一化学点燃调用；未动烹饪菜单/事件代码。

### 81.5 AVPUPDROP（20:11，队友传送离开后残留抽搐躯体）
- 用户 19:56 截图：队友（player 0）传送离开后，原处留下由头发/护甲/弓等 puppet 组成的抽搐残躯。本机日志：`avatar hidden ... partner not in world (loading/menu)` → `avatar_inputs_reset` → `avatar despawn 72ec3a4f38 -> 1`。
- 原因假设（代码事实）：avatar 本体 despawn 后，各子系统的 puppet 清理分散在后续帧（armor_frame/gear_frame/...），任一关键帧提前返回、或清理时 `pup_drop` 因 `!local_in_world()` 只 forget 不 despawn，都会留下仍生存的 NPC puppet；它们保留 dummy AI/布娃娃/布片，看起来抽搐。
- 修改 `runtime/coop/avatar.inc`：新增 `avatar_puppets_release(c)`（`pup_need("")` 释放 armor_pup[3]/gear_pup[7]/held_pup[5]/quiver_pup/nock_pup/glidefx_pup/pouch[2]），在 `avatar_frame` 的 loading/dead 删除、`avatar gone`、`!show` despawn、look 变化 despawn 四个分支中调用，确保 avatar 本体删除同帧清掉全部 puppet。真正 stage load 时 `pup_drop` 仍只 forget（世界会删 actor）。
- 构建 exit 0，exe `7e7b12bc3d4ee8814c12829d1d80132fcf4a4baebb9350b89cc59922e2581fef`（0.6.9.6 / 128）；18 模式全 PASS；crate 0；**未实机**。

### 81.6 LYNELDORMANT（20:21，人马不可见：只有房主看得到）
- 用户 20:14 截图/反馈：队友看不到人马（Enemy_Lynel_Senior），只有房主看得到。本机日志（player 1 guest）：`Enemy_Lynel_Senior 1288562591 attached: life 1/1` → `dead in our save (dormant here): told to the partners` → `died here: its flag MainField_Enemy_Lynel_Senior_1288562591 goes to the partners`；同时收到房主对它的伤害（1908/4000），而客人本地因存档 flag=1 一直 dormant（life 1, no body）看不到；之后客人反复把“dead in our save”死亡广播给房主，把房主活着的 Lynel 也杀掉（reload 后短暂 `got up again: life 4000 follows the other side`，随后又 gone/attached dormant 再广播），形成循环。
- 修改 `runtime/coop/enemies.inc` 的 DEADSAVE 块：客人（`!coop_net_is_host()`）在 `coop_net_remote_enemy_flags(hash,&flags,&age)` 显示对方 fresh 且带 `COOP_ENEMY_LOADED` 时，**不再广播本机存档的死**，改为 `gdt_set_bool(c, dsflag, false)` 清掉本机过期死亡 flag 并记日志 `dead in our save but loaded by the other player: not shared, our flag cleared`；没有对方加载时才仍按原逻辑 `enemy_death_share`。目的：房主当前加载/活着的敌人优先于客人旧存档的死亡状态，不再让客人杀掉房主的活敌人；清 flag 后客人下次加载/当前会话可由房主的 LOADED 状态重新驱动（与日志里 `got up again ... follows the other side` 同一路径）。新增 `gdt_set_bool` 前置声明。
- 构建 exit 0，exe `0a2e2477631a74fdb150af8caf0e1bb441ae41185f08de71bb27af81c2487278`（0.6.9.6/128）；18 模式全 PASS、crate 0；**未实机**（客人是否立刻看见 Lynel 仍待验证；若本地 dormant actor 不自动复活，需进一步在会话中清除/重建该地图副本）。

### 81.7 ACQRETRY + STORYMATRIX（20:27，审计确认的奖励丢失/矩阵误清）
- **ACQRETRY**（`runtime/coop/gate.inc`）：audit-sync2 确认 — guest 的 grant 在 host 侧 grant backlog（512）满时 `coop_net_send_grant` 返回 false；`acq_send` 已清 `acq.open`，只有 host 走 `recon_repair`，且世界 flag 基线已越过该 flag → guest 的宝箱/任务/神庙奖励永久丢失。新增 `acq_retry[4]` 快照（含已展开的钱包碎片与 small keys 数），guest 失败时保存；`world_frame` 每帧 `acq_retry_frame()` 每 500ms 重试，成功后补发 `EV_ITEM SmallKey` 并移除；`progress_room_reset` 清空队列；重试对已收到该 grant 的 link 依靠接收端 flag 幂等跳过 items。未新增协议字段。
- **STORYMATRIX**（`runtime/coop/story.inc`）：`story_ev` 原先在 `len == sizeof(EvStory)` 校验之前调用 `story_take_matrix`，畸形/旧版本包会清掉该 origin 的相机矩阵，后续正常过场丢失镜头同步；改为先校验长度再取矩阵。
- 构建 exit 0，exe `8e224c885e60e460f78ebc974b2e2696f2f01b9cab1ce282f714dfe7397227ca`（0.6.9.6 / 128）；18 模式全 PASS、crate 0；9 个独立测试全部 EXIT=0（含 guardian）。随后在 `tests/test_coop_share_idempotency.c` 新增 A8 `test_a8_acq_retry_after_grant_failure`：stub 让 grant 失败一次 → 断言 acq 保存重试（含 keys=2）、500ms 前不重试、仍失败保留、成功后 EV_WORLD 恰一次且补发 SmallKey x2；该独立测试通过。**未实机**。

### 81.4 验证与产物
- 完整构建 exit 0（0.6.9.6 / protocol 128）；exe SHA-256 `910e2c9fcdedcc34fa741fc815bd7c872d3c6303e38e37937d12f68cf5a0154a`。
- 18 网络模式（含 `multi-farhost`）全部 PASS；crate 0；已有 firewood/drops/net-budget 断言仍在。
- **未实机**：游泳时传送被拒绝后的 UX、烹饪锅在联机下不再被远端熄灭后能否恢复烹饪。
- **未修**：LEAD-23 玩家法杖火球/冰/雷弹队友端不可见；LEAD-24 手持食材材料在队友端留在原处/保持持物姿势（需接收端日志与同 SHA 构建确认）；烹饪失败是否由锅火导致待用户确认。

## 82 玩家法杖火球/冰/雷弹同步（PLAYERROD，2026-12-21 21:27）

### 82.1 问题与证据
- 用户多次反馈“陨石杖火球队友看不到”“为什么一直不修”。代码核查：旧 `shots.inc` 只跟踪敌方弹丸（`FoeShot`），`arrows.inc` 只管弓箭；玩家法杖弹丸（`FireRodLv1Fire` / `FireRodLv2Fire` / `FireRodLv2FireChild`，以及 IceRodLv*/ThunderRodLv*）在本机游戏是 `Bullet` profile 无模型 actor（ActorInfo: bfres/mainModel = None，仅有 elink/slink），队友端没有 actor、没有事件、没有 puppet，必然看不到。

### 82.2 实现（协议 128 / `CoopShotView` 28B 布局不变，只扩展 kind 枚举）
- **发送**（`runtime/coop/shots.inc`，标签 PLAYERROD）：每 2 帧 `walk_actors` 找 `FireRodLv*`/`IceRodLv*`/`ThunderRodLv*` actor（出生在本地 Link 8m 内）；跟踪表 `rod_shots[8]`，每帧读 ACTOR_MTX 位置算速度，>3 m/s 标为飞行（>150 m/s 视为复用/传送清零）；5s 后强制丢弃；`rod_frame()` 在 `shots_frame` 开头调用（即使敌方弹丸缺席也运行）；`rod_views()` 把正在飞的球放进 `CoopShotView` 槽位（最多 3，优先于敌方石弹）。环境开关 `SAVAGEWIND_COOP_RODVIEW=0` 关。
- **枚举**（`runtime/coop_net.h`）：`COOP_SHOTV_FIREBALL / ICEBALL / THUNDERBALL` 加入现有 kind 字节；`coop_shot_view_ok` 自动校验新 kind；`shots.inc` 的 `shot_view_pup` 指向新 puppet。无协议号变化，旧版本不识别会忽略（同 fork 要求）。
- **外观 puppet**（`Co-op/build_overlay.py`）：`carried_props` 新增 `Dm_CoopW_FireBall`（模型 `Enemy_Wizzrobe/Wizzrobe_IceBall` + 效果集 `Wizzrobe_WeatherFireBall`）、`Dm_CoopW_IceBall`（同球体模型 + `Lizalfos_IceBall`）、`Dm_CoopW_ThunderBall`（模型 `DgnObj_ElectricBallGenerator_B_01` + `ElectricBall`）；`PUPPET_ELINK` 使 ElinkUser 与 ActorInfo.elink 都写入；仅 `Dm_CoopW_*`（非武器）直接使用该名称。每种球为独立 NPC puppet（无 AI/物理/伤害）。`OVERLAY_VERSION` 提升为 `2026-12-21-rodview`，玩家启动时 launcher 会按新版本**重建一次 overlay**（443 look 文件等约数分钟），随后缓存。
- **接收**：复用 `shots_view`：按 kind 创建 puppet，沿 `pos + vel*age` 移动（非八爪石弹不用推进步进），不造成任何伤害/AI；玩家位置/世界/区域校验沿用；`SAVAGEWIND_COOP_SHOTVIEW=0` 仍可全关。

### 82.3 已知限制与未验证
- **未实机**：队友端是否真正显示火球/冰球/雷球外观、Elink 效果是否自动播放、3 个槽位是否够用（陨石杖一次 3 发会占满，敌方石弹在不显示槽位的那几帧被让位）、火球外观（用 Wizzrobe 冰球模型 + 火球效果集；原生 Wizzrobe 火球模型是多文件 bfres，overlay 不支持；如果实机外观不理想再换模型/加特效）。
- 发射者在本地仍用原生弹丸与伤害，接收端 puppet 无伤害、无 AI，不改变现有战斗逻辑；开炮/命中/元素反应仍未同步（仅视觉）。
- `OVERLAY_VERSION` 变更导致下次启动重建 overlay，属预期；如果用户未重启使用旧 overlay，会记录 `[coop] shots: no Dm_CoopW_FireBall in the overlay (old overlay)` 并且看不到。
- 未新增针对 `rod_frame` 的运行时单测（无游戏环境）；新增 `test_coop_net.c` 对 `COOP_SHOTV_FIREBALL` 通过校验/送达与非法 kind 拒绝的断言；构建 exit 0；18 模式、crate、overlay 测试构建均通过。

## 83 神龛内石球物理同步反复“claim 1”/抖动（OBJBODYRELINK，2026-12-21 21:41）

### 83.1 用户反馈与日志证据
- 用户 21:36：“球的物理同步又出现了严重问题”。本机日志（player 1 guest，仍在 PID 3956 的旧进程）在 `CDungeon/Dungeon031` 内 t≈7833–7921 连续出现：
  - `StoneBall 984826922 is the other player's now (claim 1, player 2)` 在同一段日志重复 70+ 次；`StoneBall 1673394131 moved here: ours (claim 1)`、`StoneBall 1185546087 moved here: ours (claim 1)`、`IronBall 2461045263 is the other player's now (claim 1, player 0)` 等同样反复 claim 1；
  - `socket: StoneBall 984826922 one physics landing (claim 1)` 反复触发；
  - 稍早 t≈76500（进入神龛前/内）`objects: 2 shared objects known (+2)` 连续重复多次（`obj_n` 被清为 0 后重新发现）。
- 根因（代码事实）：`obj_alive()` 除 actor/unit/id/PROC_STATE 外还要求 `LD64(o->rb+0x78) == o->body`；游戏在金库/神龛球的状态/插座切换时会替换活 actor 的主刚体，`objects_frame` 的 `!obj_alive` 分支就把整条 `Obj` 从表里删掉，下一轮 `obj_found` 又以新对象重新加入（owner=0, gen=0），于是双方只能不断重新 claim gen 1；owner/rest/matched 全丢 → 后续跟随/落地物理反复重置，表现为球抖动/异常换主。

### 83.2 修复
- `runtime/coop/objects.inc` 新增 `obj_body_relink(Cpu *c, struct Obj *o, uint64_t now)`：在 `!obj_alive(o)` 时若 actor/unit/unit_id/PROC_STATE 仍存活，则 `actor_rb(a)` 重读主刚体并 `LD64(rb+0x78)` 取 body；有效则只更新 `o->rb/o->body`，重置 `rest/last` 为新 body 位置、`have_put/matched=false`、`changed_ns=now`，**保留 owner/gen/opid 等历史**，并记日志 `rigid body changed under the actor (claim %u, owner %d): relinked`；只有 actor 本身已死或找不到有效刚体时才走原删除分支。
- 未改协议、未改 `obj_alive` 本身（其它调用点仍要求刚体一致）；无定向单测（场景难以离线合成），构建+既有 18 模式/crate 通过。

### 83.3 状态
- 构建 exit 0，exe `82fda26692c0bf494bad278871643dfdd6562864d6c8fae2b0e730b7cfa12198`（0.6.9.6/128）；18 模式全 PASS、crate 0；**未实机**（用户当前进程仍未重启：PID 3956 为 19:25 启动的旧 exe 4339af42）。需重启到最新 exe；首次启动还会因 PLAYERROD 的 `OVERLAY_VERSION=2026-12-21-rodview` 重建一次 overlay（约 4 分钟）。
## 84 力之试炼守护者卡地底（MINIFLOORLOG，仅诊断，2026-12-21 22:53）

- 用户 22:06 反馈“力之试炼的怪老是卡地底”；22:53 补充：机器人坐电梯上来时，因为物理同步问题有概率被卡住、一直抽搐（可能卡到下面），退出神庙重进就正常；且磁力等物理同步仍有间歇性问题（各端看到各自在控制的东西）。
- 依据纪律：先前基于 `enemy_follow` 只写 body+0x1a0 的推断补丁（MINIFLOOR，80b754c）属未经证实的猜测，已由 `2fc0c89`（文档）、`f7de58f`（代码）**回退**，不再包含在构建中。
- 新增只读诊断（MINIFLOORLOG）：`enemies.inc enemy_follow` 对 `Enemy_Guardian_Mini*` 跟随副本每秒打印 `[coop] minipos: <name> <hash> follows, body <b> at x y z | copies (0x1b0) | (0x1c0) | (0x250) | shown ... | AS <as>`。目的：用房主+guest 双端日志判断卡住时物理 body 是否在地底、几份位置副本是否不一致，而不先改行为。
- 待办：需重开进最新构建后复现时采集**全部端**日志（至少房主与卡住的一侧）；同时收集磁力事件（`magnesis:` / `held by our Magnesis` / `held by the other player's Magnesis` / `frozen by...`）以定位“各端各自控制”的归属分叉。未修改物理/同步行为，未实机验证；**下一步必须先有坐标/归属日志，再设计修复**。
- 构建 exit 0，exe `303f2655dbffffff3e0e0d689aa6b738332decc427a5d349e247bf482d30671e`（0.6.9.6/128）；contact 与 crate 通过。

## 85 磁力持有日志实证与未决问题归档（MAGHOLDLOG，2026-12-21 23:21）

- 用户 22:53 补充“磁力总是看到各自在控制格子的东西（偶发性）”。读取旧进程 `3956` 的完整上一局日志 `savagewind.prev.log`（15,048,090 B，22:06–22:49）：
  - 6 次磁力抓取（34377、80807、81195、90976、134134、134260）全部为 `[coop] magnesis: our rune holds <ptr> (shared object: not in the shared table)`；整局无任何 `held by our Magnesis: ours (claim N)` 日志。
  - 34377 抓取 `72f06d92e8` → 34391 `TBox_Field_Iron_NoReaction_Aoc 1244520185 moved here: ours (claim 1)` → 34395 释放 → 打开铁箱获得 `Armor_171_Head`：该对象由普通移动认领路径拿到所有者，未经磁力持有路径。
  - 80807 抓取 `72ec843c18` 时正处力之试炼神龛：周边 StoneBall（3943900179、2378530785、984826922、2510214219、1673394131）反复 claim 1 / `is the other player's now`，并反复 `objects: 2 shared objects known (+2)`。
  - `TBox_Field_Iron 1584660469` claim 1–10 在 player 0/2 间交替（31348–33684），疑似磁力搬运下归属来回抢。
- 解释尚未区分：(a) 抓取时对象尚未被同步表收录，随后被普通移动认领覆盖；(b) `mgr+0x318` 指针类型与表内 `actor/rb/body` 都不相等。倾向 (b) 但**未下结论**；不改行为，先读代码确认指针语义/必要时做只读指针比对。
- 力之试炼 Guardian Mini 卡地底：用户补充为“机器人坐电梯上来时因物理同步有概率被卡住抽搐、可能卡底下，退出神龛重进恢复”。MINIFLOOR 推断补丁（80b754c）已回退（f7de58f/2fc0c89）；仅保留只读 `minipos` 诊断（20054b5）与最新 exe `303f2655…`。归档见 OPEN-LEADS LEAD-26/27/28/29。全部未实机，不宣称修复。

## 86 合入上游 v0.7.0（1306fb2）+ 跨重启 HLE 指针重置（HLE_REBOOT，2026-12-22 01:51）

### 86.1 上游 v0.7.0 范围
- 上游 `d78be19..1306fb2`，tag v0.7.0，应用版本 **0.7.0 / protocol 128**，要求 **Savage Wind 0.7.2-beta.1**（gamelib **2d9ceb7fd82e381e** / compat d1e240a454f570cd；0.7.0 不启动于 0.7.1，0.6.9.x 不启动于 0.7.2；不需重提 swgame.dll，0.7.2 首启会在玩家 PC 重建并做逐文件 CRC 校验）；366 文件 +60870/-5225。
- 4 个 coop PR：**#152 ENEMYEVENT**（局部事件/真暂停释放 ENEMY_SKIP_AI、忙的 owner 让出所有权，`COOP_ENEMY_BUSY`/`yield_busy`/`guest_busy`/`busy_take`）；**#154**（可破坏物原生删除 brk_despawn/fb_quiet + 神龛滚石/石球 hazard 快速清场 `OBJ_HAZARD_SETTLE_NS`/`OBJ_FRESH_CLAIM_S`、`obj_is_socket_ball`、ro_move_ns）；**#155 RELOADGUARD**（Game Over `Demo006_0` / GSM state5 且 scene!=0 时 arm，防 revive 误触）；**#156**（预收集 Korok 不重复演/不重复给种子）；merge 提交补 STALRESET 中继与 enemy_elem。
- 上游 0.7.2 基座修复 SWMMPlus RSTB/模组加载崩溃（`rstb_pack_floor`）、mod manager 启动崩溃等；新增 4 个单测 enemyevent/korok_dedup/objects/reload。
- 冲突 8 文件 17 处：`runtime/coop/objects.inc` 6、`enemies.inc` 4、`coop_net.c` 2、`build_coop.sh`/`enemies_frame.inc`/`gate.inc`/`reload.inc`/`i18n/tr.inc` 各 1。解决原则：保留上游新机制，同时保留 fork 本地增强——ENEMY4P/ENEMYPICK/owner_vote、LYNELSTABLE/LYNELHOLD/HANDFAIL、GANDAMAGE、GUARDIANPICK opt-in、beam_guardian_busy、DEADSAVE；OBJBODYRELINK、PHYS4P、REJOINRECON、MAGPROX/MAGHOLD2、STASISCLAIM/theirs_strong、VAHWATER2 PulleyLift、HELD2；NETSAVE2 send_light、pack_local/pack_relayed cap/ENEMYRESERVE/FARSHARE/merge_damage；测试中为 fork 辅助函数补桩（`test_coop_enemy_event.c` 增加 dist3/beam_guardian_busy/gdt_set_bool/coop_net_enemy_* 桩、fixture 补 unit/unit_id；`test_coop_objects.c` 引入 sync_policy.h 并补 coop_net_my_id/coop_net_object_sample/impact_at 桩）。断言未改。
- 语义修正：`reload_guard_frame` 的 `return;` 改 `return false;`；`enemies_frame` 调用 `enemy_owner(c,e,now,local_busy)` 并对 owner 变化保留 `strike_end`/`motion.stamp` 清理；`build_coop.sh` 保留动态读取 `COOP_VERSION`，EXPECTED_GAMELIB_ID 随上游更新为 2d9ceb7f…；objects `fb_forget(hash)`：通过 `brk_frame` 自然删除后同步清 far-break watch 项（避免同帧 farbrk 先跑导致多留一帧）。
- 本地实测状态核对（game-mod-update 扫描）：本机 Savage Wind 仍是 **0.7.1-beta.1**（`sw-manifest.txt`、extracted/swgame.dll 12-10、swgame.dll.id 82b4531e…）；`Co-op\local\updater.log` 00:19 显示 `user postponed update to v0.7.0`；Linkle 模组 308 文件（397 MB）全部 12-10、与 12-15 备份 md5 相同，**没有新模组版本**；overlay 是 12-21 22:54 由我们的 OVERLAY_VERSION 触发重建，非模组更新。**因此 Co-op 0.7.0 已构建但未安装到 0.7.1 游戏目录**（安装后会因 gamelib.id 不匹配无法启动）；须用户先用 Savage Wind Configuration/SW Update 升到 **0.7.2-beta.1** 并正常启动一次生成新的 `extracted/swgame.dll`（核对 id=2d9ceb7f…），再安装本包。

### 86.2 崩溃修复：跨重启 HLE 指针重置（HLE_REBOOT）
- 取证（4 次 `FATAL: no function at … (lr=7001096d10)`，12-18 23:57、12-21 22:49、12-22 00:18、00:40；垃圾值 f800000070010965 / 1bc320073657266（低4字节 "fres"）/ 746f6f52（"Root"））：崩溃点 lr=`FUN_7101096ce8`+0x28（aim.inc:157 每帧遍历 avatar actor+0x4d8 的 bone-modifier 节点虚函数），x0 节点位于 HLE 堆；x8 从节点 vptr 读出 → 节点首 8 字节被模型/骨名数据覆盖。四次崩溃前都有 `menu: leaving co-op, the game starts again` → `[reboot]`；hle_alloc 为只增 bump，RT_ON_RESET 时 hle_next 回到 HLE_HEAP，但 `coop_reset()` 没有清零 `hair_tex_mem`、`ears.mem`、`wbind.mem` 以及（非 RESETCLEAN 时）`dye_load_mem/dye_str_mem` 等静态 HLE 缓存：`if (!ptr) hle_alloc()` 不再分配，旧 boot 地址被新 boot 的 bmod 节点等复用；`hair_tex_bind`（avatar.inc:3031）向 hair_tex_mem 写 archive ctor/tpath（"fres"）或 `ears`/`dye` 写旧地址，正好覆盖节点 vptr。符合 AGENTS "Reset per-boot state with RT_ON_RESET; do not retain guest pointers across reboots"。
- 修复（commands.inc `RT_ON_RESET(coop_reset)` 等）：无条件清零 `hair_tex_mem=0; ears.mem=0 (+acc/actor/id/shown); wbinds[] 全清 + wb_slot=0; dye_str_mem=dye_load_mem=0;`；并审计全部 hle_alloc 缓存，清零其余跨 reboot 悬挂的静态缓存：`avl`（含 sw_was_anim=-1）、`rip`、`wfx`、`chemfx`、`boltfx`、`champ`、`stasisfx`、`magbeam`、`fik`（avatarfx.inc/roadnpc.inc 中把局部 static 的 `wade_hs/wade_sh/road_talk_mem/dye_args_mem` 提升为文件级以便 reset）。局部临时或已有专属 reset 的指针未动。**证据强度：强（机制与全部崩溃前事件链、垃圾内容吻合），但未实机验证崩溃消失**；若仍崩，下一步按 crash-forensics 建议给 hle_alloc 记录分配区间并比较 x0 与 hair_tex_mem 重叠。

### 86.3 验证
- 完整构建 exit 0（0.7.0 / protocol 128）；exe SHA-256 `93282e5af1df289b096abd0335b2d1333bb4c8e4a62668aa8cce5770f691e5bf`；日志 build-20261222-v070a/v070b.log。
- 18 网络模式（含 multi-farhost）`NET_ALL_OK=1`；crate 0；**13 个独立测试全部 PASS**：beast、downed、downed_die、enemy_event、guardian、korok_dedup、multi、objects、orbcatch、reload、share_idempotency、shrine_korok、yiga_reload。
- 未实机；未安装（原因见 86.1）。

## 87 23:39 传送加载崩溃取证 + 磁力组件指针只读诊断（MAGDIAG2，2026-12-22 02:13）

### 87.1 23:39:15 地图传送加载期 read at 0x8（另一崩溃签名，未修）
- 保全日志 `collected-logs/crash-20261221-2339/savagewind.log:6627–6739`：maptp 对 player 0 箭头按 A → travel 到 H-3/StartPos_Tower10 → `Demo005_0` 起止 → `avatar gone` → `screen dark` → `objects: forgotten` → `[plat] read at 0x8`（host pc `swgame.dll+a576dbc` = guest `0x7000f765cc`+0x1bc，`mov r13,[r13+8]` 且 r13=0；栈全在 main 的游戏事件/场景加载函数 0x7000e95xxx/7001126xxx/7000c3xxx/7000c5xxx/700151xxxx；x6/x7 含 `CameraEventMovePos`）。
- 调用链：`mapmark.inc:265` → `coop_tpbuddy_request` → `tpbuddy.inc` `tp_warp` 的 `guest_call(A_WARP_EVENT 0x7000e81a30)`；加载窗口内 `tpbuddy_frame` 只调 `tp_cover_start`（仅写原子+LOG）；唯一紧邻的写操作是 `AVPUPDROP` 的 `avatar_puppets_release`（avatar.inc:4389–4397 在 `avatar gone` 分支做 11+ 次 `A_DELETE_ACTOR`）。
- 同进程上一局同构建 0.6.9.6/0.7.1 成功完成相同传送两次（20.9s / 21.8s，均有 hairneck）；崩溃局 look=0 无 hairneck、未到 weather/tpcover/Demo005_1。
- 假设：H1（中-强）游戏 0.7.1 guest fast-travel 加载时 `CameraEventMovePos` 链空读，游戏自身间歇 bug；H2（中-弱）AVPUPDROP 在加载开始同帧删 puppet 扰动卸载中的 actor/事件容器（成功局同版本也执行）；0.7.2 release 提到 #1709 fast travel 后 DLSS/FSR/TAA 绑定越界崩溃，但那是渲染绑定路径，与本处 guest CPU 空读不同。
- 下一步（需游戏与实机）：先把 Savage Wind 升 0.7.2-beta.1，在相同存档/目标/DLSS-FSR 配置重复传送 5–10 次，看是否复现及是否出现 `[nvn] ... outside the game's memory: unbound`；若仍复现，用 `SAVAGEWIND_COOP_AVPUPDROP=0`（若源码开关名一致）做 A/B，并在 avatar gone 分支打印 local_in_world()/despawn 计数、崩溃回调 dump x0+0x180/+0x188。本轮未改代码。

### 87.2 磁力持有识别：mgr+0x318 是磁力组件自身 this（MAGDIAG2 只读诊断）
- LEAD-26 调查（只读反汇编 swgame.dll guest `0x7000b99e9c`，host `0x91381c0`）：x0=this 先确认 `[this+8]` 指向对象的 `+0x190`（physics instance）非空，再对 manager `0x7001e15f18` 的 `+0x318` 做 CAS，空时写入 x0；其它位置把它与当前对象/this 比较。因此 **mgr+0x318 是磁力组件 this**，不是 Actor / Havok body / RigidBody；`[this+8]` 才是它所属的 actor（+0x190 为 physics instance）。对象表 `objs[]` 只存 actor/rb/body，所以 MAGDIAG 的 `held by our Magnesis` 永远不匹配。
- 日志证据：`collected-logs/...-2339/savagewind.log:3415` 抓取 `72ece742e8` 报 not in table，而 `:3420` 铁箱 608422654 已从 claim 1→2（说明对象一直留在 objs[]，排除“抓取时尚未入表”）；整局 `held by our Magnesis` 0 次。
- 本轮只加只读诊断 `MAGDIAG2`（objects.inc）：抓取时额外打印 `component <this> owner actor <[this+8]> physics instance <actor+0x190> (shared object: ...)`；**未改任何认领/匹配行为**。下一局若日志显示 `owner actor` 命中 objs 中某对象，再把 `mag_owner == o->actor` 加入 mag_holding 匹配（保留现有 rb/body/actor 三项）。

### 87.3 验证
- 构建 exit 0，exe SHA-256 `551db888c85e65c18a1d2a44c005c4feddbd871c5bbb70ce221da2e7959ced73`（0.7.0/protocol 128）；18 网络模式 `NET_ALL_OK=1`、crate 0、13 独立测试 PASS；未实机；未安装（游戏仍 0.7.1-beta.1，须先升 0.7.2-beta.1）。

## 88 多发送者同 flag 的 world_pend 分源（WORLDPEND_ORIGIN，2026-12-22 02:18）

- **缺陷（AUDIT-SYNC2 #3，代码路径确定）**：`gate.inc world_pend_add_ex` 去重键只有 `(hashid, area, flag)`、不含发送 origin；3–4 人房中 A、B 两 sender 先后发来同一 flag（如两边都触发的箱/任务/进度），接收者 C 当时不在范围：B 的 EV_WORLD 命中 A 的条目 → 覆盖并 `pending_remove(k,k)` 清掉 `pending_by_origin[A]`，只重绑 B。A 的 EV_ITEM 随后到达时 `world_pend_cur` 为 -1 → 落入 `reward_route()->taken == false` 分支直接丢弃 → **A 的物品永久丢失**。
- **修复**：`world_pend[]` 增加 `origin` 字段（`world_ev_origin` 的 0..3 / 本地 COOP_MAX_PLAYERS 归一）；查找/刷新只匹配同一 origin，不同 sender 的同一 flag 各占一个 pending 条目、各自的 EV_ITEM 绑定到各自的 `pending_by_origin[origin]`；同 origin 重复收到仍只刷新自身条目。`pending_remove(k,k)` 与淘汰/5min TTL 逻辑不变。
- **回归**：`tests/test_coop_share_idempotency.c` 新增 `test_a9_world_pend_origin_isolation`：A/B 同 flag → 2 条目且 `pending_by_origin[A]` 仍指 A 条目、`world_pend_cur`（origin A）正确；同 origin 刷新不新增条目。`PASS test_a9_world_pend_origin_isolation`；其余测试全 PASS。
- **验证**：构建 exit 0，exe `bb590f7dc45a4ae6de33ec2795286ec86c96c37e2f5b61c9df251249f1c2ce00`（0.7.0/128）；18 网络模式 `NET_ALL_OK=1`；crate 0；13 独立测试 EXIT=0；未实机；未安装（游戏仍 0.7.1-beta.1，需先升 0.7.2-beta.1）。

## 89 主机 SmallKey 在部分 grant 被拒时仍发送（SMALLKEY2）+ 游戏已升级到 0.7.2-beta.1（2026-12-22 02:46）

- **缺陷（AUDIT-SYNC2 #2）**：`gate.inc acq_send` 原来 `if (acq.keys > 0 && ok)`。host 的 `coop_net_send_grant` 只在**所有** link 都排入时才返回 true；只要一个 guest 的 grant backlog(512) 满，全局 `ok=false`，SmallKey 的 `EV_ITEM` 对**所有** guest 都不发；而 `recon_repair` 的 journal 只有 `acq.items`，不含小钥匙 → 小钥匙丢失（神庙/神兽 KeyLockedShutter 打不开）。guest 侧已有 ACQRETRY 会在成功重试后补发 keys，无需改。
- **修复**：`bool keys_ok = true; if (acq.keys > 0 && (ok || coop_net_is_host())) { ... keys_ok = coop_net_send_event(EV_ITEM,&k,...); }`；日志失败后缀改为 `ok && keys_ok`。host 在部分 link 拒绝 grant 时仍广播小钥匙给能接收的 link（guest 失败仍只靠 ACQRETRY 成功后发一次，不重复）。Note: host 的 `coop_net_send_event` 对每个可接收 link 推入 EVENT_QUEUE，返回任一成功；对 backlog 满的那个 link 仍可能收不到，但不再拖累其他正常 guest，且比原来“全部不发”严格改善。
- **回归**：`test_coop_share_idempotency.c` 新增 `test_a10_smallkey_sent_by_host_despite_refused_grant`（host + send_grant 全失败、keys=3 → EV_ITEM SmallKey x3 仍发出、host 不走 acq_retry）；A8 仍验证 guest 失败时 0 事件、重试成功后才发 key。PASS。
- **游戏已升级**：用户 02:22–02:23 完成 Savage Wind **0.7.2-beta.1**（`sw-manifest.txt` version 0.7.2-beta.1，`SW Update.log`: installed 0.7.2-beta.1 over 0.7.1-beta.1，02:23）；`extracted/swgame.dll` 02:35 重建，`swgame.dll.id` = `2d9ceb7fd82e381e`（与 Co-op 0.7.0 期望一致）。运行中仅有根目录 0.7.2 游戏进程 PID 34500（02:23 启动，非 Co-op 进程），Co-op 进程不在运行；可安全把 0.7.0 包安装到 Co-op 目录。
- **验证**：构建 exit 0，exe `611e1987a1066af597311b77be4b7171597e6549cd55b716b1253d2a0487f43a`（0.7.0/protocol 128）；18 网络模式 `NET_ALL_OK=1`；crate 0；13 独立测试 EXIT=0；未实机。

## 90 换房/换会话时清掉旧房间的待发送 acq 与基线（ROOMACQ，2026-12-22 02:51）

- **缺陷（AUDIT-SYNC2 #4，代码事实）**：`gate.inc progress_room_reset()` 在 session 变化时清了许多状态，但未清 `acq`（最多几秒内由 pouch/wallet 增量产生的待发送 flag/items/keys/rupees）及 `flag_n/pouch_prev_n/rupee_prev/rupee_buf_ns/keys_prev` 基线；若重连/换房后 `placed && here == area_was`，`world_frame` 不会调 `world_reset()`，旧 `acq` 可能被后续帧补满并在新房间被 `acq_send()` 发出去（带旧 area）。这是条件性路径，之前未在实机日志中抓到，但清理是明确的正确性要求。
- **修复**：`progress_room_reset()` 加 `memset(&acq,0,sizeof acq); flag_n = 0, pouch_prev_n = -1, rupee_prev = -1, rupee_buf_ns = 0, keys_prev = -1;`（与 `world_reset()` 语义一致，下一帧重新建基线，不把旧值当新获得）。
- **回归**：`tests/test_coop_share_idempotency.c` 新增 `test_a11_room_reset_clears_pending_acq_and_baselines`（待发 acq 与各基线经 progress_room_reset 全清）；PASS。注：`stand_pending` 是 `wallet_frame` 内 static，未纳入本轮清理（仍残留小边界）。
- **验证**：构建 exit 0，exe `c501704cb9650c1c367e2cabead1133c04b95f148a4f8379a7bd87bfc8a1f94e`（0.7.0/128）；18 网络模式 `NET_ALL_OK=1`；crate 0；13 独立测试 EXIT=0；未实机。

## 91 手持材料“留在原地浮空”只读诊断（HELDDIAG，2026-12-22 03:02）

- 只读代码审查（held-items-audit）结论：
  - 伙伴端看到的浮空材料是 `Dm_CoopW_Item_*` puppet 被冻结残留，不是 co-op 改了本地动画或把真实食材固定住：`held_items_frame` 每帧只写 `ACTOR_MTX/MTX2`，无物理；持有者走远后 `held[]` 清空 → `want` 为空 → `pup_need(...,"")` → `pup_drop`。而 `pup_drop`（avatar.inc:1839–1860）只有 `pup_alive(p) && (local_in_world() || (PUPDEL && 同 area))` 才 `despawn_now`；否则 `forget_actor` 只忘不删 → actor 冻在最后矩阵位置（最可能“原地浮空”机制）。旧 0.6.9.6 无 HELDMATCH 删除逻辑；现版本虽在 `gear_world` 失败时删，仍受此两条件限制。
  - `Item_*` 不走 objects 同步（`obj_name` 不收录），`drops.inc` 对仍手持物只等待/`on_us` 不发（已有 carried/holding 兜底）；`COOP_ANIM_UPPER_CARRY`/`CarryBox` 只写伙伴 avatar，不改本地 Link 动画；名称前缀/长度不会导致浮空（只影响 24–31 字符显示）。
  - 次可能：`drops.inc` 把背包 Hold 材料误判为掉落，伙伴端生成真实 `Item_*` 副本且走远后不发 GONE；以“残留能否被拾取”区分（不能=puppet，能=真实副本）。
  - 若持有者本机屏幕也真留原地：当前代码找不到写路径，需确认是否观察端/双开性能或游戏自身，并用 `SAVAGEWIND_COOP_HELDITEMS=0`、`SAVAGEWIND_COOP_DROPS=0` 对照。
- 本轮只加**只读日志** `HELDDIAG`（avatar.inc held_items_frame 丢弃 puppet 时；需 `SAVAGEWIND_COOP_LOOK_LOG=1`）：打印被丢弃 puppet 名、box 名/`ok`、`pup_alive`、`local_in_world`、puppet area 与当前 area、show；用于实机确认是否 `alive=0` 或 `!in_world`（只忘不删）。未改删除/同步行为。
- 验证：构建 exit 0，exe `e39811030becb985fbc7dac28b50f72e341caa0cd9ca449279fd1e13e5a9fd9e`（0.7.0/128）；18 模式 `NET_ALL_OK=1`；crate 0；13 独立测试 EXIT=0；未实机；已安装到 Co-op 并刷新交付。

## 92 v0.7.0 合并后审计修复（AUDIT-070）：Korok 去重恢复、busy 新鲜度按 runner、rguard 重置、构建依赖/zstandard/CI（2026-12-22 03:22）

- **高：恢复丢失的 `korok_note_shared()` 调用（KOROKDEDUP）**：合入 v0.7.0 解 `gate.inc` 冲突时误选了空 HEAD 侧，导致 `world_event` 设 flag 后不再调用 `korok_note_shared(w.hashid)`（上游 1306fb2 有）；`kor_shared` 永远为空，伙伴新找到的 Korok 会被本机误判为“自己以前已找到”而直接标 found、不播场景（#156 另一半失效）。现恢复：`if (w.hashid && strstr(w.flag, "_Npc_HiddenKorok")) korok_note_shared(w.hashid);` 放在 gdt_set_bool 成功之后。注：`tests/test_coop_korok_dedup.c:99` 只用 strstr 检查声明行存在（假阳性），未改测试。
- **中：ENEMYEVENT busy 新鲜度按 busy runner 自己的链接判定（ENEMYEVENT-FIX）**：`enemies.inc:3979` 原用 `coop_net_remote_enemy_pos(e->hash,...)`（合并样本，3+ 人可能取到另一 guest 的位置），busy guest 停发时可能被判 fresh 而永不收回；改为 `coop_net_enemy_pos_of(gid, e->hash, bp, br, &bage)`。
- **低：HLE_REBOOT 补 `rguard` 清零**：`coop_reset` 清 `rguard_had_world` 但未清 `rguard` 本身；reboot 若发生在 reload guard 期间会残留到 60s 超时（期间 objects/drops/gate 丢事件）。现 `memset(&rguard, 0, sizeof rguard)`。
- **构建：Makefile 依赖补全**：`coop_net.o` 规则补 `runtime/coop/net_budget.h`、`grant_queue.inc`、`departed_damage.inc` 与 `$(wildcard runtime/coop/*.h)`，避免只改这些文件时增量构建不重编。
- **打包：便携 Python 补 `zstandard`**：`build_coop.sh` pip 安装改为 `oead==1.3.0 zstandard`；构建产物 `py/site-packages/zstandard`(0.26.0) 已存在，修复 `make_portable_py.py` 期望但缺失导致 `build_overlay.py` 跳过 SWMM 打包角色 mod 的问题。
- **CI**：`.github/workflows/coop-tests.yml` 模式串加入 fork 的 `contact flow sync`（`multi-farhost` 已有）。
- **未改（低置信/待产品决策）**：①`COOP_VERSION` 仍 128 而 fork 新 shot kind 5–7 会被旧 0.6.9/官方 0.7.0 端的 `coop_shot_view_ok` 拒绝整包——全员必须同 fork 构建；是否升协议号待决策（会破坏与官方 0.7.0 互连，但本来也不兼容）。②`objects.inc` 的 `rolls` 含 socket ball 与 fork `obj_moving_claim_ok` 无近距例外的组合可能让神宫 socket 球在移动 3s 内不能被动接管（待实机确认）；③`story_done` 去重不含 origin；④`stand_pending` 仍为 wallet_frame 内 static；⑤README.zh-CN 版本描述旧（0.7.1/0.6.6）未改。
- **验证**：构建 exit 0，exe `2776919113d0d5185cc4162da31011f2ba2142dabc4648c53da1dc169f51602a`（0.7.0/128，含新 py/zstandard）；18 模式 `NET_ALL_OK=1`；crate 0；13 独立测试 EXIT=0；已安装并刷新交付；未实机。

## 93 人马反复复活死亡（LYNELDORMANT2）+ 地图玩家箭头变回星星诊断（MAPARROW-DIAG，2026-12-22 21:55）

- **用户实机反馈**（新构建 0.7.2/Co-op 0.7.0，PID 16876，guest player 1，host player 0）：“人马反复复活死亡，房主杀了人马我没杀，我传送过来就这样了”。实机日志 `Co-op/play/savagewind.log`（21:42）：`Enemy_Lynel_Senior 1288562591` 循环（67 条）：`attached: life 1/4000, own damage 4000` → `dead in our save but loaded by the other player: not shared, our flag cleared (ok)` → `enemyrag: the partner's killing hit; our copy's life waits for their ragdoll pose` → `its life goes to 0 here after 0.09 s` → `hit by the other player: life 4000 -> 0 (their damage 0)` → `gone (own damage 4000)` → 再次 attached；夹有 `enemy flag MainField_Enemy_Lynel_Senior_1288562591 from the partner (died there): set here; our copy waits to be set up, then dies` 与 `the partner killed it far away; set up here now (life 4000): it dies here too`。
- **根因**：上一轮加的保护逻辑（LYNELDORMANT，客人旧存档死亡 flag 不应杀掉房主活体人马）用 `COOP_ENEMY_LOADED` 判断“对方仍在运行/加载该敌人”；但 `enemy_entry` 对任何有 actor 的条目都置 `COOP_ENEMY_LOADED`（`enemies_frame.inc:134`），房主**已杀死、已休眠（life 1，无 body）**的条目同样带该标志。于是房主每次分享击杀 flag 后，客人将其设为死亡 flag（sk_dead），但再次 attach 时旧逻辑又见 LOADED 而把 flag 清掉 → 游戏重新放置人马（life 1）→ 被杀/收到 partner killing hit → gone → 再 attach → 无限“复活—死亡”。
- **修复（LYNELDORMANT2，enemies.inc）**：`peer_loaded` 增加 `!sk_dead(e->hash)`（sk_dead 为 gate.inc 的本会话击杀记录，由 partner death flag / 自己击杀写入；前置声明 `static bool sk_dead(uint32_t h);`）。伙伴本会话已确认击杀的 flag 权威，绝不再被 DEADSAVE 清除；只有“本会话从未被共享击杀过、仅来自旧存档”的死亡 flag 才按原逻辑让位于仍加载的对方。`sk_clear`（换房）后行为如旧。
- **“玩家的箭头logo变成星星”**（地图）：`mapmark.inc` 的队友箭头是 overlay（ui/menu.mm `coop_arrows_draw`），并隐藏 mapicon 星形 stamp 的 batch 图片；0.7.2 日志出现 `[stamps] 250 stamp objects (were 100)`，且本次日志完全没有 `maparrow:` 输出（`maparrow_frame` 在 `pane_named(batch,"P_StampIcon_00")` / `pane_named(layout,"N_MapStampBtn_00")` / `cnt<=1024`、`idx<cnt`、`vis` 任一不符即 `continue`，回退显示星星）。因未取得 0.7.2 地图 stamp pane 结构，本轮只加只读诊断 `MAPARROW-DIAG`（mapmark.inc，每 10 s 最多一行）：`[coop] maparrow: star slot %d has no arrow (detached …, batch '…' … layout '…' … idx …, cnt …, vis …)`，用于下一局定位哪个条件不满足后再改适配；未改箭头/星星行为。
- **验证**：构建 exit 0，exe `97932ae88c883b1ef220643e59dd7747e24c5c0cf7ccf3451c669504c6a51b00`（0.7.0/128）；18 模式 `NET_ALL_OK=1`；crate 0；13 独立测试 EXIT=0；已安装到 Co-op 并刷新交付；**未实机验证 LYNELDORMANT2**（需退出重开新 exe）。
- 附带观察（未处理）：日志 `[stamps] 250 stamp objects (were 100)` 与 `mapicon: a star of ours was replaced (a save?)` 在每次菜单关闭后重复 20 次（清理并重新放置 1 颗星，星仍能显示）；属 0.7.2 stamp 池变化下的 mapicon churn，待 maparrow 适配时一并处理。

## 94 回退 MAGPROX：恢复“近身更近者”认领例外，修复磁力同步回归（MAGPROX-REVERT，2026-12-22 22:21）

- **用户反馈**：“之前磁力的同步都是正常的，就这几次改动后就不正常了。”
- **回归定位**：git 历史与代码共同指向 commit `9abcca4`（2026-12-19 00:47，NPC/Magnesis 批次）的 `MAGPROX` 改动：旧 `moving_claim_ok` 含有 `(my_d < 2.0f && my_d + near_margin < owner_d)`（近身且比远端 owner 更近者可以在对方物体移动时认领）；该提交以“旁观者抢 Magnesis 物体导致抽搐”为由删除了这个例外，只保留 `holding || mag_holding || frozen || gyro_driving` 主动交互豁免。但 **2026-12-22 MAGDIAG2 反汇编已证明 `mgr+0x318` 是磁力组件 this，不是 actor/rb/body，`mag_holding` 对真实磁力抓取永远为 false**（日志 `held by our Magnesis` 0 次）。于是对方正在移动的物体，我方用磁力拉/接管时既不满足 mag_holding，也失去了近身例外 → `moving_claim_ok` 恒 false，无法认领，物体被对方位置拉回/各端不同步。这正是 MAGPROX 删除例外后引入的回归；旧行为（0.6.9.x/上游）磁力同步正常。
- **修复**：`obj_moving_claim_ok(shrine_calm, remote_moving, local_active, my_d, owner_d, near_margin)` 恢复近身例外 `my_d < 2.0f && my_d + near_margin < owner_d`；`objects.inc` 恢复 `bothnear_c`/`near_margin`（`SAVAGEWIND_COOP_BOTHNEAR`，owner 在 3 m 内时额外 1 m 余量）。仍保留“远距离旁观者不能抢移动中物体”的约束；真正的 MAGHOLD2/MAGSEND 在 MAGDIAG2 确认前仍不生效。
- **回归**：`tests/test_coop_contact.inc` 断言更新：远距旁观者仍不可抢；近身（1.2m vs owner 4m）可接管；2.2m 不可；1.5m vs owner 2.6m 且 BOTHNEAR 余量 1m 可；1.2m vs 2.0m 余量 1m 不可。全部 PASS。
- **验证**：构建 exit 0，exe `d49e431fe1a9afddc0e83afc809f44d9274e336b3b306a5f5b68a8c78e97648d`（0.7.0/128）；18 模式 `NET_ALL_OK=1`；crate 0；13 独立测试 EXIT=0；已安装并刷新交付；**未实机**（请重启后测试磁力拉取/接管）。
- 注：本轮构建同时包含上一轮的 LYNELDORMANT2 与 MAPARROW-DIAG（`e3db6d0`）。

## 95 依盖队总长（Master Kohga）卡原地/打不出伤害：实时日志取证 + BOSSLOG 只读诊断（2026-12-22 23:02）

- **用户反馈**（旧运行进程 PID 16876，0.7.2 + Co-op 0.7.0 早期 exe 27769191，21:19 启动）：“这个boss卡原地不动，打他也没伤害”，截图标题“依盖队 总长 可盖大人”。
- **日志取证**（`Co-op/play/savagewind.log`）：该 boss = `Enemy_Assassin_Senior 2126854204`（base life 300；主机播放的 AS 为 FlyMove/Wait/CallBallFirst/FirstIronMagicLoop/BarrierFirst/Bury 等 Kohga 招式）。
  - 53341 客人端重新 `attached: life 1/300, own damage 0`（休眠态）；53342 `weaponsync: not ready here yet (not set up (dormant)): waits`。
  - 53619 收到远端伤害 `hit by the other player: life 300 -> 202 (their damage 98)` → `follows the other side (AI off; own AS was FlyMove)`；随后播放主机 AS。
  - 之后所有权在房主与客人之间反复切换：53771 `this side runs it now (AI on)` → 53830 `follows the other side` → 53917 `this side runs it now` → 53969 `follows the other side` → 54148 `follows the other side`（每次 AI on/off 伴随 target 重选、动画接管与 `enemy_takeover_clean`；无明确原因日志，推测为 host 的 enemy_owner/aggro/busy/距离选择反复改派或双方规则不一致，未证实）。
  - 用户自己的命中迟迟没有出现 `hit here`；直到 54189 才有 `hit here: life 176 -> 174 (own damage 2)` + `our hit ... sent`；54191 `local event runs: own AI restored (ENEMYEVENT)`；54204 gone；54242 再次 attached life 1/300 + `dead in our save but loaded by the other player: our flag cleared`（旧 exe 的 LYNELDORMANT 问题，新 exe 已加 `!sk_dead` 修复）；54429 伙伴击杀 flag 到达，54432 `hit here: life 174 -> 0 (own damage 176)`、`died here: its flag ... goes to the partners`；55979 gone、56026 再次 attached life 1/300、56027 `dead in our save (dormant here): told to the partners`。
  - 同期日志有大量 `MainField_Enemy_... from the partner (died there): no such game flag; local copy not loaded here yet (SESSIONKILLS)`（8392 条 `enemy flag`），为 host 的 SESSIONKILLS 重放；帧率一度跌到 9.7 fps（max 590 ms），属于性能下降但与本 boss 卡死的因果未证实。
- **结论/边界**：目前只能确认 boss 端是**休眠态重新挂接 + 所有权频繁在主机/客人之间翻转**，尚不能证明用户看到的“原地不动/无伤害”是位置同步（enemy_follow 未更新 body/矩阵）还是所有权翻转打断 AI/判定。旧运行 exe 不含上一轮 LYNELDORMANT2 / MAGPROX-REVERT / MAPARROW-DIAG；需重启新 exe 再观察。
- **本轮只加只读诊断 BOSSLOG**（enemies.inc，续用 minipos 每秒一行）：当 `Enemy_Assassin_Senior` 处于跟随态时打印 body/矩阵/copies/shown 位置与 AS；若找不到 body 额外打印 `[coop] bosspos: ... NO body, actor at ... | shown ... | AS ...`。未改任何战斗/所有权行为。
- **验证**：构建 exit 0，exe `d4ab457a1f6dfbc6b85696a03744f6f6eb7d1fb5a424de620fd9fc9dab6b422e`（0.7.0/128）；18 模式 `NET_ALL_OK=1`；crate 0；13 独立测试 EXIT=0；已安装并刷新交付；未实机。

## 96 复盘教训：主观臆断导致磁力同步回归（MAGPROX，2026-12-22 23:13）

- 经过：用户 12-18 报告“磁力控制物体抽搐”，助手据代码推测“旁观者更近就抢走远端移动物体、持有者又拒绝接管”为根因，在 `9abcca4` 加入 `MAGPROX`，删掉了原有 `my_d < 2.0 && 更近` 的近身认领例外（当时并未用日志/反汇编证明该机制；后来 MAGDIAG2 反汇编证明 `mgr+0x318` 是磁力组件 this、`mag_holding` 对真实抓取永远为 false，原猜测的“持有者拒绝接管”分支根本不会触发）。结果 12-22 用户报告“之前磁力同步都正常，就这几次改动后不正常”：远端正在移动的物体既没有 mag_holding 豁免、又失去近身例外，磁力接管被永久阻断。回退 MAGPROX 恢复原例外后（`cba3a20`）回归解除（待实机确认）。
- 教训（用户要求牢记）：
  1. **没有证据不改行为**：不要因为代码“看起来像噪声/多余例外”就删掉原有兜底；先拿日志、反汇编或最小实验证明它确实在错误路径上。
  2. **先证明再修**：pointer 类型、字段偏移、调用语义必须由游戏行为/反汇编/运行时探针证实（如 MAGDIAG2），不能凭注释/命名推断；以未证实机制为前提的“修复”即使逻辑自洽也可能把正常功能改坏。
  3. **用户说“以前正常、最近改坏”时**：第一动作是 `git diff/log` 定位近期改动并评估回退/恢复假设性变更，保留原有工作路径，再谈加固。
  4. **保留兜底 + 回归断言**：任何收紧类改动（去掉例外、降低容错）必须同时写覆盖“原本能工作”的回归测试；本次已补近身认领断言，但应更早写。
  5. 决策文档要区分“假设”与“证据”；假设性改动被证伪时必须及时回退并在 §/LEAD 记录，而不是叠加更多补丁。
- 后续纪律：每项行为修改前先回答“原有哪条正常路径会被删/改？证据是什么？如何用回归测试证明旧行为不退化？”；无法离线证明的，只加只读诊断，不改同步/战斗/物理行为。

## 97 合入上游 v0.7.1（协议 129，2026-12-23 00:00）：城堡战/地图箭头/分屏小地图、Magnesis 立即接管与官方经验（§97.1–§97.4）

### 97.1 上游范围与机制（`1306fb2..a9ba56f`，tag v0.7.1，6 commits，35 文件 +1054/-92）
- 版本 **0.7.1 / protocol 129**（要求 Savage Wind 0.7.2-beta.1；**不兼容 0.7.0 及更旧**，全员需 0.7.1；`OVERLAY_VERSION='2026-12-22-carryballs'`，下次启动触发 overlay 重建）。
- **地图/小地图箭头（#167）**：Savage Wind 0.7.2 将 `STAMPS_ICONS` 从 100 扩到 **3000**（`[stamps] 250 stamp objects (were 100)`，batch `cnt=3000`）；旧代码 `cnt>1024` 健全性上限把整套箭头路径拒绝 → 回退显示星星图章。上游 `mapmark.inc` 改为 `cnt > 2*STAMPS_ICONS`、`mapicon.inc` 改为 `cap > STAMPS_MAX`；分屏 HUD 小地图箭头跟随 HUD 缩放；修复 `Teleport to partner` 误放 stamp。**学习：任何池/批次数上限不能写死旧容量，必须绑定游戏侧常量；0.7.2 扩容后旧上限会静默禁用功能。**（我此前加的 MAPARROW-072 诊断已定位同一根因，上游修复直接覆盖；本地临时补丁已丢弃。）
- **Magnesis 立即接管（#159，#159 Magnesis）**：官方在 `objects.inc` 新增 `obj_magnesis_held()` 使用 `mgr+0x318` component 与 `+0x320` body wrapper（`MAGKEEP` 在 +0x320 短暂清零期间保持 body 直到 component 变化），新近邻/持有者可直接抢过金属物体；`mag_holding` 时若本地尚未拥有就按当前代+1 认领，**已拥有时不因远端更大代而抬代**，释放后远端较新 claim 重新接管（我 fork 之前的 MAGHOLD2 re-assert 抬代语义与此冲突，已按官方恢复，`tests/test_coop_objects.c test_magnesis_takes_over` 通过）。`obj_mag_there`（4 m 内旋转/速度转向 `MAGKEEP`）与 `CHAINED` 链条/矿车/磁力转向融合，`goto driven` 修复避免绕过 `have_put` 更新。
- **BOSSHOLD（#159，Ganon 冻结）**：城堡 Boss/Ganon/四神兽 `Enemy_SiteBoss_*` 换手后新侧 AI 在 Wait/Walk/Power 等非战斗动作中冻结 14–58 s；官方让持有者在战斗中继续持有（`boss_hold`：GanonBeast 700 m，其余 100 m；`Enemy_Ganon`/`Enemy_GanonBeast`/`Enemy_SiteBoss_*`），目标规则转向另一玩家，`enemy_owner`/`enemy_pick_guest`/`stal_lock` 使用 `boss_hold`，`stuck_oneshot` 加 `boss_on(e)`，`enemy_target_frame` 战斗判定加 `boss_on(e)`。`SAVAGEWIND_COOP_BOSSHOLD=0` 关闭。已在冲突解决中并入 fork（保留 ENEMYEVENT/LYNELHOLD/GUARDIANPICK opt-in/GAMANDAGE 等）。**这是官方对我此前 BOSSLOG（Kohga 卡原地/换手）同类问题的正式修复，优先采用官方。**
- **FACEAXES**：Enemy body 方向轴只写 `+0x190` z 轴会让不重建的物理 body（神兽）在转向后剪切（x 轴旧值，里外翻转变红）；上游写完整 3×3（`+0x170/+0x180/+0x190` 三列）由四元数生成，`SAVEGEWIND_COOP_FACEAXES=0` 回退。
- **BEASTWP（#159）**：新 `COOP_EV_BEAST_WP` 事件与 `beastwp.inc`，神兽弱点/机关（Dark Beast Ganon 弱点对双方打开等）跨端同步；`gate.inc` 加分发；`commands.inc` 加 dev 命令。
- **Hyrule Castle/Ganon（#159）**：Ganon 不再在交接中站桩 40 s；Dark Beast Ganon 弱点双方可见；死亡/加载回来的伙伴能看到结束场景；Shared progression 开启时若伙伴已解放神兽则跳过城堡 Blight；金属矿车共享（城堡/死亡之山，Magnesis 可拉）。
- **其它**：PR #164 伙伴可见真实 orb/ice block/snowball/skeleton head；PR #161 Live world in menus（从背包拿的食物留在 Link 手上、开箱被打不再连按 B）；#165 断线/大包丢失恢复（`MTUCHUNK`、静默 guest 返回、Steam 失败会话）；#163 更安全 spawn（验证 guest creator 指针、`spawn_heap`）；#162 退出语音；#167 宽屏分屏 HUD/小地图；PR #158 神龛铁板/灯/链球不再跳动。
- **fork 保留**：ENEMYRESERVE/ENEMY4P/FARSHARE、per-origin `reward_route()`、RECON、STORYGUARD（外层 quest 内层 Demo 不广播；采纳上游 `CASTLELOST` 与 `story_hold`）、NPCMULTI、NETSAVE2、HELD2、OBJBODYRELINK、PLAYERROD、HLE_REBOOT、LYNELDORMANT2、MAGPROX-REVERT、HELDDIAG、MAPARROW-DIAG、BOSSLOG、MINIFLOORLOG 等；STORYGUARD 与上游新 `story_hold` 并存（`STORY_HOLD_NS 120000000000ull` 补回）。
- 事件号：上游 `COOP_EV_BEAST_WP=56` 与 fork 原 56/57 冲突 → fork `COOP_EV_WORLD_REPLAY=64`、`COOP_EV_WORLD_REQ=65`；RUPEE_SHARE=63，其余不变；总事件类型仍 ≤0xff。

### 97.2 冲突解决（6 文件 UU）
- `.github/workflows/coop-tests.yml`：合并运行全部 23 模式（官方新增 `multi-dish* names rejoin utf8` + fork `contact flow sync`）。
- `Co-op/build_overlay.py`：`OVERLAY_VERSION` 采用官方 `2026-12-22-carryballs`（fork PLAYERROD 的球 puppet 资产保留）。
- `runtime/coop/story.inc`：采用官方 CASTLELOST + `story_hold`（`story_in` 直接写），补 `STORY_HOLD_NS`。
- `runtime/coop/enemies.inc`：并入 BOSSHOLD helpers/`lock`/stal_lock，保留 fork `ENEMY_EVENT_POS_MAX_AGE`、GUARDLOCK/firing 逻辑。
- `runtime/coop/objects.inc`：合并官方 MAGKEEP/CHAINED/HELD2/JUMPSOFT/OBJANG；`mag_holding` 认领与释放后接管按官方（见 97.1）。
- `runtime/coop_net.c`：采用官方 link_kept/atomic stop/转发到目标/广播 link_push/移除 fork 静默 guest FORGET；保留 fork 诊断发送周期字段。上游 `link_world` 现在要求 `conn_recent(now)`，测试夹具补 `conn[].last_ns`。
- 测试适配：contact/flow/sync 补 `conn[].last_ns=plat_now_ns()`；flow_grants 期望中继 ITEM 改走 out 队列（`wl[1].queued == GRANT_BACKLOG-8 && out_count == GRANT_WINDOW+1`）；objects loose ball 断言语义适配 OBJANG 默认开；`MAGHOLD` 恢复官方（`o->owner != 1` 才认领，不因远端更大代抬代）后 `test_magnesis_takes_over` 通过。

### 97.3 验证与产物
- 完整构建 exit 0；最新 exe SHA-256 **`537365e49910a51cdfd132313cdffb88eae3ead50a087ab2062e45d67a23e804`**（0.7.1 / protocol 129；构建日志 `botw-coop-research/build-20261222-v701b.log`）。
- 18 网络模式 `NET_ALL_OK=1`（`contact flow multi-handover multi-objects rejoin multi multi-guest multi-world multi-world-guest multi-target multi-target-guest multi-dish multi-dish-guest multi-objects-guest events sim sync multi-farhost`）；crate 0；13 个独立测试全部 EXIT=0（beast/downed/downed_die/enemy_event/guardian/korok_dedup/multi/objects/orbcatch/reload/share_idempotency/shrine_korok/yiga_reload）。
- **未实机**；用户正在玩游戏，**暂不安装**（用户要求更新好先别安装）。交付包已同步 0.7.1，安装待用户发话；安装时需全员同 0.7.1/protocol 129 并完整重启，首次启动会因 OVERLAY_VERSION 变化重建 overlay。

## 98 官方 v0.7.1 修复方式对照与我的失误复盘（2026-12-23 00:10）

### 98.1 官方的修复角度（读 `1306fb2..a9ba56f` diff/代码）
1. **上限跟随游戏常量，不写死魔数（地图箭头 #167）**：Savage Wind 0.7.2 将印章批次 `STAMPS_ICONS` 从 100 扩到 3000（日志 `[stamps] 250 stamp objects (were 100)`，运行时 batch `cnt=3000`）；旧健全性检查 `cnt>1024` 静默拒绝所有箭头 → 回退成星星图章。官方改 `cnt > 2*STAMPS_ICONS`、`cap > STAMPS_MAX`，并在注释写明版本变化。**教训：容量/上限要绑定数据源常量；功能完全失效先怀疑自己的拒绝条件。**
2. **先读懂引擎字段与生命周期再改（Magnesis MAGKEEP，#159）**：反汇编验证 `mgr+0x318` 是磁力 component 自身，`[+8]` 才是 owning actor，`mgr+0x320` 是物理 body wrapper；实际观察到抓到物体后 `+0x320` 会短暂清零而 `+0x318` 保持，于是 `MAGKEEP` 在 component 不变期间保留旧 body。接管只在 `owner != 1` 时按 `max(本地代, 远端代)+1` 认领；**已持有时不因远端更大代抬代**，所以松手后远端较新 claim 能自然接回（官方测试 `test_magnesis_takes_over` 的 let go 断言）。另有 `obj_mag_there`（4m 内被对方磁力控制的物体）与 CHAINED 链条/矿车转向。**教训：字段身份和瞬态由反汇编/实机日志确认；抓取-释放的归属转换要完整定义。**
3. **从状态转移日志归纳竞争规则（BOSSHOLD，#159）**：官方发现城堡 Boss 在 Wait/Walk/Power/Down 等非战斗动作间一旦换手，新侧 AI 冻结不动 14–58s；根因是平静距离规则在非战斗 AS 时把 Boss 换手。修复不是调阈值，而是战斗中保持同一 runner（`boss_hold`：神兽 Boss 100m、GanonBeast 700m）并把目标转向另一玩家。**教训：找到破坏状态的那次转移，在转移条件上加锁。**
4. **搞清物理数据布局（FACEAXES）**：body 转向只写 `+0x190` z 轴时，不重建的 body 保留旧 x 轴 → 剪切变形“变红”；官方写完整 3×3（`+0x170/+0x180/+0x190` 三列）。对照我 MINIFLOOR 的“看到注释说有多个位置副本就四份全写”：官方先确认每个字段的含义与读写者，再写最小正确集合。
5. **过场等待做成有界协调状态机（CASTLELOST / story_hold）**：一次只允许一个过场等待；Boss 死亡场景被另一场景挤掉时用 `castle_missed` 记录并后续补齐；`story_hold` 上限 `STORY_HOLD_NS`，对端离开/死亡即退出，能处理同场双开/互相等待。**等待既不是全删也不是永久阻塞，而是有界、有退出条件、有补偿。**
6. **从输入/菜单与会话生命周期找根因**：PR #161（暂停菜单 Hold 过渡、开箱演示时连按 B）、PR #162/#163（退出语音、guest creator 指针校验 + `spawn_heap`）、#165（中途丢大包恢复、静默 guest 归还、Steam 会话与分片槽保护）。**教训：很多“同步 bug”其实是原游戏状态机/资源生命周期的边界被多人触发。**

### 98.2 对照我的失误
- **地图箭头**：我最初先归因旧 overlay/未重启；加 `MAPARROW-DIAG` 才拿到 `cnt=3000` 的实证，但接着只想把 1024 改成 65536（魔数换魔数），没有关联 0.7.2 的 `STAMPS_ICONS` 扩容，也没有先看官方是否已修；本地未提交补丁随后在 merge 时被丢弃，白做一轮。教训：拿到异常数值要追“为什么是这个数”，并先查 upstream。
- **磁力（最严重）**：`obj_magnesis_held` 把 `+0x318` 当成 body 却未验证，导致 `mag_holding` 永不成立；在日志已有 6/6 `not in the shared table`、0 次 `held by our Magnesis` 的反证下，我仍基于“旁观者会抢移动中物体”的假说删掉原有近身认领例外（9abcca4 MAGPROX），把用户原本正常的磁力接管弄坏；MAGHOLD2 再在已持有时把本地代抬到 remote+1，破坏释放交还（官方测试 let go 断言当场暴露）。教训：被视为“清理”的改动必须先证明；零命中先怀疑自己的指针假设；官方测试失败先把 fork 私有改动当嫌疑人。
- **MINIFLOOR**：凭注释与猜测把四个位置副本全写，被用户批评“主观推断修复”是正确的；之后只留只读 `minipos` 才符合证据纪律。官方 FACEAXES 说明应先弄清每个字段读写者与物理重建路径。
- **Boss/过场**：我只做到 `BOSSLOG` 观测和 LEAD 登记，没有继续从日志抽状态转移条件；官方直接给出 BOSSHOLD/CASTLELOST 的机制级修复。诊断有价值，但应推进到规则修复。
- **反复让用户重启/给日志**：本机可直接读 `play/savagewind.log` 与 `savagewind.prev.log`，我却多次先让用户操作，引起明确不满。能本地取证就先本地取证。
- **记录纪律**：出现过文档先写“已安装/已推送”但操作未完成、测试循环被 `| head` 截断掩盖编译失败而误跑旧 exe、merge 后未重建导致 exe 与源码不一致。必须：先操作后记录；编译/测试各自检查退出码；最终 exe hash 必须与最终 HEAD 源码对应。

### 98.3 之后固定检查清单
1. 修复前先看 upstream 最新 diff/CHANGELOG/测试，能采用官方修复就直接采用，保留 fork 仅限独立既有功能；有冲突以上游行为为准并跑上游测试。
2. 对每个数值/上限/偏移：来源是游戏常量、结构体还是实证？扩容或边界改变会怎样？
3. 对每个字段：谁写、谁读、何时重建/清零、有几份副本？未验证不写入。
4. 对每个等待/重试：有界、可取消、对端退出/死亡能结束、丢失可补偿。
5. 对每个所有权/代：活跃持有如何声明、释放如何交还、并发争抢如何收敛；测试必须包含释放。
6. 先读本机日志/反汇编排除自己的假设，现有资料够用就不要求用户重启。
7. 每个结论对应工具实证；文档与交付在构建/安装/推送实际完成后再写；未实机必须明说。

## 99 按官方 v0.7.1 经验回查此前修复（AUDIT-V071，2026-12-23 00:17）

- **已按官方改正**：删除 `stuck_oneshot()` 中 GANDAMAGE 的 `Damage_Last` 分支（曾对所有敌人生效）。官方 v0.7.1 BOSSHOLD 已把 `boss_on(e)` 加入 `enemy_stuck_start` 且由 `boss_hold` 在战斗中保持同一 runner，Boss 的 Damage_Last 卡顿已被官方覆盖；非 Boss 的 Damage_Last 本就不该被踢。保留 LYNELROAR 的 `Roar`（2026-12-18 实机日志 40 s 卡 RoarLoop 的证据）。
- **MAGPROX 复盘经官方证实**：官方 v0.7.1 `objects.inc` 的 `moving_claim_ok` 明写 `(my_d < 2.0f && my_d + near_margin < owner_d)` 近身例外——与我 9abcca4 删除它导致磁力回归、cba3a20 恢复后一致；本次合并采用官方 `obj_magnesis_held()`（`+0x318` component / `+0x320` body，MAGKEEP）并移除 fork 的 MAGHOLD2 抬代（只 `owner != 1` 时认领；释放后远端更新 claim 接管，`test_magnesis_takes_over` 通过）。
- **官方已覆盖的旧问题**：地图/小地图箭头回退成星星（0.7.2 `STAMPS_ICONS=3000`，旧 `cnt>1024` 拒绝；官方 `2*STAMPS_ICONS`/`STAMPS_MAX` 修复，我此前本地 1024→65536 临时补丁已丢弃）；Boss 换手冻结（BOSSHOLD）；过场丢失（CASTLELOST/story_hold）；神兽转向剪切（FACEAXES）；Magnesis 接管（MAGKEEP + 近身例外）。
- **官方 v0.7.1 未涉及、仍为 fork 独有的先前修复**（均仅离线、未实机，保留并标注风险）：OBJBODYRELINK、LYNELDORMANT2、HLE_REBOOT、PLAYERROD（新增 shot kind 5–7，官方端不识别，全员须同 fork SHA）、WOODFIX、HELD2/HELDMATCH/HELDDIAG、TPSWIMGUARD、COOKPOTGUARD、AVPUPDROP、NPCTTL/NPCSEND/NPCKEEP/NPCSTEP/NPCPUT、WILDORIGIN、STORYOLDEST、SAVEGUARD-2、FARARROW-HEAD、GUARDBUSY、ACQRETRY、STORYMATRIX、VAHICE/VAHWATER2/STASISCLAIM/STASISPRIO、MAPARROW-DIAG/BOSSLOG/MINIFLOORLOG（只读诊断）。
- **仍未解决**：LEAD-24 手持食材/材料走远后残留于原地（官方 v0.7.1 未修，HELDDIAG 仍需复现日志）；LEAD-27 Guardian Mini 卡地底/抽搐（仅 minipos 诊断）；Kohga Boss 卡原地（BOSSHOLD 是否覆盖 Enemy_Assassin_Senior 未验证——boss_name 只匹配 Ganon/GanonBeast/SiteBoss_*，Kohga 不在内）；玩家法杖火/冰/雷弹可见性（PLAYERROD 未实机）；地图箭头与 Magnesis 官方修复待实机。
- **验证**：移除 GANDAMAGE 后重编 exit 0，18 网络模式 `NET_ALL_OK=1`，crate 0，13 个独立测试全 EXIT=0；新 exe SHA-256 `1fa13bfb525d961f027e68f963cf6a8864f9d0b4e9ae9d3297f11f3c375f7cac`（0.7.1/129）；**按要求仍未安装**。

## 100 合入上游 v0.7.2：卡死存档恢复、移动插座球、HOSTAUTH/跷跷板/燃烧覆盖物、JUMPWAKE（550c359，2026-12-23 11:30）

### 100.1 上游范围
- `upstream/main` `a9ba56f..550c359`（tag **v0.7.2**，3 个提交：`a11e7e2` hostsave #126、`d1ad52a` objects PR #169、`550c359` 发布提交）；应用版本 **0.7.2 / protocol 129**（与 0.7.1 互通，但修复要全员更新）；要求 Savage Wind 0.7.2-beta.1。19 文件 `+647/-52`。本 fork 除 `runtime/coop/objects.inc` 与 `tests/test_coop_share_idempotency.c` 外全部自动合并。
- **#126 卡死存档（SAVEREC/GDTQ，`runtime/coop/beast.inc`、`hostsave.inc`、`gate.inc`、`coop.c`）**
  - `GDTQ`：`gdt_set_bool`/`gdt_set_s32` 在 `coop_save_busy()` 期间不再直写，而是进 `gdtq[256]`（同 flag 新值覆盖旧值；满或名称过长则直写）；`gdt_get_bool`/`gdt_get_s32` 对排队项返回排队值（read-your-writes，避免重复计数）；`gdtq_frame` 在保存结束后一次性写出并日志；`CurrentRupee`/`CurrentHart` 直接写；`SaveProhibition` 不入队；`revive_frame` 的 `reloadsync_apply` 在保存中等待；`coop.c` 在 `revive_frame` 后调 `gdtq_frame`。
  - `SAVEREC`：`hs_stuck_watch` 记录 GSM/KSM 状态历史；`hs_is_save_state` 仅把真正等待 KSM 的状态（2/3/11–13，及带 gdt_c18 bit 0x100000 的 28/29）视为卡死；`kb==0 && scene==0` 且**无状态进度**连续 25 秒后才自动恢复：调游戏自己的 save icon 关闭函数 `0x70013f6800`、清 gdt 锁 `0x100000`、清 GSM flags `& 0xf87f`、状态置 0、清 `hsv` 进行中标记并日志；`SAVAGEWIND_COOP_SAVEREC=0` 关闭。上游说明玩家侧触发原因未知，手工造卡死验证过。
- **PR #169 神龛对象（`runtime/coop/objects.inc`）**
  - `HOSTAUTH`（默认开，`SAVAGEWIND_COOP_HOSTAUTH=0`）：神龛内对象默认所有权以 host 为准；水/平台/接触抖动等被动漂移不再被非交互 follower 抢走；Carry/Magnesis/Stasis/Tilt、近身推、远距离爆炸（>0.65 m）、神龛深渊复活传送（`my_d>3 && dist>10` 只 rebase `rest` 不 claim）等主动交互仍可立即取得；`shrine_float` 让神龛内可漂浮物也享受 RIVERFLOAT 的漂移停留；`RIVERFLOAT` 的 `drift_ns` 在 `mag_there`（对方正在用 Magnesis 拿）时清零。
  - `SEESAWLOCAL`（默认开，`SAVAGEWIND_COOP_SEESAWLOCAL=0`）：跷跷板等 `*Seesaw*` 平时各端本地物理，不同步；仅 Stasis 冻结时共享；释放后本地 owner=0。原因：每帧 `rb_set_transform` 写自由摆动跷跷板且无角速度，会破坏 Havok 角色控制器接触（Link 直接穿过板子）。
  - 移动/固定 `AncientBallSwitch*` 插座球 `SOCKSEAT`（默认开，`SAVAGEWIND_COOP_SOCKSEAT=0`）：在本地追踪插座 actor（`SOCK_MAX=16`，位置/速度，速度上限 `OBJ_VEL_MAX`），当远端球位置/速度匹配本地插座（`sock_near_remote`: 水平<0.7m、高度差 -0.5..4.5m、速度差<0.8 m/s）350ms 后，把球体一次性放到本地插座上方 0.4m 并以插座速度释放（`rb_fix` 解除），让本地物理随本地移动平台携带球，避免两端 RailLift 相差 0.2–0.4m 时每帧世界空间写入把球压进石板、蓝/黄插座闪烁；检测本地把球打出（>1.4m 而远端<1.3m）后接管；远端离开>1.8m 持续 0.5s 或 >3m 后退出 seated 恢复跟随；park/unpark/carry/stasis/强接管/换主时清 `sock_*`。
  - 燃烧覆盖物：`brk_is_burn_cover`（`DgnObj_IvyBurn`/`Obj_Plant_IvyBurn`/`Obj_IcicleMountainThorn`）进 `brk_delete_only`/`brk_only_name`；木制木板 `DgnObj_BoardWood*` 仅 delete_only（仍作物理对象共享）；远距未掉血消失的 farbrk 判定加 `overworld &&`（神龛内不会因距离流加载卸载，且燃烧物满血消失）。
- **JUMPWAKE（`runtime/coop/evcalm.inc`、`coop.c`）**：伙伴在视野内远距传送后旧模型残留在原地（游戏对视野外 actor 不更新 model）。`jumpwake_frame` 每帧收集本地 avatar、其余 `multi_ctx` avatar 及其装甲/装备/手持/滑翔/箭袋 puppets，若 actor 的 model（`actor+0x4e0` 的矩阵 `+0x58`）距 actor >3 m，则调用游戏自己的模型更新 `0x7001525f3c`（actor 矩阵→model、骨骼）一次；残留 10 帧时日志一次；`SAVAGEWIND_COOP_JUMPWAKE=0` 关闭。上游记录先试过跑 job、清视野外标志（`+0x518`、`+0x520`、detail `+0x598`）均无效或只动身体留头发衣服；调用点必须在帧钩子中而不是 actor 最后一个 job（puppet 的 job 视野外不跑）。
- **Mac 分屏 #132**（macOS-only 文件，Windows 构建未验证）：裁切刘海、去除两半阴影等。
- 合并冲突处理（保留 fork 独立功能、官方修复照单采用）：
  - `objects.inc` C1 farbrk `unhurt`：采用上游 `overworld &&` 规则（覆盖仓内 TBox/火/神龛情况；fork 旧 `TBox_` 名字排除删除）。
  - C2 多玩家换主判断保留 fork `(ro.pid != opid || ro.gen != gen)`（3+ 玩家同 pid 换代也重置），并在其前保留上游新 `sock_*` 清零。
  - C3 RIVERFLOAT：采用上游 `river_env/float_kind/river/shrine_float`；fork 旧 TBox/Iron/Metal/Steel 名字排除由官方 `mag_there`+HOSTAUTH 规则取代（audit 项，见 100.3）。
  - C4 跷跷板：采用上游 `seesaw_local` 块，同时保留 fork 的 `o->motion.sample = 0` 条件并加入 `|| seesaw_local`。
  - `tests/test_coop_share_idempotency.c`：保留 fork `coop_save_busy()` 返回 `fake_save_busy` 的 stub，并加上游 `gdtq_put` stub。

### 100.2 学习到的官方经验
1. **待写状态要有 read-your-writes 视图**：GDTQ 不只延后写，还让 `gdt_get_*` 读到排队值，否则同一帧后续判断会依据旧值重复写/重复计数；保存结束一次性刷新并日志；钱包/血量这种持续变化的 s32 不排队；队列有上限、按 flag 去重、新的直写要移除旧排队项。
2. **卡死恢复要基于引擎状态机证据**：区分哪些 GSM 状态真等 KSM（2/3/11–13/28–29 且 lock bit）、只在该条件下由空闲 worker+无进度 25s 触发、调用游戏自己的失败收尾路径（icon 关闭、lock/flags/state 清零）并清宿主状态；先日志记录 12 条状态历史和线程，再恢复。
3. **默认所有权与主动交互要分层**：HOSTAUTH 用“host 默认 + 主动交互租约”替代单纯距离/抖动判定；远距离位置突变（深渊复活传回 55m）不能当玩家移动——`my_d>3 && dist>10` 只 rebase，不抢所有权；这是会写进以后物理同步的通用原则。
4. **移动平台上的插座球不能每帧世界空间强写**：两端平台仅差 0.2–0.4m 也会持续压进石板；识别本地插座、一次性安放到本地插座并交给本地物理，靠远端相对插座的位置/速度判断离开或被打出。
5. **回补游戏自身未跑的逻辑，要用游戏自己的更新函数**：JUMPWAKE 最终用 `MODEL_UPDATE 0x7001525f3c`；之前跑 job/清标志失败，因为 puppets 视野外不跑 job；调用时机要在帧钩子（覆盖所有 actor）；
6. **不要把自由摆动关节物理当普通刚体每帧写**：跷跷板/木板的角色控制器接触依赖物理完整性；只在 Stasis 冻结时共享，其余各端本地模拟；木板燃烧仍保留物理共享。
7. **新静态状态必须跨 reboot 审计**：见 100.3。

### 100.3 AUDIT-V072（合并后审计，确保没有改错）
- **已修：GDTQ 队列跨 reboot 悬挂**。`gdtq[256]/gdtq_n` 是静态状态，v0.7.2 没有在 `coop_reset` 清；若旧局保存中排队了 flag，随后菜单退出联机触发游戏 reboot（HLE 堆/存档全重建），新开局会执行旧的 `gdtq_frame` 把旧 flag 写进新游戏。这正是 HLE_REBOOT 教训的同类问题。修复：`beast.inc` 新增 `static void gdtq_reset(void) { gdtq_n = 0; }`，`commands.inc` 的 `coop_reset` 中在 `share_boot_reset()` 后调用；构建 exe `97f6ffc6…`。未为它添加单独单测（gate 测试的 `gdtq_put` 是 stub）。
- **已核对无问题**：
  - `socks[]/sock_n` 在 `objects_frame` 的 `here != obj_area || !local_in_world()` 分支与 area 变化一起清零；reboot 后 title/加载阶段必先经过 `!local_in_world()`，不会带入旧插座 actor 指针。
  - JUMPWAKE 与 fork `AVPUPDROP` 兼容：`jumpwake_frame` 在 `avatar_frame` 之前，列表经 `evanim_add_pup` 只因 `pup_alive` 收录；AVPUPDROP 已 despawn 的 puppet（actor=0/失效）不会被列入；两者一为模型更新（官方）、一为 despawn 时释放（fork）；`EVANIM_MAX = COOP_MAX_PLAYERS*24 = 96`，每玩家最多约 22 项。
  - HOSTAUTH 与 fork `MAGPROX-REVERT`/`BOTHNEAR`：官方 owner==2 接管条件使用 fork 既有的 `near_margin`（在分支前定义）；`test_coop_objects`（含上游 hostauth/socktest）与 18 模式 contact 通过。
  - RIVERFLOAT：fork 旧 TBox/metal 名字排除被官方 `mag_there`（对方 Magnesis 持有则 `drift_ns=0`）取代；两者语义等价覆盖 Magnesis 慢速拉箱；保留 `SAVAGEWIND_COOP_RIVERFLOAT=0` 回退。观察项：若以后出现金属箱 RIVERFLOAT 被固定，再对照 `mag_there` 条件。
  - 事件号无重复（共 53 个，最大 65：WORLD_REPLAY 64/WORLD_REQ 65，官方 BEAST_WP 56 等）；协议仍 129。
  - `hsv`/`hs_stuck_watch` 局部静态为 0.7.1 已存在的 hostsave 状态，本轮未改；重启后首个空闲状态会清 `busy_ns/said`，列为观察项。
  - fork 既有：PLAYERROD、OBJBODYRELINK、HLE_REBOOT、LYNELDORMANT2、MAGPROX-REVERT、HELD2、WOODFIX、SAVEGUARD-2、GUARDBUSY、NETSAVE2、RECON、NPCMULTI、per-origin reward_route、STORYGUARD 等保留。
- **验证（离线）**：`Co-op/build_coop.sh` exit 0（0.7.2/129）；exe SHA-256 **`97f6ffc6d8e52b8311c29c1e785331cb1d5f856d656b0eb65244101bdc3706d6`**；18 网络模式 `NET_ALL_OK=1`；crate 0；13 独立测试（beast/downed/downed_die/enemy_event/guardian/korok_dedup/multi/objects/orbcatch/reload/share_idempotency/shrine_korok/yiga_reload）全 EXIT=0，含上游新增 HOSTAUTH/SOCKSEAT/跷跷板/燃烧物测试。**未实机**：存档卡死自动恢复、保存期间排队刷新、移动插座球、HOSTAUTH 神龛所有权、JUMPWAKE 旧图清理、Mac 分屏。

## 后续追加格式

每项写明日期与程序提交、现象与复现条件、证据出处、待验证解释、备选方案与取舍、可推翻判断的结果、已跑测试与未测边界、下一步。新增结论引用原编号，保留已失效的判断并标明失效证据。无日志时注明数据缺口，勿将建议采集项写成已有字段。
