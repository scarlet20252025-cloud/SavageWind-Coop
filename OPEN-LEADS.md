# 待解线索 / 后续修复清单（OPEN LEADS）

> 用途：登记已发现但**尚未修复或尚未实机验证**的线索，防止上下文/交接丢失。
> 检索方式：所有线索都有 `LEAD-` 前缀；`grep -n '^## LEAD-' OPEN-LEADS.md`。
> 当前基线：2026-12-18，分支 `codex/coop-contact`（核对 `git log --oneline -5` 的最新提交与构建）。
> 关联文档：[HANDOVER.md](HANDOVER.md)、[docs/USER-FEEDBACK.md](docs/USER-FEEDBACK.md)、[docs/contact-decisions.md](docs/contact-decisions.md)、[FIXES-PROGRESS.md](FIXES-PROGRESS.md)、[WORK-SUMMARY.md](WORK-SUMMARY.md)。

每条线索固定结构：现象/证据 → 原因假设 → 影响 → 下一步验证/修复 → 代码入口/提交。**状态：待验证 / 待实现 / 进行中 / 已解决（必须写证据）**。

---

## LEAD-01 · HLE 堆耗尽与 Linkle 卓拉服崩溃（`operator new(0x18)` 未判空）
- **状态**：待验证/待修复（高）
- **现象/证据**：capstone 定位 `swgame.dll+c276336` = guest `0x70014bfea8`（写 vtable `0x7001d58cb0` 到 `[x0]`），来自 `0x70014ae9f0` 的 `operator new(0x18)` 结果未判空即调用构造，崩溃时 `x0=0`；日志在 `Dm_CoopM_Armor_002_Head/Upper` 绑定纹理之后出现 `access violation write at 0`（`docs/contact-decisions.md §28/§37`）。
- **原因假设**：HLE `hle_alloc` 只增不减；`bmod` 节点（0x140B）默认不池复用（`SAVEWIND_COOP_BMODREUSE` 默认关），`aim_pup`/`cyclefx`/`footik`/`enemyrag` 等随 avatar/puppet 重建持续消耗 HLE 堆；或 `dye_reserve_textures`/`puppet_dye_holder` 重建造成堆压力。LOOKCRASH2（保留模组装甲 puppet、非头部跳过 `hair_tex_bind`）仍只是**未验证假设**。
- **影响**：长局（约 3h）+ Linkle/多 avatar 换装可能偶发空指针崩溃，也可能影响其它依赖分配成功的 `guest_call`。
- **下一步**：① 用 `SAVEWIND_COOP_HAIR=0`/`HAIRTEX=0`/`BMODREUSE=1` 做 A/B，每次崩溃立刻保存 `savagewind.log`/`exit.log`；② 在 `bmod_new_named`/`dye_reserve_textures` 记录分配计数、容量/失败返回（env 开启）判断是否真的 HLE 耗尽；③ 评估默认开启 `SAVEWIND_COOP_BMODREUSE` 或在 actor 销毁时可靠回收节点；④ 分配失败时避免继续构造（可改调用点）。
- **代码入口**：`runtime/coop/aim.inc`（bmod pool 约 198-259）、`runtime/coop/avatar.inc`（`hair_tex_bind`、`dye_reserve_textures`、`puppet_dye_holder`）、`runtime/coop/multi.inc`（per-avatar 句柄保留）。
- **相关提交/记录**：`8dfe06d`（LOOKCRASH2）、`docs/contact-decisions.md §28/§37/§53`。

## LEAD-02 · Wildlife 多 guest 共用单 roster/token
- **状态**：待实现/待验证（中高）
- **现象/证据**：`runtime/coop/wildlife.inc` wrapper 允许 host 接受任意 world guest 的 `WILD_POLL`，但只有单个 `wild.roster/token`；`wild.peer != origin` 会清 `wild.roster.token`（约 243-245）。3–4 人 guest 交替 poll 时 `poll->previous == wild.roster.token` 不成立，`wild_scan` 的“guest 抓到→host 删原虫”和 CATCHONE 仲裁失效（final-audit2/story-audit）。
- **下一步**：按 origin 保存上一轮 token/area/roster（`peer_token[COOP_MAX_PLAYERS]` 或每 guest 槽），host 使用该 origin 自己的 previous；或先限制 wildlife 仅同步单一 partner 并在文档说明；加交替 poll 测试。
- **代码入口**：`runtime/coop/wildlife.inc`（约 221-245、`wild_scan` 约 60-80、`wild_host_race` 约 193-205）。
- **相关提交**：`711d63f`（WILDLIFE4P）。

