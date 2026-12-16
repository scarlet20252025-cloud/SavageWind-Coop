# SavageWind-Coop（用户 fork）修复进度台账

> **当前状态（2026-12-16 21:40）**：最终版本 = 0.6.6 + 全部修复 + RECON + Motion，build 16（exe SHA-256 `2da5c8fb…`），分支 `fix/coop-sync-0.6.6`（HEAD `7279388`）已推送到 origin 的 `fix/coop-sync-0.6.6` 与 `main`；详细设计与逐项校验以 `VERIFICATION.md` 与 `HANDOVER.md` 为准（下方"待办清单"中多条已在 build 3–16 落实，仅作历史记录）。

> **校验**：28 项修复已逐项校验（见 `VERIFICATION.md`）：发现并修正 7 处问题（V1–V7），最终构建 build 10（SHA `7113c8b9…`）。
> **上游 0.6.5 已发布**（2026-12-15 17:28 UTC，协议仍 126）：启动器启动时会弹更新询问，**点 Update 会覆盖掉本构建**；请点 Not now / Skip this version，或另行把修复 rebase 到 0.6.5。


> 2026-12-16 · 目标：联机同步/稳定性兼容性修复（3 人 Steam 联机，Savage Wind 0.7.1-beta.1，协议 126）
> 本文件在每个 goal round 更新；配套交付目录：`E:\肥鱼不乐园\botw-coop-research\deliver-20261216\`

## 环境事实（不要重新探测）
- 仓库：`E:\肥鱼不乐园\SavageWind-Coop`（origin=用户 fork，upstream=Jaumjvrs/SavageWind-Coop；基于 0.6.4，协议 126）
- 游戏：`E:\Games\The Legend of Zelda Breath of the Wild v0.7.0\Co-op\savagewind.exe`（实际 0.7.1-beta.1）
  - 官方原版备份：同目录 `savagewind.exe.official-0.6.4.bak`
  - 用户当前已部署构建：见下方“构建记录”
  - 用户设置：3 人 Steam 联机（coop_connection=1，coop_share_prog=0，coop_share_inv=0，coop_shared_story=1，ONEWORLD 未开）
- 构建工具链：MSYS2 UCRT64 在 `E:\msys64`，经 junction 映射到 `C:\msys64`（C 盘只剩 ~1.9GB）；Python 3.12 在 `E:\Python312\python.exe`
  - 构建命令：`MSYSTEM=UCRT64 /c/msys64/usr/bin/bash.exe -lc 'cd /e/肥鱼不乐园/SavageWind-Coop && PY312=/e/Python312/python.exe bash Co-op/build_coop.sh'`
  - 日志：`E:\肥鱼不乐园\botw-coop-research\build-20261216c.log`（第 3 次）、`...d.log`（第 4 次）
  - 单测：`clang -O1 -Iruntime tests/test_coop_net.c -lws2_32 -liphlpapi -o build/test_coop_net.exe`，然后 `for m in "" guest sim events upnp; do ./build/test_coop_net.exe $m || exit 1; done`（已 PASS）
  - 冒烟：用启动器 `Savage Wind Co-op.exe` 启动（不要直接运行 savagewind.exe，缺少启动器注入的环境变量会 0xC00000BE），等 20-30s 看 `Co-op/play/savagewind.log` 有 `application version 0.7.101` 且无 `FATAL`，然后关闭进程。
  - 部署：`cp build/coop-dist/Co-op/savagewind.exe "<游戏>\Co-op\savagewind.exe"`（需游戏未运行）；**不要动** `Co-op\play`、`Co-op\local`、`mods`。
  - 旧会话日志备份：`E:\肥鱼不乐园\botw-coop-research\log-backup-20261216\`

## 构建记录
| # | 时间 | 日志 | 新增修复 | savagewind.exe SHA 前 16 |
|---|---|---|---|---|
| 1 | 00:21 | build-20261216.log | 1–6（首轮） | e88e26add3ab4898（未部署） |
| 2 | 00:25 | build-20261216b.log | +hn cleanup/chemfx | 46435a5fb1e34914（曾部署） |
| 3 | 00:34 | build-20261216c.log | +drops any-peer、HAIRJUMP、FPSFAIR/ROTSMOOTH | c4049d7500d551c7（曾部署） |
| 4 | 00:40 | build-20261216d.log | +DROPSHOLD、WORLDHOLD、OBJ_MAX 160→320 | 317a4d9a24e513aa（冒烟通过） |
| 5 | 00:54 | build-20261216e.log | +LEFTRETURN、RELAYACK、LOSTLOG、REJOINRECON、SWJOIN | **55a83c646a8cff09**（已部署，单测全 PASS，冒烟通过） |
| 6 | 01:00 | build-20261216f.log | +MULTI_SWAP 补漏/HLE 句柄保留、EPOSEORIGIN 转发、enemyrag 阈值/any-peer、objects dt、runes 多人、avatar downed pid | **e43742e00a08db6f**（已部署，单测 5 模式全 PASS，冒烟无 FATAL，multi ctx 19240B） |
| 7 | 01:06 | build-20261216g.log | +WORLDPEND（超距/异区 EV_WORLD+EV_ITEM 缓存 5min，回到区域/半径内重放）、GUESTLOST（guest 10s 未闻 host 停止世界流量 1Hz 探针）、SEND25（Steam result 25 退避 250ms..2s） | **969880e86c305f2d**（已部署，单测 5 模式全 PASS，冒烟无 FATAL） |
| 8 | 01:12 | build-20261216h.log | +DROPRESHARE（新玩家/回归 mask 出现时重发已 sent/resting 的本方 drop）、beast catch-up together 多玩家、sharedinv 圣祠 twin 多玩家、story 发送 peer 多玩家、drops_throw_hit 遍历 rav 并对额外 guest 用 send_event_to | **b832fe6e5bb363d2**（已部署，单测 5 模式全 PASS，冒烟无 FATAL） |
| 9 | 01:21 | build-20261216i.log | +SESSION_FLAGS_MAX 512→2048、RELAY_POS_NS 1s→2.5s | **174cb5a40b3cb551**（已部署，单测 5 模式全 PASS，冒烟无 FATAL） |
| 10 | 01:40 | build-20261216k.log | 校验后修正（见 VERIFICATION.md）：V1 HAIRNECK 落 HEADFIX、V2 reloadsync 超时未守卫、V3 WORLDPEND 日志/已置位/cur 索引/重复添加、V4 SWJOIN 区域切换边沿+重复声明、V5 avatar_inputs_reset 清零句柄缓冲、V6 SEND25 按 peer 退避、V7 GUESTLOST 回流日志守卫；rot_step 注释 35°→70° | **7113c8b92934ac30**（已部署，单测 5 模式全 PASS，冒烟无 FATAL；冒烟时先点掉了上游 0.6.5 更新弹窗 Not now） |
| 11 | 04:16 | build-20261216l-065.log | **整合上游 0.6.5**（v0.6.5 = ab8b7c6；分支 fix/coop-sync-0.6.5，cherry-pick 3964dd5；唯一冲突 multi.inc MULTI_SWAP 合并 wbinds/fik + hn/chemfx 等；自动合并的 coop.c/avatar.inc/enemies.inc 逐 hunk 复核）；含 0.6.5 新特性（footik、wbinds、浅水水花、胸带、中文菜单、SWMM+ 世界 mod） | **d35f1c5168aa5240**（0.6.5；已部署整包 Co-op 并备份旧版；overlay 首次重建；单测 5 模式全 PASS，冒烟无 FATAL，multi ctx 20528B） |
| 12 | 12:06 | build-20261216m-066.log | **整合上游 0.6.6**（v0.6.6 = e8d7cc6；分支 fix/coop-sync-0.6.6，rebase 我们的 3 提交 c1f3187/e1a4e34/76aeacf，无冲突；逐 hunk 复核 MULTI_SWAP 含 pouch+wbinds+fik+hn/chemfx 等；含 0.6.6 新特性：Second Wind 与角色 mod 并存、模组任务共享、腰带小包、#129 崩溃修复、无盾拔收武器、setup 不改 SWMM 文件） | **4c49502b8c3c79f1**（0.6.6；已部署整包；overlay 首次重建 100%；单测 5 模式全 PASS，冒烟无 FATAL，multi ctx 20920B） |
| 13 | 12:14 | build-20261216n-066b.log | **新一轮同步优化**：WPREJOIN（water.inc 重聚 host 重新认领 wheel / limited+timelag timer，6s 窗口）；EXTRAP（enemies.inc 两包估速前推≤60ms，SAVAGEWIND_COOP_EXTRAP=0 关）；OBJANG（objects.inc 两包朝向估角速度+前推+rb_set_angvel，SAVAGEWIND_COOP_OBJANG=0 关） | **41a6c1613dbebf16**（0.6.6+优化；已部署；单测 5 模式全 PASS；冒烟 4s 起游戏、无 FATAL、120fps、multi ctx 20920B） |
| 14 | 12:18 | build-20261216o-066c.log | **STORYMULTI**（story.inc）：共享过场等待从只看 partner 改为 wait_mask（所有同区、在 story_range 内、在世界的其他玩家）；story_hold 按 origin 收集 ACK（全部 started / 任一 not-started / 玩家消失或死亡 / 120s 超时），EV_STORY 自己开始同一过场也清对应位；三玩家时额外 guest 的等待/应答生效，两玩家与旧逻辑等价 | **9f752a8655c37c11**（0.6.6+优化；已部署；单测 5 模式全 PASS；冒烟 4s 起游戏、无 FATAL、120fps） |
| 15 | 20:35 | build-20261216r-recon.log | **RECON**（新架构）：host 权威会话日志（`runtime/coop/recon_journal.inc`，flag + 物品；记录点：正常 EV_WORLD/EV_ITEM 路径 + 本地 acq_send）；新可靠事件 `COOP_EV_WORLD_REPLAY 56` + `COOP_EV_WORLD_REQ 57`（协议仍 126，旧版忽略）；guest 见新玩家位→请求快照，host 节拍发送（50ms/≤8 事件，队列满续发，发送中接到请求则发完重发）；接收端 force 应用绕过距离/区域，加载中入 WORLDPEND（容量 512，force，最多重试 8 次），flag 已置跳过（幂等不重复给物品）；过滤 Location_/Open_Dungeon/Enter_Dungeon；新增 `tests/test_recon.c` | **a7409e7a41b19fe0**（0.6.6+修复+RECON；已部署；test_recon PASS + coop 5 模式 PASS；冒烟 4s 起、无 FATAL、120fps） |
| 16 | 21:28 | build-20261216s-motion.log | **整合 GPT/Codex “Motion” 优化**（commit `ef7d917` → cherry-pick `06bf1aa`）：RECON 快照改为只发给请求者（per-guest session/游标/8 事件/50ms 预算，`recon_transfer.inc`，`coop_net_queue_replay` 同锁入队）；仅接受 host 来源的强制回放；待处理物品按 origin 隔离；远端 avatar 运动预测（`avatar_motion.inc`：收包估速+指数平滑+连续同向才外推，水平≤0.75m/≤100ms，包龄 80–180ms 撤回，反向/急停/大位移清预测，`SAVAGEWIND_COOP_AVLEAD_XZ=0` / `SAVAGEWIND_COOP_AVLEAD=0` 关）；动画紧急发送跳过组装并保留待发送动物状态；`build_coop.sh` 从源码读 `COOP_VERSION`（修 manifest protocol 107→126）；新增 `tests/test_coop_sync.inc` 与 20 模式测试。另 `02ca5ed` 加入中文版 README（README.zh-CN.md） | **2da5c8fb1d6c0992**（0.6.6+修复+RECON+Motion；已部署；test_recon PASS + co-op 20 模式 PASS；冒烟 4s 起、无 FATAL、manifest protocol 126） |

## 已实施修复清单（仓库 git diff）
1. `runtime/coop/multi.inc` — `MULTI_SWAP` 加 `X(hn)`（hairneck 5 个骨节点；3 人每帧泄漏 HLE → 15–20 分钟 0xC0000409，用户发来的分析属实）与 `X(chemfx)`；`multi_frame` 清理休眠 context 时保留 `hn` 节点（actor/id 清零）与 `chemfx` 句柄。
2. `runtime/coop/avatar.inc` — HAIRNECK 仅对 `avatar.look > 0` 生效（原版 Link 不再强拉头颈骨；`SAVAGEWIND_COOP_HAIRNECK_LINK=1` 回退）；位置误差 `d2>20²` 瞬移时 `pup_drop(&armor_pup[0])` 重建头发 puppet（`SAVAGEWIND_COOP_HAIRJUMP_RESET=0` 关）。
3. `runtime/coop/reload.inc` + `runtime/coop.c` — `reload_guard_frame` 改返回 bool，读档（Demo025_2/guard）结束时立刻 `reloadsync_apply`（普通菜单读档/系统读档也恢复会话 world flags；原来只有死亡复活路径有）。
4. `runtime/coop/enemies.inc` — `ENEMY_FOLLOW_MAX_AGE` 1.0→3.0s（与 host `heard_long` 对齐，减少丢包/槽位缺失导致 guest 1 秒后自开 AI 双跑）；新增 `enemy_frame_dt` 使 `follow_step` 帧率无关；新增 `rot_step` 朝向四元数最短弧 nlerp（>35° 或 yiga_snap 直接到位；`e->rot` 成为平滑后的当前朝向，写 body 用 `e->rot`）。
5. `runtime/coop/enemies_frame.inc` — 槽位公式修正：`npc_keep = min(npc_n, 16-loaded_max)`，`animal_max = loaded_max - npc_keep`（原先 `16-npc_n` 用候选数，城镇里把动物全挤出包）；`enemies_frame` 更新 `enemy_frame_dt`。
6. `runtime/coop/objects.inc` — overworld 对象发现半径 80→120m（对齐 `obj_near_any` 的 120m 共享/清理半径）。
7. `runtime/coop/drops.inc` — 新增 `drop_any_peer_near(pos, limit)`，发送条件由 partner-only 改为任意同区世界玩家（3 人房里 partner 远/近误判）；`partner` 初始化 {0}；`have_partner` 仅日志；`DROPSHOLD`：`local_in_world()` 为 false 时保留 drop 表（原为 `here==0` 就清空），真正换区（`here && here != area_was`）或 `!drops_on()` 才清空。
8. `runtime/coop/gate.inc` — `world_frame` 的 `if (local_in_world()) world_flags(...); else flag_n = 0;` 去掉 `else flag_n = 0`（短暂离世/net 过场后不再丢基线吞 flag）。
9. `runtime/coop/objects.inc` — `OBJ_MAX` 160→320（长局表满新对象不共享）。

## 用户最初报告与实际观察
- 用户症状：怪物物理/位置不同步；世界物品/地图可交互物状态位置不同步；物理不同步；物品拾取不同步；角色头发拉成长条飞出。
- 用户提供的 bug 分析（图片）：`multi.inc` 的 `MULTI_SWAP` 漏了 `hn` → 3 人时每帧在两位队友的 avatar 上下文间切换 → 每帧 `bmod_new_named` 分配 5×0x140 HLE 不回收（10 个/帧）→ ~15–20 分钟耗尽 HLE → 0xC0000409。**已核实并修复**。
- 用户上次会话日志（12-15 23:30 起）：3 人 Steam 联机（本机 player 2 guest），约 12 分钟后 player 0 mask 掉线，`state packets received` 停止增长（27284），`heard 1195+ s ago`，`avatar hidden while connected: state packet stale`，每 10s `steam: send to peer #1 failed (result 25)`；实际已断联但游戏当作连接继续玩。已分析（见下文网络审计结果）。

