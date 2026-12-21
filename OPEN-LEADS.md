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

## LEAD-02 · Wildlife 多 guest 共用单 roster/token（2026-12-21 02:19：WILDORIGIN 已修复，待实机）
- **状态**：待实现/待验证（中高）
- **现象/证据**：`runtime/coop/wildlife.inc` wrapper 允许 host 接受任意 world guest 的 `WILD_POLL`，但只有单个 `wild.roster/token`；`wild.peer != origin` 会清 `wild.roster.token`（约 243-245）。3–4 人 guest 交替 poll 时 `poll->previous == wild.roster.token` 不成立，`wild_scan` 的“guest 抓到→host 删原虫”和 CATCHONE 仲裁失效（final-audit2/story-audit）。
- **下一步**：按 origin 保存上一轮 token/area/roster（`peer_token[COOP_MAX_PLAYERS]` 或每 guest 槽），host 使用该 origin 自己的 previous；或先限制 wildlife 仅同步单一 partner 并在文档说明；加交替 poll 测试。
- **代码入口**：`runtime/coop/wildlife.inc`（约 221-245、`wild_scan` 约 60-80、`wild_host_race` 约 193-205）。
- **相关提交**：`711d63f`（WILDLIFE4P）。
- **2026-12-21 更新（WILDORIGIN，§76.1）**：host 改为按 origin 保存上一轮 roster/时间（`wild_host_roster[COOP_MAX_PLAYERS]`/`wild_host_at`），`wild_prev_ok` 统一 token+4 s 校验，`wild_host_race` 也检查年龄；contact 断言通过，尚未实机。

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
- **2026-12-21 更新（STORYOLDEST，§76.2）**：`story_pend_add`/`story_ack_send` 满队从固定覆盖 slot 0 改为按 `at` 淘汰最旧（`slot_oldest`）；其余 origin 去重/ACK 部分成功/淘汰回 ACK 仍待处理。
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

## LEAD-13 · v0.6.9 合并后的语义/测试差异（2026-12-18；2026-12-21 GUARDBUSY 已解决：aim/busy 拆分，test_coop_guardian 全 PASS）
- **状态**：2026-12-21 已解决（§79 GUARDBUSY：`beam_guardian_aiming` 仅 pre-shot 瞄准，550 ms recovery 由 `beam_guardian_busy` 承担；`test_coop_guardian` 全部通过，实机仍待验）
- **已做**：合入上游 v0.6.9 `a37f491`（protocol 128），解决 gate.inc/coop_net.c 冲突；17 网络模式 + crate + 上游 downed 两测试通过；构建/安装完成（exe `66d8df4f…`）。
- **新问题**：
  1. `test_coop_guardian.c` 断言 `beam_shot_send` 后 `!beam_guardian_aiming(1001u)` 失败：本分支 `beam_shot_send` 设置 `foe->beam_launch_ns=now`（保持 550ms beam recovery 锁，源自本地 48bc95a），上游测试期望 shot 立即释放 pre-shot grace lock。需决定：保留本地防 owner 换手语义并更新测试，或按上游改回；实机验证 Guardian 炮弹飞行中 owner 是否被换手。（2026-12-20 并入 v0.6.9.4 后上游 CI 仍运行该测试，line 304 依旧失败，见 §71.4 / LEAD-20。）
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
- **状态**：**根因已定位并修复（HLE_REBOOT，2026-12-22，待实机验证）**。4 次同签名崩溃（12-18 23:57、12-21 22:49、12-22 00:18、00:40，垃圾值 f800000070010965 / 1bc320073657266("fres") / 746f6f52("Root")）均在菜单退出联机→reboot 后；hle_alloc 堆重置但 hair_tex_mem/ears.mem/wbind.mem/dye_* 等静态 HLE 缓存未清，旧地址被新 boot 的 bmod 节点占用、旧缓存写入覆盖节点 vptr（aim.inc:157 遍历节点虚函数时崩）。`coop_reset` 现无条件清零全部跨帧静态 HLE 缓存；见 §86.2。**未实机**；LEAD-30 亦记。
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