## LEAD-03 · enemyweapon 交接残留武器 actor / 清理顺序
- **状态**：待验证/待修复（中）
- **现象/证据**：`runtime/coop/enemyweapon.inc` 的 `ew_hold_frame` 顶部对 `!e->following || e->mine` 清空 `lo_hold/lo_new/lo_ground` 但没有 `ew_delete`/`ew_place` 残留 actor；清理发生在 `s->hash != e->hash` 检查前，可能误清旧状态（final-audit2）。
- **下一步**：按 hash 检查后再清理；交接时对已不跟随但存活的武器 actor 明确删除/放置；加纯函数/合成测试；实机检查 Lynel 交接后武器是否双份/消失。
- **代码入口**：`runtime/coop/enemyweapon.inc`（约 552-625）、`runtime/coop/enemies_frame.inc` 接管分支。
- **相关记录**：`docs/contact-decisions.md §21/§28/§53`。

## LEAD-04 · `build_objects_for` 的 `local_cap` 实际不生效 / 对象包公平性
- **状态**：待验证（低-中）
- **现象/证据**：`build_objects_for` 设 `local_cap=max-4`，调用处 `max=2*COOP_OBJ_MAX=32`，而 `local_object_count≤COOP_OBJ_MAX=16`，所以 `local_cap=28` 永不生效；guest 对象仍进入第二包（16+16），未发现永久饥饿但预留 4 槽是死逻辑，注释与实现不符（final-audit2）。
- **下一步**：删除/修正误导性预留，或把两包合并分配与首包 16 条预留做真实公平保证；加纯逻辑测试覆盖 3-4 人大量对象。
- **代码入口**：`runtime/coop_net.c`（约 1740-1809）、`runtime/coop/objects.inc::objects_frame`。

## LEAD-05 · TBox 破坏/掉落/卢比完整链路长尾
- **状态**：待验证（高，用户核心反馈 #5）
- **现象/证据**：已实现 TBOXDROP/TBOXONE/TBOXKEEP（§33/§50/§54）：TBox 入 `obj_breakable`、`gone_name` 排除 TBox、`unhurt` 排除 TBox、`brk_vanished` 当帧开 loot watch、host 单源共享、guest 本地掉落保留；但：
  1. TBox 正常“打开”（非打爆）是否会被当作破坏（引擎行为待实测）；
  2. TBox 被 guest 破坏但 host 长时间未加载：guest 保留本地掉落，但 host 之后加载不会补发共享副本（无跨区通知/重试）；
  3. `loot_own` 名称+15m 对多个同名卢比可能错配；钱包差额受其它卢比来源干扰（FOUNDRUPEES/shared rupees 开时需禁用或额外归因）；
  4. `drop_far_q` 无 TTL/持久化，长期离线/重载可能丢；
  5. `brk_pend_flush` 溢出/队列满行为。
- **下一步**：真实 2/4 人实测“打爆 TBox→卢比掉地→对方看到→拾取”，保存 `break:`/`TBox_`/`drops:`/`picked up`/`Rupee` 日志；补正常开箱与重载 A/B；再决定是否加 TBox GONE 待发重试/跨区补发。
- **代码入口**：`runtime/coop/objects.inc`（`obj_breakable`、`brk_vanished`、`brk_apply`、`brk_pend_flush`）、`runtime/coop/crate_sync.inc`、`runtime/coop/enemyloot.inc`（`loot_own`）、`runtime/coop/drops.inc`（钱包基线、`drop_far_q`）。
- **相关提交**：`db7c6ab`、`d566618`、`cbfdc43`、`fffec9d`。