## 子代理审计结论（只读）
### 第 1 批（已落实）
- 怪物/物理：owner 交接双跑窗口、1s 超时、16 槽位瓶颈与 animal_max 算术错、无速度/角速度、动作只同步名字、enemyrag 阈值紧、fauna 默认不同步、enemy_seen 只扫 host 玩家 120m 等 → 已取舍（见上）。
- 世界/对象：reloadsync 只在死亡路径调、objects 80/120 不一致、对象表不淘汰、world_flags count 判 baseline 吞 flag、开关/水机关不恢复、gone/trees 无跨读档状态源、EV_OBJ 无 area → 已修前 2 项 + 做了 WORLDHOLD/OBJ_MAX。
- 拾取：drops 离世清空不发 GONE、pouch 误判、双拾取 race、动物/昆虫不同步、容量丢弃、共享库存重复计数、场景物品同时拾取各一份 → 已修 partner-only 发送与 DROPSHOLD。
- 化身：头发 puppet 是独立 actor + 11 根 Havok 发丝；HAIRNECK 默认对所有 look（包括原版 Link）生效 → 已限定 look>0 + HAIRJUMP。

### 第 2 批子代理结论（2026-12-16 00:41 发出，待整合）
- **network-resilience**：guest 无 host 失联超时（`have_peer/peer_session/views[0].at_ns` 从不清零；`coop_net_players(5.0)` mask 掉但 status 仍显示 connected；host 若同 session 再发状态包会自动恢复，**不要清 have_peer/peer_session**）。Steam result 25 = 队列满；helper 模式下 `coop_steam_send` 把 loopback 递达当成功，失败只有日志；事件每 link 最多 128 条、每 50ms 重发最旧 ≤8 条，持续灌满；建议退避/降频/重建会话。`take_events` 先推进 `w->in_last` 再入队，目标队列满仍 ack → 第 3 人永久漏事件；应入队成功才 ack。host 对静默 >30s 的非 partner guest 调用 `retire(session)`，同 session 回来被永久拒收（:3035,:3849）→ 应记录 left_session/地址允许返回，必要时才 retire。状态日志把 me 算进 connected（multi.inc:211）。建议 P0-1 guest 失联超时（`COOP_GUEST_LOST_NS` ~10s，1Hz 探针，停发非必要流量，保留变量自动恢复）；P0-2 Steam result 25 退避与反馈；P1-3 relay ack 顺序；P1-4 host 静默 guest 返回。
- **state-reconcile / multi-audit / physics-quality**：待返回（等结果后补记到本文件）。