## LEAD-18 · FRP 流量 / 数据包发送节奏（NETSAVE/NETSAVE2，2026-12-19 12:55，离线已优化，待实机对照）
- **状态**：待实机对照（§69 + §70.3）。
- **证据**：FRP 仪表盘（frps 0.71.1）03:53 查询：联机 UDP 代理 `todayTrafficIn=543,446,572 B`、`todayTrafficOut=650,871,968 B`（合计 1.19 GB，日累计；全服当日入流量 554,784,048 B 中占 98.0%，出流量 1,133,025,230 B 中占 57.4%，第二大出流量为网站代理约 480 MB）。**计数为日累计、非 session 隔离测量，且 FRP 进程 04:02 重启过，不能精确折算单局 GB/小时。**
- **已改（NETSAVE2 最终版）**：`runtime/coop/net_budget.h`（`net_enemy_due`/`net_event_due`/`net_tree_due`，测试见 `test_coop_contact.inc`）；`runtime/coop_net.c`：①空敌人包 1s 心跳/hour 变化/刚变空；②事件纯 ACK 首包下一 tick 即时、其后每 500ms（2s 窗口保留；重传/重复事件包会重置下一 tick 立即 ACK）；③AS 树按**整 `CoopAsTree`** 比较，任何字段变化 20Hz 发，仅 `as[]/seq[]` 变化触发 ASFLUSH urgent，整树不变时 500ms 心跳；发送后按整 payload 相等清 dirty；修 extra guest tree 误依赖主 partner session；新增 `SAVAGEWIND_COOP_NETSAVE=0` 恢复旧 pace（进程内缓存，需重启）。wire/协议 128 未变；状态 20Hz、非空敌人、pending 事件、对象、pose 未降频。
- **预计（模型，未实测）**：整树不变且无敌人/未确认事件时单流约 34KB/s（旧 ~82KB/s，-58%）；有移动输入/战斗（f/vel/fx 变化使树仍 20Hz）或附近有敌人/NPC 时约 58KB/s（旧 ~82KB/s，-29%）；对象多时降幅更小。旧 `0.5–0.85GB/h` 仅在静止假设下成立，不再当承诺。验证：下一局后用 FRP 仪表盘日计数增量（记录开玩前后/时长/人数/场景）与日志 `state packets sent` 对比；必要时设 `SAVAGEWIND_COOP_NETSAVE=0` A/B。
- **仍开放的理论边界**：per-pid enemy pacing static 未按 session reset（新 session 最多等 ≤1s 心跳）；due 在发送前推进时钟；tree 任一目的地成功即更新全局 clock/清 dirty，无逐 peer 重传；ACK 时钟在 build 阶段推进但实际发送受门控（最坏多等 ≤500ms）；`NETSAVE=0` 未实跑；未新增 UDP 字节计数/丢包专项测试。
- **未做**：对象包按 count 变长（要改协议）、状态包空闲量化去重、Fauna 改变化触发、FRP 传输/压缩配置。
- **exe/提交**：`2a20c89087f6e97373a73d3af64ffd8f39cba429b404507ecdbd0a4dc47b2660`（0.6.9.2 / protocol 128）；17 模式 + crate PASS；已安装/推送/交付。

- **2026-12-20 注**：并入 v0.6.9.4 并完成 AUDIT-694 后当前 exe 为 `91abc0f203221a1ca63a41a8695407791bd0605bd1762aa8c7a447c3bcb742c1`（见 §71/§72/LEAD-20/LEAD-21）；NETSAVE2 逻辑未变。

## LEAD-19 · 上游 v0.6.9.2 修复的实机验收与 GuardianPick 注释矛盾（2026-12-19 12:55）
- **状态**：已合入（源码+离线测试），待实机；中高优先级。**2026-12-20 审计更新**：上游调用点实际默认 ON 与其函数头“NOT WORKING YET, OFF by default”矛盾，且 7f31bd9 后无修复提交；fork 已改为 **opt-in**（`SAVAGEWIND_COOP_GUARDIANPICK=1` 才开，默认走既有 GUARDIANAIM）。因此原始“Guardian 改瞄更近玩家”默认不生效；实机验证 GuardianPick 需显式开环境变量并配合 `SAVAGEWIND_COOP_GPICKLOG=1`，先确认 Stalker/rooted Fixed 目标不再 0.4s 归零、能瞄准开火。其余 v0.6.9.2 修复（AVAIMPOS/ORBNAME/ANIMALNEAR/ROAD*/HORSEMINE）保持默认。
- **背景**：`upstream/main` `7f31bd9`（tag v0.6.9.2，protocol 128）合入 fork；冲突解决见 `docs/contact-decisions.md §70.1`，经验见 §70.2。
- **待验证**：
  1. **GUARDIANPICK**：上游函数前注释写 “NOT WORKING YET, so OFF by default (=1: on)”，引用 12-18 Fixed_Moss 试验中目标 `+0xc50` 每次 pick 后 0.4s 内归零、未瞄/射 avatar；但调用点实际默认 on，changelog 称已修复。仅对 `Enemy_Guardian_A*`（Stalker/rooted Fixed）应用，依赖其类 offsets（eye `+0x15a8`、sight timers `+0x18c0/+0x18c4`）；`beam_guardian_aiming` 时不切目标；60m/5m 粘滞/6s hold；`SAVAGEWIND_COOP_GUARDIANPICK=0` 关，`SAVAGEWIND_COOP_GPICKLOG=1` 日志。**不要只信 release 文案**；若实机不瞄/不射，优先复测并考虑关掉或继续修，不能把合成 `beam replicas` PASS 当 AI 已工作。
  2. **AVAIMPOS**：avatar 感知位置 `+0x430` 是否让 Guardian raycast 正确指向 avatar（`SAVAGEWIND_COOP_AVAIMPOS=0` 回退）。
  3. **ORBNAME**：神庙同开时灵魂球恰好一份，`CompleteTreasure_DungeonNNN` 早于 `Clear_DungeonNNN` 时归属正确（`SAVAGEWIND_COOP_ORBNAME=0` 回退）；注意 fork 保留 `reward_route()` per-origin。
  4. **ANIMALNEAR/ROADNEAR/road_retry**：运行时动物复制 45m、商旅人员 90m、删除/spawn 失败 5s 冷却是否止住“删除→重建”循环；`ANIMALNEAR=0`/`ROADNEAR=0` 回退。
  5. **HORSEMINE/ROADRIDER**：未骑乘不再误发布附近商旅马（`HORSEMINE=0` 回退）；无马骑手不再发（`ROADRIDER=0` 回退；fork `road_sync_name` 已排除 rider，不保证完整恢复上游旧行为）。
  6. **NETSAVE2**：见 LEAD-18（移动中树维持 20Hz、流量对照、`NETSAVE=0` A/B）。