## LEAD-06 · Linkle / 读档 `0xC0000409` 等崩溃族
- **状态**：待实机日志（高）
- **现象/证据**：除 LEAD-01 的 `0xC0000005 write at 0` 外，`exit.log` 多次 `0xC0000409`（2026-12-17 22:44/22:48/22:56 等），部分在 host save 读档/加载，无 exception 栈（fastfail）；2026-12-17 22:56 伴随 Lynel `ewloose` 行（§28）。
- **下一步**：最新构建复现后立刻备份 `savagewind.log`、`savagewind.prev.log`、`exit.log`；区分 Linkle overlay 加载、读档还是 Lynel 接管；必要时开 `SAVEWIND_COOP_BMODREUSE=1` 或诊断日志 A/B。
- **代码入口**：`runtime/coop/avatar.inc`、`runtime/coop/hostsave.inc`、`runtime/coop/enemies_frame.inc`、`runtime/coop/enemyweapon.inc`。

## LEAD-07 · Lynel owner 抖动 / 原地跑步 / 动作一致性（实机未验证）
- **状态**：待实机验证（高）
- **已做**：LYNELHOLD（owner 选主 3s 新鲜度、handback 后 5s 冷却）；`enemy_takeover_clean`（清 layer1 Move_* + body 状态，已补主/DIEWAKE/STAL 分支）；wake/kick 有效性守卫；`ew_hold_frame` 清 stale loose 指针；ENEMY4P 敌包预留/分片槽 32；ENEMYRESERVE2 精确计算；KILLRETRY 击杀失败重试。
- **未验证**：Lynel 过场（Water_Relic/RinelMt）是否还会卡死全员/鬼畜抽搐；owner 仍可能 1–3s 延迟；动作 slot0/slot1 错位是否彻底解决；敌包 16 条在 4 人拥挤场景是否仍挤掉新敌。
- **下一步**：实机记录 `Enemy_Lynel`、`this side runs it now`、`follows the other side`、`ewloose:`、`wake` 日志；用 `SAVEWIND_COOP_OWNERHOLD=0`、`SAVEWIND_COOP_DIEWAKE=0` A/B；如仍残留 Move_* 补 stop_anim_l 日志验证。
- **代码入口**：`enemies.inc`、`enemies_frame.inc`、`enemyweapon.inc`、`coop_net.c::build_enemies_for`。
- **相关记录**：`docs/contact-decisions.md §21/§22/§28/§37/§52/§53`。

## LEAD-08 · Story ACK/重试/去重边界
- **状态**：部分实现、待实机（中）
- **已做**：STORYGUARD（非共享外层 quest 不传播内层 Demo、demo_as 30s 上限、evcalm 3s）、STORYRETRY（目标位图、队列满 150ms 重试至 2s、全部 link 入队才停）、STORYBURST（inbox 4→8 满时丢最旧）、STORYACK（1s 重试）、ACKRESET（换房清 pend/ack_pend）。
- **未解决**：`story_pend`/`story_ack_pend` 槽满覆盖 slot0 而非最旧；host `coop_net_send_event` 部分 link 成功即 true 导致部分 ACK 静默丢；`story_done` 去重仅按 area/flow/entry，第二 origin 被丢；inbox 满淘汰最旧未回 ACK(false)；`story_mine` 旧 matrix、`beast_join_quiet` 跨区清理需确认；15s STORY_WAIT_NS 对长对话是否偏短。
- **下一步**：按需改 `coop_net_send_event` 为 per-link 重试/返回 bitmask；槽满淘汰最旧；补 `story_done` origin 位图；实机触发 Lynel/村落共享过场记录 `[coop] story:`/`event now`/ACK 日志。
- **代码入口**：`story.inc`（约 320-700）、`story_inbox.inc`、`coop_net.c::coop_net_send_story/coop_net_story_links/coop_net_send_event`。
- **相关提交**：`232a71b`、`a16dda9`、`3304ee1`、`d74f965`、`ad8ab30`、`c07597b`。