## 待办清单（按优先级）
- [x] network-resilience P1-4（host 静默 guest 返回不永久拒收，`LEFTRETURN`：conn.left_session/left_addr + left_return_ok + unretire 前向声明；30s 清理不再永久锁死同 session 返回）
- [x] network-resilience P1-3（`RELAYACK`：take_events 里 target 队列满不 ack（回滚 w->in_last 并 break）；broadcast 前预检所有 world guest 队列，满则不消费不 ack，等发送方重发）
- [x] network-resilience 日志修正（`LOSTLOG`：log_status guest 的 host 只在 5s 内有状态包才算 connected）
- [ ] network-resilience P0-1（guest 失联超时/降频/探针：还需 send_local 的 alive/probe 逻辑与 coop_net_host_lost() 导出；保留 have_peer/peer_session 不清）
- [ ] network-resilience P0-2（Steam 25 退避：coop_steam.c + coop_steam_proc.inc 改动面大，需 tests/test_steam.sh）
- [x] state-reconcile：objects 重聚对账（`REJOINRECON`：together false→true 边沿 8s 内，host 对 owner==0 且 settled 且 !theirs 的对象 gen++ / owner=1 / moved_ns=changed_ns=now；together_was 在 fb_together 后更新，避免 !together return 吞边沿）
- [x] state-reconcile：switches `SWJOIN`（together 改为任意同区世界玩家；joined_shrine → joined：任意区域、host 都回放 hit 开关状态 on+off；sw_hits_in 8→SW_MAX，循环同步改）
- [ ] state-reconcile：water 重聚对账（host 在 together 边沿对 owner==0/静止 wheel/water/timer gen++ owner=1 force send；waterpuz_ev 的 !wp_area 入 pend）
- [ ] state-reconcile：fire 重聚重发（fires[] 在重聚边沿 fire_send 一次）；drops 新客机/读档后已有 drop 重放；korok reload 恢复；EV_WORLD 超距/异区缓存重试（flag_later）；session_world_flags 512→更大；恢复时 actor 未加载重试；s32/gone 纳入
- [ ] physics-quality：objects.inc:1463 `dvel*(1/30)` 改真实 dt；对象跟随偏差触发 + 角速度；3 人 enemyrag 转发（coop_net.c 3763-3780）；rot_step 阈值注释/值修正（0.82 是 70° 不是 35°）；2 人 HOLDFOLLOW 条件；RELAY_POS_NS 与 3s 对齐；erag_send 距离改任一世界玩家；erag 阈值 0.15/0.3/0.3 → 0.30/0.5/0.5；enemies.inc 3396/3453 裸 3.0 → 常量
- [x] multi-audit 报告整合（已回；见下方摘要）
- [x] multi-audit #1/#2：`MULTI_SWAP` 增加 `magne_snd_pup eat_snd_pup gearsnd_h actsnd_h snd_step_map astree_noshield`；multi 休眠清理保留 `avl.glide_h/mg_h/mg_move_h`、`boltfx.h`，`chemfx` 保留 h 但清 actor/on；`avatar_inputs_reset` 同步保留 3 个 avl 句柄；`avatar.inc` 倒地状态 pid 用 `multi_in_pid()`。
- [x] multi-audit #5/物理 #2：`enemyrag.inc` 新增 `erag_world_any(ep, r)`（发送距离/是否有世界玩家改为任意同区/近距世界玩家）；阈值 `age 0.3→0.5`、DOWN `0.15→0.30`、`erag_thrown 0.3→0.5`。
- [x] physics-quality #1：`coop_net.c` CoopEnemyPosePacket 用 `pad8` 作 origin（校验 `pad8<COOP_MAX_PLAYERS`），host 收到客机包后转发给其他 world guest（session/echo 重写，seq 槽按 origin 分离 `slot=pad8?pad8:L`）。
- [x] physics-quality #3：objects 跟随 `o->put` 的 `1/30` 改真实帧 dt（FPSFAIR）。
- [x] physics-quality #4：`enemies.inc` `heard_long` 裸 3.0 → `ENEMY_FOLLOW_MAX_AGE`。
- [x] multi-audit #3（部分）：`runes.inc` 的 together 改为任意同区世界玩家（switches 已在 build e 做）。
- [ ] 未做（明确列入 backlog）：PvP 多 avatar 数组化；wildlife per-pid；story/sharedinv/beast/npc/roadnpc partner-only；drops_throw_hit 多 avatar；2 人 HOLDFOLLOW（现 `heard==heard_long` 已成死代码）；enemy 样本环插值（建议新增纯函数单测）；对象偏差触发+角速度；water 重聚对账；session_world_flags 扩容；gone/trees/korok 读档；跨端 lightning 转发；EPOSE_MAX/ERAG_IN 扩容（需协议/结构评估）；升协议 127 才做的对象 angvel/敌人速度/as_seq。
- [x] build g：`WORLDPEND`（gate.inc：EV_WORLD 超距/异区不再永久丢弃，world_pend[16] 保存 EvWorld+后续 EV_ITEM（ACQ_ITEMS）、5min TTL、0.5s 重试、world_pend_replay 重入 world_event 判 peer_world_taken 后重放）；`GUESTLOST`（coop_net.c send_local：guest 10s 无 host 状态包 → world=false，仅 1s 探针包，保留 have_peer/peer_session 自动恢复）；`SEND25`（coop_steam.c be_send：result 25 退避 250ms/500ms/1s/2s，成功清零）。
- [x] build i：`SESSION_FLAGS_MAX 512→2048`（gate.inc）；`RELAY_POS_NS 1s→2.5s`（coop_net.c，与跟随 3s 对齐）。
- [x] build h：`DROPRESHARE`（drops.inc：coop_net_world_players 出现新 bit → 本方 ours && sent && resting && !tree 的 drop 置 sent=false,updates=0 由正常路径重发）；`beast.inc` 神兽 catch-up `together` 增补任意同区世界玩家；`sharedinv.inc` `sinv_twin_partner_here` 改任意同区世界玩家（CDungeon）；`story.inc` 共享过场发送门 `peer` 增补任意在世界的玩家（故事等待 ACK 仍 partner-only）；`drops_throw_hit` 遍历 `rav[]`（同区、fresh、IN_WORLD），partner 用 `coop_net_send_event`、额外 guest 用 `coop_net_send_event_to(ra->pid)`，命中一次即止。
- [ ] 评估 P0-2（Steam 25 退避：coop_steam.c + coop_steam_proc.inc 改动面大，需单测 tests/test_steam.sh）
- [ ] 每次修改后：构建 → 单测 → 启动器冒烟（无 FATAL）→ 部署 → 更新桌面交付（deliver.py + present）与 FIXES-PROGRESS.md
- [ ] 最终版：更新 `deliver-20261216/修复说明.md`、重新 deliver/present、向用户汇报