- **代码入口**：`runtime/coop/avatar.inc`、`enemies.inc`/`enemies_frame.inc`、`gate.inc`、`roadnpc.inc`、`horse.inc`、`social_visual.inc`、`coop_net.c`、`coop/net_budget.h`。
- **测试/构建**：见 §70.5；exe SHA-256 `2a20c890…`；合并提交 `a6223fd`。

---
## LEAD-20 · 上游 v0.6.9.4 修复的实机验收与合并边界（2026-12-20 12:45，离线已合并，待实机）
- **状态**：已合入源码并通过离线测试（合并提交 `7c19bd8`，§71），待实机验证；高优先级（#125 直接关联 3 人长时间/神兽内异常）。
- **已合入内容**：#125（3+ 玩家每帧 HLE 泄漏/worker/relay 竞态：`multi.inc` 原子/thread-local、bmod_release+句柄保留、`coop_net.c` relay 锁外发）；#114（神兽地图点/旅行点公告，不依赖 Shared progression；reload 恢复 `session_beast_loc`）；#124（全同区 peers catch-up、新玩家重置轮次、500ms 重试、SiteBoss 半径）；#126（SAVEGUARD `coop_save_busy` 延后 co-op GDT 写入）；#72（神社计数仅本体 120、出神龛立即修复、solo 也修）；#144/#31（EV_WORLD/EV_ITEM 幂等、CompleteTreasure/Clear 宝珠归属、orb_wait 同祠≤1、CHESTOWNFLAG、菜单事件去重、ORBCATCH `orbcatch.inc`）；Yiga reveal 删除保护。
- **冲突/边界**：fork `reward_route()`（新增 `clear_done`）替代全局 peer_clear/peer_ev；STORYGUARD 保留；BEASTLATE + 上游公告/全 peers 合并；NPCMULTI 保留；动态 PROTOCOL 检测；`COOP_EV_RUPEE_SHARE` 58→63（与 kill_probe 58 冲突）；上游测试为 fork 头/桩适配（非改断言）。
- **待实机**（同 3-4 人房间，全员同一构建并完全重启）：
  1. 3 人神兽/主世界连续玩 ≥15–30 分钟观察是否再出现卡顿/崩溃/内存耗尽（#125）；保留 `exit.log`/崩溃栈。
  2. 队友在神兽内（含 Shared progression 关）→ 地图应出现神兽并可传送；晚到/重连/Boss 战中进入不再黑屏（#114/#124）；对照日志 `announced ... map marker`、`catch-up ... partners`、`our own boss start ... refused (will retry)`。
  3. 剧情/任务奖励（如卓拉护甲、心/精力、神龛宝珠）两不重复；关闭后加入的 Shared progression 神龛应补宝珠且扣已花 4/步（#144/ORBCATCH）；观察 `share from the other player: ... already ... here`、`orb balance`。
  4. 保存时（`SAVEGUARD` 日志窗口）不再丢/回滚进度（#126）；单独读 co-op 存档后神社计数修复（#72）。
  5. Yiga 旅行者 reveal、无马骑手、动物/商旅复制（0.6.9.2 + 0.6.9.3）。
- **已知失败**：`tests/test_coop_guardian.c:304`（LEAD-13 既有 550ms beam recovery 锁 vs 上游 shot 后立即释放契约；本轮未改行为/断言）。
- **回退开关**（上游）：`SAVEGUARD=0`、`ORBCATCH=0`、`PLATEAUKING=0` 等；fork 可用 `git revert -m 1 7c19bd8` 回到 v0.6.9.2 合并态（注意保留后续文档提交）。
- **代码入口**：`runtime/coop/multi.inc`、`coop.c`、`coop_net.c`、`beast.inc`、`sharedinv.inc`、`orbcatch.inc`、`gate.inc`、`hostsave.inc`、`enemies.inc`/`enemies_frame.inc`、`story.inc`。
- **构建/测试**：合入态 exe `2c8f4bec9f1d000eefa3a3bdf61c79b61e3a4986a04c041ad194c26980e8c9e2`；经 AUDIT-694 后当前 exe `91abc0f203221a1ca63a41a8695407791bd0605bd1762aa8c7a447c3bcb742c1`（0.6.9.4/128）；完整构建 exit 0；17 网络模式 + crate + 上述上游测试全 PASS（guardian 除外）。