## LEAD-09 · 门状态真同步（次要但未解决）
- **状态**：待实现/待实机（P2）
- **已证伪**：`play_anim` 仅外观、3.5s 假关闭（§09）；裸 `A_AI_CHANGE_CHILD("Open")` 只闪 0.1s 回 Wait、不动刚体（§11）；DOORSLIDE 移刚体后本机门无法再开（§13）。
- **待试**：门 AI 原生函数（1.9.0 main：Open `0x700082790c`、Close `0x7000827e38`、owner `0x700151ec28`，做首指令校验的 opt-in）是否真的移动碰撞/保持本地可交互；当前 `doors.inc` 默认关闭假动画（`SAVEWIND_COOP_DOORS=1` 才旧行为）；原生调用需验证门型（Hateno Push/Pull、Gatefold 双门、Sheiker）与本地同帧开门冲突。
- **下一步**：按 `docs/LOCAL-COOP-TEST.md` 或真实联机测试；若原生 AI 不行再考虑刚体/碰撞方案；不改默认行为直到验证。
- **代码入口**：`runtime/coop/doors.inc`、`runtime/coop.c`（doors hook）、`docs/coop-door-reverse-engineering.md`。

## LEAD-10 · 动物 / horse / critters 多 guest 完整覆盖实机验证
- **状态**：部分实现、待实机（中）
- **已做**：fauna host 循环 `coop_net_world_players`；WILDLIFE4P（额外 guest poll 被接受，但 LEAD-02 token 限制未解）；critters 默认关闭（`SAVEWIND_COOP_CRITTERS=1`）；horse 由 `multi_run` 按 guest view 调用；CUCCOVIEW2（地图 Kokko 本机、运行时 Kokko 共享、Demo013_0 本地）。
- **下一步**：4 人实机确认每个 guest 是否看见/捕捉虫、马、咕咕鸡、普通动物；记录 `fauna:`/`wildlife:`/`horse:`/`critters:`/`Kokko` 日志；不可见时按 `wild.peer`/`multi_run` 视图检查。
- **代码入口**：`fauna.inc`、`wildlife.inc`、`critters.inc`、`horse.inc`、`multi.inc`、`enemies.inc`。

## LEAD-11 · 四人物理/Magnesis/Stasis 实机验证与对象包
- **状态**：部分实现、待实机（高）
- **已做**：OBJ4P（host 对象合并轮转；预留注释需按 LEAD-04 修）、RIVERFLOAT 排除 Iron/Metal/Steel/TBox、MAGNECHEST、STASISLAUNCH（速度上限 120 + raw_speed 更新 moved_ns）、objects_ev 速度模长校验、非 overworld 神兽/神庙同区对象共享、COOP_FRAG_SLOTS=32、同区远距掉落 far 队列。
- **下一步**：4 人实测 Magnesis 全玩家可见且位置/速度/姿态一致；Stasis 飞出后队友画面不消失；注意对象包 16 条/两片及 host 合并优先级；guest 对象不可见时查 `objects:` 日志或打开 OBJTRACE（若存在）。
- **代码入口**：`runtime/coop/objects.inc`、`runtime/coop_net.c`（`build_objects_for`/`take_remote_objects`）、`runtime/coop/stasisfx.inc`、`runtime/coop/drops.inc`。

## LEAD-12 · 其它数据/协议层待核对
- **状态**：待审查（低-中）
- 线索：
  - `sk_frame` 的 `sk_send_i` 进度/周期重发在 host 上仍用 `sk_list` 单表；换房清 SK/fardead 已做（§37），hostsave 读档/新主机场景需实机确认；
  - `RECON` journal 上限/满淘汰、`recon_replay_ev` 对 `MainField_Enemy_` 与 `sk_apply` 是否重复应用；
  - `EVENT_QUEUE=128`、`GRANT_BACKLOG=512`、`COOP_EVENT_DATA` 在 4 人/大规模事件下是否挤压 STORY/KILLS/GRANT；
  - `TBox`/`Tree`/`gone`/`farbreak` 长尾与 4 人同时破坏；
  - `SAVEWIND_COOP_BMODREUSE` 默认值安全性（见 LEAD-01）；
  - 上游后续版本同步（当前 `upstream/main` v0.6.8 `2a406ab`，定期 `git fetch upstream` 对比合并）。
- **下一步**：逐项审查并补纯函数/网络测试；实机日志用 `python tools/analyze_coop_log.py` 汇总。