## 第 2 批修复（build-20261216e，进行中）
1. `coop_net.c`：LEFTRETURN（host 静默清理的非 partner guest 同 session 可返回）、RELAYACK（relay 队列满不 ack，等重发）、LOSTLOG（guest 状态日志 host 失联显示）。
2. `objects.inc`：REJOINRECON（host 重聚时重新认领 owner==0 且 settled 的物理对象，避免重聚后永久分叉）。
3. `switches.inc`：SWJOIN（任意同区世界玩家判定 together；进入区域 host 回放所有 hit 开关 on/off；sw_hits_in 扩容到 SW_MAX）。
- build e 日志：`E:\肥鱼不乐园\botw-coop-research\build-20261216e.log`；结果与部署状态见下方（round 内更新）。

## 第 2 批审计摘要（其他两份）
- **state-reconcile**：默认配置下剩余不同步的根因是各子系统只靠 live 事件、缺少对账点（读档只恢复记录的 bool flags）。主要缺陷：A1 objects 重聚 owner=0 分叉（已做 REJOINRECON 的 host 认领）；A2 switches 回放条件过窄+rest_y 误判（已部分做 SWJOIN）；A3 water 轮/水位/限时开关 owner 归 0 无恢复；A4 fire 重聚不重发；A5 drops 读档/新客机缺状态重放；A6 EV_WORLD 只发一次、接收方超距/异区直接丢弃不缓存；A7 session_world_flags 512 上限、恢复 actor 未加载只 walk 一次、s32 不进表；A8 korok reload 后 kor_sent 阻塞；A9 gone 存裸地址、不记录 session flag（仅 ONEWORLD）；A10 trees TREEZONE 读档丢失。建议统一 recon_frame（进入世界/读档结束/重聚/新 session 四类触发）与 recon_replay（host 权威重新认领 objects/water、重发 switches/fire/drops/korok）。不建议改的设计：40m 半径、ONEWORLD 默认关、敌人掉落各自一份、树不持久、门仅 AS。
- **physics-quality**：根因类别：20Hz 不可靠分片（>1160B 分两片无重传，MTU 2.5s 后才切换）、敌人无速度外推、follow/rot 20Hz 步进+稳态滞后、每帧硬写 Havok body（位置/旋转直接 memcpy，速度/碰撞状态不一致）、owner 超时 3s 同时用于视觉与所有权（连续丢包双侧同时跑 AI；2 人 HOLDFOLLOW 被 others 条件挡掉；RELAY_POS_NS 1s < 3s）、动作只同步名字无 seq/相位、enemyrag 阈值紧（DOWN age>0.15 丢弃）/每包 2 只/接收 4 槽/3 人 guest→guest 不转发（coop_net.c 3763-3780 只 take_remote_epose 不 relay；host 的 eq 只装 local_eposes）、enemy_seen 只扫 host 120m（3 人远处 guest 附近怪不跟踪）。建议：不改协议优先做样本环/插值（80–120ms 延迟重放+外推）、对象偏差触发+角速度估、拆分视觉/所有权超时（8–10s 或 LOADED 清除）、3 人布娃娃转发与阈值 0.30/0.5/0.5、enemies.inc 裸 3.0 常量化；升协议 127 才做：对象 angvel（48→56B，不超 MTU）、敌人 int16 速度（80B/项）、as_seq/as_t、EPOSE_MAX 2→4、age10。明确 bug：3 人客机布娃娃不转发、rot_step 注释阈值 35° 实际 70°、objects 跟随 1/30 假设 30fps、裸 3.0 常量、2 人 HOLDFOLLOW、RELAY_POS_NS 不一致、erag_send 只看 partner、文档漂移。

## 交付位置
- 桌面文件夹：`C:\Users\63526\Desktop\旷野之息联机修复版-20261216\`（含 01-先看这里.txt、修复说明.md、savagewind.exe、SavageWind-Coop-0.6.4-修复版.zip、退出游戏后双击更新本机.bat、给队友的更新步骤.txt）
- 同名 zip：`C:\Users\63526\Desktop\旷野之息联机修复版-20261216.zip`
- 工作目录：`E:\肥鱼不乐园\botw-coop-research\deliver-20261216\`（deliver.py 的输入）