## LEAD-21 · v0.6.9.4 合并后审计：已修回归与残余风险（AUDIT-694，2026-12-20 13:45）
- **状态**：已修部分仅离线验证，待 3–4 人实机；中高优先级（涉及卢比经济、Guardian 行为、多神兽 3+ 玩家、HLE 残余泄漏）。
- **已修（§72.2）**：
  1. `gate.inc acq_send()` 卢比双发（grant 内钱包碎片 + 上游 `EV_ITEM` 循环）→ 删循环；回归 A5（2500 只入一次）。
  2. GUARDIANPICK 默认 ON（上游注释自述未工作）→ fork 默认 OFF，opt-in `SAVAGEWIND_COOP_GUARDIANPICK=1`；默认 GUARDIANAIM。
  3. `multi.inc` 休眠重置漏保存 `gearsnd_h`/`actsnd_h` → 补存/恢复，避免每次 park/重建再 hle_alloc(0x20)。
  4. `progress_room_reset()` 补 `orbcatch_reset()`、`session_beast_loc=0`、`menu_share_q` 清零；回归 A6。
  5. BEASTLATE 改为每神兽独立 catch-up 状态（3+ 玩家分处不同神兽也能各发 3 轮）+ `Location_Remains<Beast>`；回归 `test_beast_late_two_beasts`（修复前 Fire 永不发）。
  6. `world_pend_frame`/`orb_wait` 结算/`korok_hold_frame` 在 `coop_save_busy()` 时等待；71.4/72.4。
  7. 事件 63 `_Static_assert` 不撞 58/59、`CoopRupeeShare.pad==0` 校验、过时协议注释修正。
- **实机验收**：3 人开共享宝箱/任务带卢比，接收方钱包只增加一次（对照日志 `share: ... rupees xN` 与钱包）；Guardian（默认关 GuardianPick）应继续只瞄本机 Link、不停机/不丢目标；3 人分处 Water/Fire 神兽且 host 在 MainField，各神兽内玩家能收到 catch-up（日志 `beast: catch-up ...`）；切房/换主机后旧房间宝珠不补发（`sharedinv: caught up ...` 不跨房）；保存中 `world pend`/korok/orb_wait 等到保存结束再写；3–4 人 250/300m 边界进出后 `bmod: ... allocated/reused/released` 与 HLE 水位不异常增长。
- **未修/残余风险（未实机、低到中）**：
  - `tests/test_coop_guardian.c:304` 既有失败（LEAD-13）。
  - bmod 节点池默认关：`bmod_release` 在 park/重建丢节点（约 101×0x140≈32KiB/次），但开启池有活动 actor 节点二次挂链的严重风险，不默认开；需 soak/RE 后决定或单独安全池化 park 路径。
  - multi worker `multi_in`/`multi_ctx` 原子与普通读混用（TOCTOU）；`multi_col_near` 普通读，未证明可崩但可能读混合 context。
  - fork 事件 56–63 与上游共用 protocol 128；全员必须同一 fork 构建/SHA，未来上游若分配 56–63 需重排事件号。
  - 同房间读档/手动换存档不触发 `progress_room_reset`（保留 pending 的既有设计）；host 同一会话换存档可能保留旧奖励状态。
  - `ORBNAME=0` 时 ORBCATCH/ORBWAIT 双发宝珠（上游同源，默认 ORBNAME 开不触发）；`Appear_PGanon*` 入 RECON 后非本神兽玩家 8 次无效重试（日志噪声）；`gate_frame` 其余 fork 子函数未全部加 save-busy guard（2026-12-21 02:32 SAVEGUARD-2 已为 ownplayed/tower_late/towerterm/questbusy/shrine_door_check/plateau_frame 补守卫，见 §77；其余仍未全审计）。
- **代码入口**：`runtime/coop/gate.inc`、`enemies.inc`、`multi.inc`、`beast.inc`、`korok.inc`、`sharedinv.inc`、`orbcatch.inc`、`coop_net.h`；测试 `tests/test_coop_share_idempotency.c`、`tests/test_coop_beast.c`。
- **构建/测试**：exe `91abc0f203221a1ca63a41a8695407791bd0605bd1762aa8c7a447c3bcb742c1`（0.6.9.4/128）；完整构建 exit 0；17 模式 + crate + 8 份独立测试 PASS（guardian 已知失败）；未实机。


## LEAD-22 · 上游 v0.6.9.5 合并与 AUDIT-695：实机验收与残余风险（2026-12-20 22:02）
- **状态**：合并与审计修复完成，仅离线验证；待 3–4 人实机。当前 exe `67bc3c0848547d7737322df9078bcfc1a074f66ed352b8d3510e669b041ab396`（0.6.9.5/128，取代 `91abc0f2…`）。
- **已修（§73.3）**：
  1. P0：`stage_limit=16-min(fresh,4)` 截断 g 已加载条目 → `pick` 全程 cap 16；13/16 foes 与 host-local 16/16 测试通过。
  2. P1：spawned 被 host-local fresh 挤出 → 顺序 `local0→relay0→relay1(spawned)→local1(fresh)→relay2`（上游 #145 同源的顺序缺陷一并修）。
  3. P2：`relay_owner` 无 ready view 返回 -1 → 回退到当前/首个 loaded guest。
  4. FARARROW stale `rav` 去重只对 `fresh` 条目清位；`ARROWONSCREEN=0`+`coop_arrow_head=1` 的 far 近距无箭头未修（低）。