## LEAD-13 · v0.6.9 合并后的语义/测试差异（2026-12-18）
- **状态**：待验证/待讨论（中高）
- **已做**：合入上游 v0.6.9 `a37f491`（protocol 128），解决 gate.inc/coop_net.c 冲突；17 网络模式 + crate + 上游 downed 两测试通过；构建/安装完成（exe `66d8df4f…`）。
- **新问题**：
  1. `test_coop_guardian.c` 断言 `beam_shot_send` 后 `!beam_guardian_aiming(1001u)` 失败：本分支 `beam_shot_send` 设置 `foe->beam_launch_ns=now`（保持 550ms beam recovery 锁，源自本地 48bc95a），上游测试期望 shot 立即释放 pre-shot grace lock。需决定：保留本地防 owner 换手语义并更新测试，或按上游改回；实机验证 Guardian 炮弹飞行中 owner 是否被换手。
  2. 上游 v0.6.9 把 `world_event` 里的 reward 传递从本地 `reward_route()`（per-origin RewardRoute，`pending_routes.inc`）换成 `peer_world_taken/peer_world_chest/peer_world_map`；本次冲突 hunk 用 `reward_route()->taken` 兼容，但上游新增的 FOUNDRUPEES/SMALLKEY/OWNPLAYEDITEMS/新 EV_ITEM 路径的 chest/map 标记与 `peer_world_chest` 语义需逐路径核对，避免新版本箱子/物品归属误判。
  3. 上游新增 32 Guardian lasers（`BEAM_LASERS`）、Yiga reveal 修复、downed/revive 与我方本地 owner/beam/story/kill 修改的交互需实机回归；`Co-op/VERSION` 0.6.9 / protocol 128，好友必须全员同步升级（旧 0.6.8/127 无法互连）。
  4. `test_coop_flow.inc` 版本断言改为 `>=127`（当前 128），后续升级继续检查测试断言。
- **验证**：先按 `docs/LOCAL-COOP-TEST.md` 实机验证 0.6.9 新特性（小钥匙、水花、Yiga reveal、倒地/复活、多 Guardian 激光）+ 我方原修复；guardian 测试再据实机结论决定是补测试契约还是改本地锁策略。

## LEAD-14 · 上游 Recomp issue 可移植/待验证线索（2026-12-18）
- **状态**：待评估（中）
- **#1638**（quick drop on chest pickup bug，nightly 202612131650 修复）：快速交换箱子/地面武器时刚丢的武器被再次捡起、或没真正拿到新武器（修复为“按下到拾取期间只接受选中的武器”，箭/盾同样适用）。本 fork 基础 runtime 是 0.7.1-beta.1，未含该 nightly 修复；可能与“物品拾取不同步/箱子交换”相关，需要检查本 fork `runtime/hle` 是否已有对应逻辑，若无可参考上游补丁移植（注意不要改坏 co-op drops 跟踪）。
- **#196/#455/#533**（已在本 fork 应用同类修复）：`Water_Relic` 已加入 `framepace.c::events_at_30`；验证 Lynel/RinelMt 过场在 120fps 不再卡死，同时确认 Zora 剧情其它对话正常。
- **#1054/#1011**（Stasis+ 冻结 boulder c0000005）：与本 fork STASISLAUNCH/时停飞行器同步相关，需实机确认；#1158 堆损坏、#640 长局崩溃已在基础 0.7.x 修复，本 fork 若仍崩优先查 co-op HLE 泄漏（LEAD-01）。
- **#1341/#1466/#1656**（Linkle 模组换装崩溃）：上游归为 SWMM+ mod 问题，无可直接合入补丁，继续按 LEAD-01 A/B 诊断。