- **学习点**：固定 16 槽 packet 优先“所有权/宿主运行”信号；damage-only 残缺条目必须补 owner；UI 箭头不依赖渲染 actor 保活表。见 §73.1。
- **残余风险/未修**：
  - 上游同源 P3：guest 本地 >16 个已加载敌人时，host `wl.heard` 3s 过期 → `shared_by_guests`/relayed 不识别的敌人仍可能双跑；修需协议/列表扩展。
  - 16 槽被 g-known/spawned 占满时，host-local fresh 条目（原 ENEMY4P 4 槽预留）等待，不保证每包 4 槽。
  - FARARROW 无完整合成测试（`looks.inc` 不在网络测试 TU，仅 §78 helper 断言）；FARSHARE=0/FARARROW=0 回退未实跑；`ARROWONSCREEN=0` + `coop_arrow_head=1` 无 actor 远距条目已由 FARARROW-HEAD（§78）改用不要求 actor 的视锥判定。
  - `test_coop_guardian.c:304` 仍失败（LEAD-13）；FARARROW 上游 `coop_arrow_head` far 近距未修。
  - v0.6.9.4 LEAD-20/21 的其他未验项（GUARDIANPICK opt-in、ORBCATCH、SAVEGUARD、多神兽、卢比单发、bmod 节点、worker TOCTOU）仍有效。
- **验收**：3–4 人同房，host 在村庄/营地、两个 guest 远离 host 同打一处 ≥13 敌人；一人打后离开让另一人遇到；检查日志“this side runs it now/follows”只各一人运行；远距队友（>300m、无 avatar）开伙伴箭头可见；全员同 SHA 完整重启。异常先 `tools\collect_coop_logs.ps1`。
- **回退**：`SAVAGEWIND_COOP_FARSHARE=0`、`SAVAGEWIND_COOP_FARARROW=0`；`FARSHARE=0` 在 fork 仅关 host-local damage-only 分支（relayed 顺序保持 fork 旧序）。
- **代码入口**：`runtime/coop_net.c`（`pack_local/pack_relayed/build_enemies_for/relay_owner/shared_by_guests`）、`runtime/coop/looks.inc`（`looks_far_players/looks_tags_frame`）、`tests/test_coop_farhost.inc`、`tests/test_coop_net.c`。
- **构建/测试**：完整构建 exit 0，exe `67bc3c08…`；18 网络模式 + crate + 8 独立测试 PASS；guardian 已知失败 line 304；**未实机**。
- **2026-12-21 00:26 补充**：MENUDROP2 修复武器轮盘被误判为掉落（§74）；新 exe `92c6b526…`（同版本 0.6.9.5/128）；火球不可见记为 LEAD-23（未修）。

## LEAD-23 · 玩家法杖火球/冰/雷弹在队友端不可见（2026-12-21 00:26；21:27 已实现 PLAYERROD，待实机）
- **2026-12-21 21:27 更新（PLAYERROD，§82）**：已实现离线方案（法杖弹丸跟踪 + CoopShotView 新 kind + 三个 elink 球体 puppet；`SAVAGEWIND_COOP_RODVIEW=0` 关闭；`OVERLAY_VERSION` 提升会触发一次性 overlay 重建）。构建/18 模式/crate/overlay 构建通过；**未实机**，待重启新 exe `794bb95399a82b2660fa048802eac901dd178b3062803b39d6416c1128843ea2` 后验证外观与显示。
- **状态**：高优先级体验缺口；原因已定位，尚无代码改动。
- **证据**：`runtime/coop/shots.inc` 仅跟踪敌方弹丸 near enemy（`shot_foe`，5 m）并忽略靠近本端 Link 2 m 内的（`SHOT_OURS_M` "our own rod's shot"）；`shot_view_kind` 对 fire/ice/shock 返回 `COOP_SHOTV_NONE`（"effects with no model: not shown yet"）；`arrows.inc` 只管弓箭。玩家 `FireRodLv1Fire/FireRodLv2Fire/FireRodLv2FireChild` 为 ActorInfo Bullet，elink `FlameBallLv2`、slink `FlameBall`，无 bfres/mainModel。上游 issue #92 第 3 条同样报告 rods VFX 缺失。
- **下一步/设计**：隔离测试先验证 `spawn_now("FireRodLv2Fire", pos)` 是否显示、是否带 AI/伤害，再决定原生 AI-off 视觉副本或特效专用 puppet；随后加玩家法杖弹丸的 spawn/位置/结束/命中可靠事件（3 人、多发、撞墙/跨区）。参见 §74.3。
- **入口**：`runtime/coop/shots.inc`（`shots_scan`、`shot_view_kind`、`shot_view_pup`、`shot_kinds`）、`runtime/coop/arrows.inc`（可借鉴的飞行事件/视觉 puppet 框架）、`Co-op/build_overlay.py`（puppet 变体）。

## LEAD-24 · 手持食材等材料走远后残留浮空、角色保持手持动作（2026-12-21 02:05，部分加固，待实机）
- **状态**：高优先级体验问题；HELDMATCH/HELD2 已加固 puppet 槽序与 >120 m 对象冻结，但材料 Hold 的直接机制未证实。
- **用户**：手持炸弹/装备正常；食材等材料（Hold 举起的 CarryBox 物品）无论看别人还是看自己，手持后走远，材料留在原地浮空、人物仍保持手持动作。
- **证据缺口**：活日志（进程 33124，0.6.9.5 初版 `67bc3c08…`）在 00:5x 时段无 `Dm_CoopW_Item_*` 新建；`look: holding` 只在 `coop_look_log` 输出；无对端日志/录屏。本段无法确认是持有者自己的屏幕还是队友屏幕、持有者实际能否移动。
- **已改**：`runtime/coop/avatar.inc held_items_frame` 按名字复用/匹配 puppets（原按 slot 下标，槽序变化反复删除/重建，见 §75.3）；`gear_world` 无骨骼时删除 puppets 不留旧矩阵；`runtime/coop/objects.inc obj_near_players` 去掉 MainField 120 m 过滤（原 `together=false` 会清空发送并冻结远端副本/把 parked 副本 unpark 回旧位），`obj_player_pos` 取不到 pid 时回退 `me`。
- **下一步诊断**：实机出现时记录是“拿着材料的一方自己屏幕”还是“另一人屏幕”，持有者 Link 是否还能移动、材料是真实 Item actor 还是队友端 Dm_CoopW_Item_* puppet；必要时开 `SAVAGEWIND_COOP_LOOKLOG=1` 抓 `look: holding` / `held item puppet` 日志。
- **入口**：`runtime/coop/avatar.inc`（`held_items_frame`、`local_look` carried 分支、`classify_upper`、`astree` Grab* 提升）、`runtime/coop/objects.inc`（`obj_near_players`、`objects_frame` together 路径）。

## LEAD-25 · 2026-12-21 晚反馈：火球不可见 / 手持物品残留 / 游泳传送遁地 / 烹饪不能进行 / 队友传送走后残留抽搐躯体
- **火球（LEAD-23）**：未实现；玩家法杖弹丸（FireRodLv2Fire 等）为无模型 Bullet（elink FlameBallLv2；ELink2DB 0 slot 0 trigger，无对应 ESET），需隔离验证原生 Bullet spawn 显示与伤害/AI 副作用，或特效 puppet。
- **手持物品（LEAD-24）**：HELD2/HELDMATCH 只加固了接收端 puppet 与远距对象列表；用户 19:37 截图仍未解决。仅本机日志，缺显示问题的接收端日志；本机 t≈884 只见 `Dm_CoopW_Item_Material_05/06/07,Meat_11` 的常规 spawn。需确认双方同 fork SHA 并采集接收端 `SAVAGEWIND_COOP_LOOK_LOG=1` 日志。
- **游泳传送（TPSWIMGUARD，§81.2）**：已改为只允许地面动作时传送；仅离线构建/测试。
- **烹饪不能进行（COOKPOTGUARD，§81.3）**：已防止远端熄灭烹饪锅/木柴事件误匹配锅；仅离线。
- **队友传送走后残留抽搐躯体（19:56 用户截图）**：队友（player 0，非 avatar 本体）传送离开后，原位置留下由头发/护甲/弓等 puppet 组成的抽搐残躯；本机日志 `avatar hidden ... partner not in world` → `avatar despawn 72ec3a4f38 -> 1`，需查 despawn 期间 `pup_drop` 在 `!local_in_world()` 时只 forget 不 despawn、以及 evcalm/tpbuddy 同帧时序；尚未修。

---
## LEAD-26 · 磁力持有识别失效 / “各端各自控制自己的东西”（2026-12-21 22:59 日志实证；2026-12-22 反汇编定位：mgr+0x318 是磁力组件 this，非 actor/rb/body；只加 MAGDIAG2 诊断，待实机确认后改匹配，见 §85/§87.2）
- **状态**：高优先级；有明确日志证据，尚未改代码。用户 22:53 补充：“磁力总是看到各自在控制格子的东西（偶发性）”。
- **证据（`E:/Games/The Legend of Zelda Breath of the Wild v0.7.0/Co-op/play/savagewind.prev.log`，旧进程 3956 的 22:06–22:49 完整日志）**：
  - 用户 6 次磁力抓取（行 34377、80807、81195、90976、134134、134260）全部是：`[coop] magnesis: our rune holds <ptr> (shared object: not in the shared table)`；指针 `72f06d92e8`、`72ec843c18`、`72ec36ec18`、`72ed023df8`、`72eced9428`（两次）。
  - 整局 `held by our Magnesis: ours (claim N)` 为 **0 次** ⇒ MAGHOLD2（磁力持有即认领 + gen 提升）与 MAGSEND（磁力对象最高发送优先级）实际从未触发。
  - 案例 1（行 34377–34395）：抓取后约 2 s 出现 `TBox_Field_Iron_NoReaction_Aoc 1244520185 moved here: ours (claim 1)`（普通“移动认领”路径，不是磁力持有路径），随后松手并打开该铁箱获得 `Armor_171_Head`。说明箱子同步走了普通路径。
  - 案例 2（行 80807，力之试炼神龛内）：抓取同样不在共享表；同时段周围对象为 StoneBall（3943900179、2378530785、984826922、2510214219、1673394131）反复 `is the other player's now (claim 1, player 0/2)`，并反复 `objects: 2 shared objects known (+2)`（对象表被清空重填）。
  - 另一铁箱 `TBox_Field_Iron 1584660469`（行 31348–33684）claim 从 1 交替涨到 10（player 0 ↔ player 2），像是两端轮流用磁力搬同一个箱子导致归属来回抢。