## LEAD-15 · Vah Ruta 静止器/冰封喷水口/对象包洪水（2026-12-18 23:45，VAHICE）
- **状态**：已实现，待实机验证（高）
- **现象/证据**：用户 23:28 在神兽 Vah Ruta 内：静止器定住的物体本机动了队友完全没动；队友用冰封住喷水口后队友水车停了本机仍喷水/转。日志（21:54 启动的旧构建 `6d0156ab…`）：25605 行进入 `MainFieldDungeon/RemainsWater` 后全日志无 `cryonis:` 行；对象表峰值 80、`DgnObj_IbutsuWaterPlane*` 576 次 claim、`DgnObj_RemainsTerminalBody_A` 55 次 claim；`DgnObj_AncientBall_05 frozen by our Stasis … (claim 1)` → 10s 后 `released here`，只有本机记录。
- **原因假设**：① `runes.inc::ice_frame` 的 `together` 只认 CDungeon*/overworld，神兽区域 Cryonis 被完全关闭；② PHYS4P（`e6edaeb`）把所有非 overworld 对象纳入共享，16 槽对象包被 80 个静态水体/终端体挤爆，静止器状态被排到轮转槽；③ host/guest 若各自独立持有同代 claim，平手规则（低 pid 胜）会让 host 忽略 guest 的 STASIS；④ VAHWATER 的 `DgnObj_IbutsuWater` 前缀误伤 PulleyLift。
- **已做**（§65）：VAHICE / VAHWATER2 / STASISCLAIM / STASISPRIO（详见 `docs/contact-decisions.md §65`）。
- **下一步（实机）**：退出重开 `5be788a0…` 构建，双方同 SHA；在 Vah Ruta 内：队友放 Cryonis 堵喷水口 → 双方日志都出 `cryonis: block … sent` / `from the other player: copy`，水车同时停；用静止器定物体并由一人击打释放 → 另一端出 `frozen by the other player's Stasis` / `Stasis ended: following`，物体同步飞出；若仍不同步，**收集双端日志**（`collect_coop_logs.ps1`）按 `stasis:`/`objects:`/`cryonis:` 行号对齐。
- **代码入口**：`runtime/coop/runes.inc`（ice_frame together）、`runtime/coop/objects.inc`（obj_name skip、obj_is_shrine_hazard、adoption/send priority）。

## LEAD-16 · 退出 Vah Ruta 回主世界创建 avatar 时崩溃（`no function at f800000070010965`）
- **状态**：待实机/待定位（高，2026-12-18 23:57 旧构建）
- **现象/证据**：`exit.log` 23:57:48 退出码 `0xC0000409`；日志 56247 `FATAL: no function at f800000070010965 (lr=7001096d10 …)`，x8=`f800000070010965`；guest frames `7001524f1c 700151f66c 70015151ac 7000ef6454 7000f94638 7000eb08a8 7000eb0204 7002645d40 700264c4c4`。前 15 行：`local area MainField` → `spawn Dm_CoopLinkS`（player 0 的 avatar）→ `spawn Dm_CoopA_Armor_002_Head` → `look: … 3 texture(s) of Model/LnkV.Tex bound` → `bmod: 2369 allocated` → `look: avatar body hidden under "Dm_CoopA_Armor_002_Head"` → `looks: avatar of player 0 in colour 6 ...` → FATAL。日志保存在 `E:\肥鱼不乐园\botw-coop-research\collected-logs\crash-20261218-2357\savagewind.log`（未提交）。
- **假设**：guest 间接调用目标被破坏（高 32 位 `f8000000`，低 32 `70010965`）；与 LEAD-01（HLE 分配/对象损坏）或 LEAD-06（读档/过场崩溃族）同域，或 avatar/looks 设置时对已释放/未完成对象取 vtable。**注意该崩溃发生在旧构建 `6d0156ab…`（21:54 进程）**，是否在新构建复现未知。
- **下一步**：新构建复现后立即保存 `savagewind.log`/`exit.log`（`tools\collect_coop_logs.ps1`，先采集再重开）；按 `docs/contact-decisions.md §66` 对齐最后 20 行；可试 `SAVAGEWIND_COOP_HAIRTEX=0`、`SAVAGEWIND_COOP_BMODREUSE=1` A/B；用 capstone 对 `swgame.dll+0xc44f3a9 / +0xc4338fa / +0xab0b994`（host 帧）与 guest 0x7001096d10 定位调用来源。
- **代码入口**：`runtime/coop/avatar.inc`（`model_damage_color`/`unit_clothes_color` 等对 vtable 的读取）、`runtime/coop/looks.inc`、`runtime/coop/avatarfx.inc`。