- **两种未区分的解释**：(a) 抓取那一帧对象尚未被 object sync 收录（刚入范围/扫描预算延迟/表被清空），进表后由普通移动认领接管，磁力逻辑没“赶上”；(b) `mb_site.mgr + 0x318` 读到的指针类型与表里的 `actor / rb / body` 都不相等，导致此后 `mag_holding` 永远为假。案例 1 上箱子随后已在表里却仍由 `moved here: ours` 认领，倾向 (b)，但未定论。
- **下一步（先取证再改）**：读 `magbeam.inc` 与 `objects.inc` 确认 +0x318 指针语义（是否 Havok body / wrapper / unit），必要时在抓取后对邻近候选对象打印 actor/rb/body 指针比对；不要在未确认前改认领/优先级逻辑。当前构建 `303f2655…` 已含原 MAGDIAG 与 MAGHOLD2/MAGSEND 代码，下一次抓取日志可直接看。
- **入口**：`runtime/coop/objects.inc:248`（`obj_magnesis_held`）、`:1141–1155`（MAGDIAG）、`:1289–1305`（`mag_holding`/MAGHOLD2）、`:1620+`（发送排序中的 `o->mag`）；`runtime/coop/magbeam.inc:43–50`（+0x318/+0x331 用法）；`runtime/coop_net.h`（`COOP_OBJ_*`）。
- **相关提交**：9abcca4（MAGPROX/MAGHOLD2/MAGSEND/MAGDIAG，未实机生效证据）；0c8b905（OBJBODYRELINK）。

## LEAD-27 · 力之试炼（Test of Strength）Guardian Mini 卡地底 / 抽搐（2026-12-21 22:06 反馈，22:53 补充；猜测已回退，仅只读诊断）
- **状态**：高优先级体验问题；**未修**。用户 22:53 补充真实情况：“力之试炼的机器人坐电梯上来，但因为物理同步问题，有概率被卡住，所以一直抽搐。可能就卡到底下了，我们退出神庙重进就正常了。”——说明发生在敌人从电梯/折叠出场阶段，重进神龛重置状态后恢复。
- **日志证据（旧进程 PID 3956，区域 `CDungeon/Dungeon074`，`Enemy_Guardian_Mini_Junior_Wipe 4225218943`；行 104900、105419、105662–105764、106122–106123、106380–106439）**：guest 以跟随（AI off）接收主机动画序列 `FoldWait → DemoFoldWait → Transform → Wait`；期间 `follows the other side (AI off…)` 与 `this side runs it now (AI on)` 多次交替；`106393 gone (own damage 0)` 与出神龛切回 MainField 重合，不是死亡；全日志没有怪物坐标/“卡地底”事件记录，`minipos` 当时不存在。
- **过程纠正**：先前依据代码注释推断“跟随只写 body+0x1a0、其它位置副本滞留”的 MINIFLOOR 补丁（80b754c）**没有实证**，已由 f7de58f（代码）与 2fc0c89（文档）撤回；当前构建 `303f2655…` 不含该行为改动。
- **保留的只读诊断（20054b5）**：`enemy_follow` 对 `Enemy_Guardian_Mini*` 跟随副本每秒打印 `[coop] minipos: <name> <hash> follows, body <b> at x y z | copies (0x1b0) | (0x1c0) | (0x250) | shown ... | AS <as>`；不改变物理。
- **下一步**：等新构建 `303f2655…`（22:54:32 启动的 PID 20852 已加载；`savagewind.log` 直接读取）复现时，对照房主与 guest 两端日志：怪物是否自己（房主/运行侧）卡在地底、还是跟随侧；`minipos` 中 body 与三份副本/`shown` 是否低于地面；交接前后 AS 与位置；同时看 `relinked`。再决定修运行侧 AI/电梯物理还是跟随姿态，不预设结论。
- **入口**：`runtime/coop/enemies.inc:2200`（`enemy_follow`，诊断插入在 :2538 前）、`runtime/coop/enemies_frame.inc:1817`（follow 调用与接管分支）、`enemy_relink`/`OBJBODYRELINK`。

## LEAD-28 · 神龛内石球/铁球反复 claim 1 与对象表反复清空（旧构建日志；OBJBODYRELINK 后待实机确认）
- **状态**：已有修复 `0c8b905`（OBJBODYRELINK：活 actor 的主刚体被游戏替换时保留对象条目 owner/gen，仅重连 rb/body）；已装入最新构建，待实机日志确认是否消除。
- **证据（同上 prev.log，22:06–22:49）**：`StoneBall 984826922 is the other player's now (claim 1, player 2)` 70+ 次；`2378530785`/`1673394131`/`3943900179`/`2510214219` 同样反复 claim 1；`IronBall 2461045263 is the other player's now (claim 1, player 0)` 60+ 次；`socket: StoneBall 984826922 one physics landing (claim 1)` 反复；`objects: 2 shared objects known (+2)` 连续；全段 `rigid body changed` 0 次（旧构建无该逻辑）。
- **判读**：旧构建里这些重复 claim 1 与对象表清空重填吻合 `obj_alive` 失败（rb+0x78 != body）→ 删除条目 → 重新发现（owner 0/gen 0）→ 双方都从 claim 1 重新抢；对象表重填也可能来自区域/过场重载。新构建若日志出现 `rigid body changed under the actor (claim N, owner M): relinked`，即证实刚体替换这一机制；若仍反复 claim 1 而无 relink，需再查是否有其它 `obj_alive` 失败原因（actor 重建/销毁瞬间、unit/id 改变）。
- **入口**：`runtime/coop/objects.inc:333`（`obj_found`）、`:1060` 前 `obj_body_relink`、`:1131` 的 `!obj_alive` 处理。