## LEAD-17 · NPC 原地踏步 / 磁力物体抽搐的真实观感验证（2026-12-19 00:45，离线已加固，待实机）
- **状态**：待实机 + 待 NPCDIAG 采样；P0。相关：LEAD-11（4 人 Magnesis/Stasis 可见性）、§67、§68。
- **已证实的代码/日志事实**：见 §67（NPC：262 follows / 253 own AI、1 s `NPC_MAX_AGE`、`NPC_SEND_MAX=10 < 16`、`NPC_SYNC_MAX=16` 边界、30 个 unique NPC、Zora028/029 重 tracked 42/34）与 §68（对象：主动持有 reassert、无 passive proximity 抢、Magnesis 优先发）。当前会话 0 条 `held by our Magnesis`，不能据此判定偏移错或抓取未检测；`magbeam.inc` 的 `+0x331/+0x318` 仍只有代码/注释来源。
- **本轮修改**：`sync_policy.h` 新增 `npc_host_runs/npc_follow_step/npc_keep_pick/obj_active_keep/obj_moving_claim_ok`；`npc.inc` 改 TTL 3 s、发送 16 条按 3 档优先、选表 5 m 迟滞、帧率无关平滑、跟随每帧写 `npc_put`、`npcpos` 加 `shown/ai/body/remote` 诊断；`enemies_frame.inc` host 长表补 NPC；`objects.inc` MAG* 与 `mag` 发送优先。
- **未证明/未做**：NPC“原地踏步”的直接机理（跟随端位置写回 vs 远端姿态源不动 vs 多端互指）需实机开 `SAVAGEWIND_COOP_NPCLOG=1`（或开发模式 `coop npc`）采样 `npcpos`；磁力抽搐无包级证据；双方同时用 Magnesis/搬运抓同一物体仍会 gen 互抬，无确定性仲裁；协议未改、未实机。
- **复现/采样**：任一端重启加环境变量 `SAVAGEWIND_COOP_NPCLOG=1`，或开发模式控制台 `coop npc`；抓 `savagewind.log` 后 grep `npcpos`/`npc ` 与 `magnesis:`/`held by our Magnesis`/`held by the other player's Magnesis`。三方日志分别采集（`tools\collect_coop_logs.ps1`）。
- **提交/构建**：exe `1e55c9ee3a119be8562a1ec1c76d367de80777caa001d15d6f1948f2da60c05d`，17 模式 + crate PASS。

## LEAD-18 · FRP 流量 / 数据包发送节奏（NETSAVE，2026-12-19 04:03，离线已优化，待实机对照）
- **状态**：待实机对照（§69）。
- **证据**：FRP 仪表盘 `http://39.108.93.52:7500`（admin，frps 0.71.1）03:53 查询：UDP 代理 `塞尔达`（本机 ini `coop_host=39.108.93.52, coop_port=10010, coop_mode=2`）`todayTrafficIn=543,446,572 B`、`todayTrafficOut=650,871,968 B`（合计 1.19 GB）；全服当日入流量 554,784,048 B 中占 98.0%，出流量 1,133,025,230 B 中占 57.4%（第二 game-website 480 MB）。
- **已改**：`runtime/coop/net_budget.h`（`net_enemy_due` / `net_event_due` / `net_tree_due`，测试见 `test_coop_contact.inc`）；`runtime/coop_net.c` send_local：空敌人包 1 s 心跳/hour 变化/刚变空；事件纯 ACK 每 500 ms（首包下一 tick 即时；2 s 窗口不变）；AS 树包变化时发 + 500 ms 心跳（ASFLUSH 保留）。线协议仍 128、线布局未变。
- **预计**：单流安静野外 ~82→34 KB/s（-58%），有敌人/NPC ~82→58 KB/s（-29%）；对象流量另计。带外验证：下一局后对比 FRP 仪表盘 `todayTrafficIn/Out` 与日志 `state packets sent` 频率。
- **未做**：对象包按 count 变长（要改协议）、状态包空闲去重（需量化比较）、Fauna 改变化触发、FRP 传输/压缩配置；未实机。
- **exe/提交**：`cc5a0789a17f6686a70717c3f86c2c474d753485c8f44f76c50f9eaf04aa6b59`，17 模式 + crate PASS。

---
### 快速检索
- 按编号：`grep -n '^## LEAD-' OPEN-LEADS.md`
- 按状态：`grep -n '状态' OPEN-LEADS.md`
- 入口：[HANDOVER.md](HANDOVER.md)、[docs/USER-FEEDBACK.md](docs/USER-FEEDBACK.md)、[docs/contact-decisions.md](docs/contact-decisions.md)。