## LEAD-29 · 其它仍待实机确认的物理同步/体验问题（2026-12-21 晚用户反馈汇总）
- **手持食材等材料走远后原地残留、角色保持手持动作（LEAD-24，两侧都能看到）**：已加固 HELD2/HELDMATCH（`avatar.inc held_items_frame`、`objects.inc obj_near_players` 去 120 m、`obj_player_pos` 回退），但用户 22:06 截图称仍未解决；需复现时判断残留物能否被队友捡起（能捡=变成真实掉落副本；不能=puppet 残留），并采集持有者与观察端两侧日志（`SAVAGEWIND_COOP_LOOK_LOG（注意不是 SAVEGEWIND）=1` 注意真实变量名 `SAVAGEWIND_COOP_LOOK_LOG`）。
- **磁力/物体归属“偶发各端各自控制”（LEAD-26）**：见上，首要。
- **力之试炼 Guardian Mini 卡地底（LEAD-27）**：见上，首要。
- **法杖火球/冰/雷弹队友端可见（LEAD-23）**：21:27 已实现 PLAYERROD（`shots.inc` 本地 rod 弹丸追踪 + 新 `CoopShotView` kind + overlay 球体 puppet `Dm_CoopW_FireBall/IceBall/ThunderBall`，OVERLAY_VERSION=`2026-12-21-rodview`）；未实机，需确认外观/elink 特效显示以及 3 槽与敌方石弹冲突时的取舍；元素命中/反应仍不同步（只做视觉）。
- **其它已实现未实机项**：TPSWIMGUARD（游泳传送保护）、COOKPOTGUARD（烹饪锅不被远端 out 熄灭）、AVPUPDROP（队友传送后残躯 puppet 清理）、LYNELDORMANT（客人旧存档死亡标记不再杀房主活体人马）、ACQRETRY（guest grant 满队列重试）、STORYMATRIX（先校验长度再消费矩阵）、PLAYERROD、OBJBODYRELINK、MINIFLOORLOG（只读诊断）。
- **纪律**：用户 22:51 明确批评“不可以这样主观推断修复”；此后物理/同步改动必须先拿到日志证据/失败复现，再改行为；不确证时只加只读诊断，并在仓库记录。

## LEAD-30 · 上游 v0.7.0 合并 / Savage Wind 0.7.2-beta.1 要求 / HLE_REBOOT（2026-12-22 01:51）
- **状态**：合并+离线验证完成（merge `feac30e`，docs `31a94cb`，§86）；**未安装、未实机**。
- 上游 `1306fb2`（v0.7.0，0.7.2-beta.1 基座，#152 ENEMYEVENT、#154 可破坏物原生删除/滚石 calm、#155 RELOADGUARD Game Over/GSM、#156 Korok 去重）；8 文件 17 处冲突已解，fork 本地增强保留；新测试只加桩不改断言。
- **HLE_REBOOT（LEAD-16 崩溃根因修复，待实机）**：4 次 `FATAL no function at … lr=7001096d10`（垃圾值 "fres"/"Root"）均在 menu 退出 co-op→reboot 后；hle_alloc 堆重置而静态 HLE 缓存未清 → 旧地址被新 boot bmod 节点占用 → 旧缓存写入覆盖节点 vptr；`coop_reset` 现清零这些缓存及全部跨帧静态 HLE 缓存（avl/rip/wfx/chemfx/boltfx/champ/stasisfx/magbeam/fik/hitsnd/stalpart/tp_warp/door_*/gf_buf/ew_mem/wade_hs/wade_sh/road_talk_mem）。
- **游戏/模组**：本机 Savage Wind 仍 **0.7.1-beta.1**（swgame.dll.id=82b4531e…；updater.log 00:19 推迟更新）；0.7.0 Co-op 要求 **0.7.2-beta.1**（gamelib 2d9ceb7fd82e381e），本机无 0.7.2 文件；Linkle 308 文件全为 12-10，无新版（overlay 22:54 重建来自 OVERLAY_VERSION）。**未安装 0.7.0 到 0.7.1 目录**；先把 Savage Wind 升到 0.7.2-beta.1 并启动一次重建 swgame.dll，再安装。
- exe `93282e5af1df289b096abd0335b2d1333bb4c8e4a62668aa8cce5770f691e5bf`（0.7.0/128）；18 模式 `NET_ALL_OK=1`、crate 0、13 独立测试 PASS。
- **未解决崩溃**：12-21 23:39 地图传送加载期 `access violation: read at 0x8`（swgame.dll+a576dbc，CameraEv 线索；保全 crash-20261221-2339）。

### 快速检索
- 按编号：`grep -n '^## LEAD-' OPEN-LEADS.md`
- 按状态：`grep -n '状态' OPEN-LEADS.md`
- 入口：[HANDOVER.md](HANDOVER.md)、[docs/USER-FEEDBACK.md](docs/USER-FEEDBACK.md)、[docs/contact-decisions.md](docs/contact-decisions.md)。
