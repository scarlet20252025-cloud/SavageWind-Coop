# SavageWind-Coop 修复校验记录（VERIFICATION）

## 〇·四、Motion：GPT 审查后的优化与整合（build 16，2026-12-16 21:28）

- **来源**：外部 GPT/Codex 审查优化产出在 `E:\作业\交付\SavageWind-0.6.6-Motion\`（`Motion.patch`、`审查与验证.md`、`SavageWind-Coop-0.6.6-Motion.zip`）；在本地分支 `codex/coop-motion-replay` 上已提交为 `ef7d917`（基于 `fa93a29`）。本分支把它 cherry-pick 为 `06bf1aa`（基于 `02ca5ed` 中文 README 提交）。
- **改动摘要**：
  - RECON 快照从“广播给全房”改为**只发给请求者**：`recon_transfer.inc` 为每个 guest 记录 `{session, next_ns, cursor, end}`，按 50ms 节拍、每次预算 8 个事件（单条 8 物品 = 9 个事件也允许一次）；`coop_net_queue_replay(pid, session, &w, items, n)` 在同一把锁内连续入队标记+物品，总深度超过 32/128 时推迟；只接受 host 来源的强制回放；待处理物品按 origin 隔离。
  - **远端 avatar 运动预测**（`avatar_motion.inc`）：用收包时间估速 + 指数平滑，连续同向采样才外推（水平 ≤0.75m、时间 ≤100ms，包龄 80–180ms 逐步撤回；反向、急停、过密采样、大跨度位移清预测）；`SAVAGEWIND_COOP_AVLEAD_XZ=0` 关水平、`SAVAGEWIND_COOP_AVLEAD=0` 关垂直。
  - 动画紧急发送跳过无用的世界数据组装并保留待发送的动物状态；`build_coop.sh` 从 `runtime/coop_net.c` 的 `#define COOP_VERSION` 读取协议号，修正 manifest 之前硬编码的 `protocol: 107` → 现在 `protocol: 126`。
  - 新增 `tests/test_coop_sync.inc`（sync 模式）与 co-op 测试模式扩展（20 个模式）。
- **本次复核**：cherry-pick 干净；`test_recon` PASS；`test_coop_net` 20 模式（默认/guest/sim/events/upnp/rejoin/names/multi-dish/multi-dish-guest/utf8/sync/multi-world/multi-target/multi-handover/multi/multi-objects/multi-guest/multi-target-guest/multi-objects-guest/multi-world-guest）全部 PASS；`build-20261216s-motion.log` exit 0；部署整包 Co-op 到游戏目录（保留 play/local/mods，Linkle 保持启用），备份 `savagewind.exe.fix-0.6.6-build15.bak`；启动器冒烟 4s 起游戏、无 FATAL、`manifest.json` `protocol: 126`；最终 `savagewind.exe` SHA-256 `2da5c8fb1d6c09928d786786622931ca14a7e93978a24d9ff040518b11476a8a`。
- **未实测**：Motion 的 avatar 预测/急停手感、RECON 按请求者发送在真实 3 人联机下的行为；GPT 报告也标注了同样的未验证项（见 `E:\作业\交付\SavageWind-0.6.6-Motion\审查与验证.md`）。


## 〇·三、RECON：host 权威会话日志 + 反熵快照（build 15，2026-12-16 20:35）

- **目标**：把散落在各处的“事件重传/缓存/重放”收敛为一套**权威状态日志 + 拉取式快照重放**：host 维护会话内所有共享世界事件（flag + 随后的物品奖励）的日志；新玩家加入 / 重连 / 重新进入世界时向 host 请求快照，host 通过可靠事件通道分片重放，接收端对缺失项执行**无视距离/区域的强制应用**，已置位的 flag 直接跳过（幂等、不重复给物品）。
- **数据与协议**：
  - `world.inc`：新增可靠事件类型 `COOP_EV_WORLD_REPLAY 56`（payload = `EvWorld`，其后跟随普通 `EV_ITEM`）与 `COOP_EV_WORLD_REQ 57`（请求快照，len 0）。**协议号仍 126**；旧版遇到未知事件类型会忽略（`world_event_from` 无分支即丢），新事件不破坏旧客户端。
  - `runtime/coop/recon_journal.inc`（新文件，纯数据逻辑、可单测）：`ReconEntry`（crc/area/hashid/pos/flag[80]/最多 8 个 `{name[64], count}`）+ `recon_upsert`/`recon_note_world`/`recon_note_item_o`/`recon_note_local`/`recon_on`（`SAVAGEWIND_COOP_RECON=0` 关）；按 origin 槽记录“当前 EV_WORLD 之后跟随的 EV_ITEM 属于哪个日志条目”；过滤 `Location_*`/`Open_Dungeon`/`Enter_Dungeon`（它们走特殊早退分支，重放会出错/刷副作用）；容量 512 条，满则忽略新条目。
  - `gate.inc`：host 在 `world_event` 的 EV_WORLD（正常路径计算 `peer_world_taken` 之后，含距离不满足而进 WORLDPEND 的）+ EV_ITEM（EV_ITEMs 归属通过 `world_ev_origin` 分槽）以及本地 `acq_send` 三个入口写入日志；`session_flag_record` 不再入日志（避免把 Open_Dungeon/Location/ownplayed 等特殊 flag 带进重放）。
  - `recon_frame`（在 `world_frame` 每帧调用）：guest 检测到世界玩家位图新增（加入/重连）→ 发 `COOP_EV_WORLD_REQ`（发送失败每 2 s 重试一次）；host 收 REQ → 开始快照发送；若发送中又收到别的 guest 的 REQ → 置 `recon_req_again`，当前快照发完后再发一遍（3 人房两人同时/先后请求不丢）。
  - host 快照发送：按 50 ms 节拍每拍最多 8 个可靠事件；每条日志先发 `COOP_EV_WORLD_REPLAY`（EvWorld），再发其 EV_ITEMs；队列满时保留进度（`recon_world_sent`/`recon_send_item`）下一拍续发，不重复发 world replay。
  - 接收：`recon_replay_ev`（在 `world_event_from` 分派）：世界中且 flag 未置 → 立即以 `world_force_apply=true, world_pend_replay=true` 调用 `world_event(EV_WORLD)`（`peer_world_taken = world_force_apply || ...`，绕过区域/距离）；随后到来的 EV_ITEM 按正常路径发放物品（`taken[o]` 已经由 wrapper 保存为 true）。不在世界（加载中）→ 以 `force` 入 `WORLDPEND`（容量 160→? 现 **512**），EV_ITEMs 随 `world_pend_cur` 归入该条；`world_pend_frame` 中 force 条目不再检查区域、加载回来即应用（0.8 s 等待物品到齐），若被处理函数拒绝则重试最多 8 次后丢弃。flag 已置 → 直接跳过（不重复给物品）。
  - 幂等性论证：flag 只会由 0→1（`gdt_get_bool==1` 即跳过），`EV_ITEM` 只在 EV_WORLD 被接受后发放；重复的 WORLD_REPLAY/EV_ITEM 不会重复给物品；日志条目对同一 flag 去重（按 crc+flag），重复物品按 name 更新 count 不追加。
- **校验中发现并修掉的问题（在提交前）**：
  1. 初版把 `session_flag_record` 也作为日志入口 → 会把 Open_Dungeon / MapTower / Location_* 等特殊 flag 收入日志，重放到接收端会反复被早退分支拒绝甚至重复调用 `sinv_loc_peer` → 撤销该入口，仅从正常 EV_WORLD 路径 + host 本地 `acq_send` 记录，并在 `recon_upsert` 过滤这三类前缀。
  2. 初版 `recon_note_local` 依赖全局 `world_ev_origin` 来定位日志条目 → 调用时若 `world_ev_origin` 不是 -1 会写错条目；改为显式 slot 参数（`recon_note_item_o`），并加单测覆盖。
  3. 初版 host 在发送快照期间忽略后续 REQ（且 1 s 限流）→ 3 人房后请求的 guest 收不到；改为 `recon_req_again` 在当前快照结束后重发。
  4. force 重放被拒（如 korok 共享暂存、QUESTBUSY 等）时原 pending 会保留 5 min 反复尝试 → force 条目改为最多 8 次尝试后丢弃；立即应用被拒时若 flag 仍未置则转 pending 重试。
  5. `world_pend_add_ex` 同名条目复用时 `force` 取 OR，且清空旧 items；`recon_replay_ev` 在 flag 已置时显式重置 `peer_world_taken=false` 防后续 EV_ITEM 误发。
- **测试**：
  - 新增 `tests/test_recon.c`（不依赖游戏）：覆盖 upsert/查找、物品按 origin 归属、重复物品更新 count、本地 acq 记录、特殊前缀过滤、空/超长 flag、容量上限。编译命令 `clang -O1 -I runtime tests/test_recon.c -o build/test_recon.exe && ./build/test_recon.exe` → **PASS recon**（512 entries）。
  - `tests/test_coop_net.c` 5 模式（默认/guest/sim/events/upnp）仍全 PASS。
  - 构建 `build-20261216r-recon.log` exit 0（0 error；仅 1 条上游原有 warning）；部署整包 Co-op 到游戏目录（保留 play/local/mods；Linkle 模组保持启用，overlay 未变无需重建）；启动器冒烟 4 s 起游戏、`application version 0.7.101`、无 FATAL、120 fps、multi ctx 20920B。
  - 最终 `savagewind.exe` SHA-256 `a7409e7a41b19fe0…`；备份前版为 `savagewind.exe.fix-0.6.6-build14.bak`。
- **未实测**：REQ→快照→force 应用这条链路**尚未在真实 2–3 人联机中运行过**（单测只覆盖日志数据结构；冒烟是单人启动）。下次联机时应在日志中看到 `recon: asked the host for the session's shared world state` / `recon: player N asked for the shared state: sending M journal entries` / `recon: snapshot sent (M journal entries)` / `recon: applied <flag>`。若出现异常可 `SAVAGEWIND_COOP_RECON=0` 关闭验证。

## 〇·二、0.6.6 整合 + 新一轮同步优化（2026-12-16 12:06–12:16）

- **分支/提交**：`fix/coop-sync-0.6.6`，从上游 `v0.6.6`（`e8d7cc6`，2026-12-16 01:33 UTC 发布）rebase 我们在 0.6.5 上的 3 个提交（`c1f3187` 修复、`e1a4e34` 校验文档、`76aeacf` 构建 ps1 补齐）；**无冲突**（语义复核：`multi.inc` 的 `MULTI_SWAP` 现在同时包含上游 0.6.6 的 `pouch` + 0.6.5 的 `wbinds`/`fik` 与我们的 `hn`/`chemfx` 等 8 项；`coop.c` 的 `reloadsync_due`、`avatar.inc` 的 HAIRNECK/HAIRJUMP/HLEKEEP、`enemies.inc` 的 FPSFAIR/ROTSMOOTH 等均完整）。
- **0.6.6 新特性（已包含）**：
  - Second Wind 与角色 mod（Linkle、Zelda's Ballad）同时启用可在联机中加载（`build_overlay.py` +388 行：保留其文件大小表、pack 内改动）；
  - 模组任务（`world.inc mod_quests_add`：读取 overlay 的 `coop_quests.txt`，Shared progression 下远处也同步；`SAVAGEWIND_COOP_MODQUESTS=0` 可关）；
  - 伙伴腰带小包（`pouch`/`pouch_frame`，随 `MULTI_SWAP` 支持额外 avatar）；
  - 修复 #129 host 在加载切换（如神庙电梯）时因武器绘制残留条目崩溃；
  - 无盾时伙伴拔/收武器手臂动画（`STANCENS`，`SAVAGEWIND_COOP_STANCENS=0` 回退）；
  - co-op setup 不再改动 SWMM+ 自己的文件。
- **0.6.6 新代码与我们的改动交叉复核**：`pouch`/`pouch_frame`、`astree` STANCENS、`avatarbolt`/`evcalm` 的 pouch puppets 都在 avatar/pouch 区域，与我们的 HAIRNECK/HAIRJUMP/HLEKEEP 无重叠；`world.inc mod_quests_add` 在 `named_story()` 尾部调用，不触碰 gate/world flags 逻辑；`build_overlay.py` 变化使 0.6.6 首次启动重建一次 overlay（实际已观察 PROGRESS 100 done）。
- **新一轮同步优化（build 13）**：
  1. **WPREJOIN（water.inc）**：`together` false→true 边沿起 6 s 窗口，host 重新认领 `owner==0` 的水机关轮子（`recon` 条件）与限时/延时开关（`recon_t`）；区域切换/加载早退分支重置 `wp_recon_until_ns`/`wp_together_was`。解决门/读档重聚后静止轮子角度与运行中的限时开关两边永久不一致。
  2. **EXTRAP（enemies.inc）**：接收端用最近两包估计速度（dt 0.01–0.5 s，速度 0.5–15 m/s 才用），把包位置沿速度前推 `min(age, 0.06 s)`；`struct Enemy` 增加 `ex_pos/ex_vel/ex_ns/ex_age/ex_have`；新包检测用 `age` 回落 >2 ms 或位置变化；`SAVAGEWIND_COOP_EXTRAP=0` 关闭。
  3. **OBJANG（objects.inc）**：从连续两包朝向估计角速度（四元数差分轴角，钳制 30 rad/s），把朝向按 `min(age,0.06)` 前推并 `rb_set_angvel` 给刚体；`struct Obj` 增加 `ro_prev_rot/ro_w/ro_rot_ns/ro_rot_age/ro_rot_have`；新包检测用 `age` 回落；`SAVAGEWIND_COOP_OBJANG=0` 关闭；helpers `obj_angvel_from`/`obj_rot_lead`。
- **构建/验证**：build 12（0.6.6 整合，`build-20261216m-066.log`，SHA `4c49502b…`，单测 PASS，冒烟 PASS，overlay 重建 100%）；build 13（0.6.6+三项优化，`build-20261216n-066b.log`，SHA `41a6c161…`，单测 5 模式全 PASS，启动器冒烟 4 s 起游戏，日志 `application version 0.7.101`、`[coop] multi: up to 7 extra avatars (20920 bytes of state each)`、无 FATAL、120 fps）。已整包部署到游戏目录（保留 play/local/mods）；备份新增 `savagewind.exe.fix-0.6.5-build11.bak`（0.6.5+修复）。
- **未实测**：新优化的真实联机观感（外推/角速度是否过冲、水机关重聚认领是否及时、story 多玩家等待），均带环境变量开关便于 A/B；wildlife/PvP 数组化等仍在 backlog。
- **build 14 验证**：`build-20261216o-066c.log` exit 0；单测 5 模式全 PASS；部署整包；冒烟 4 秒起游戏、无 FATAL、120fps；最终 SHA `9f752a8655c37c11…`。
- **第 6 轮补充（build 14）：STORYMULTI（story.inc）**：`story_started` 现在用 `wait_mask`（所有同区、在 `story_range` 内、在世界的其他玩家）而不是只看 partner；`story_hold(c, flow, entry, wait_mask)` 按 origin 收集每个 pending 玩家的 `EV_STORY_ACK`（host relay 带 origin）：全部答 started / 任一答 not-started / 玩家消失或死亡（逐个查 `rs.anim`）/ 120s 超时 才结束；其它玩家自己开始同一过场则回 ACK started 并清该玩家位、等其余人；不同过场仍照旧回 not-started 并结束。校验：`coop_net_send_event(EV_STORY_ACK)` 非 pairwise，host 会广播并带 origin；`gate.inc` 的 EV_STORY(7) 对所有 origin 都进 `story_ev`。两玩家行为与旧逻辑等价（mask 仅 partner 一位，语义一致），三玩家时额外 guest 的 wait/ACK 生效。



## 〇、0.6.5 整合（2026-12-16 04:16，第二轮校验）

- **分支/提交**：前 28 项修复 + V1–V7 先提交在 `fix/coop-sync-0.6.4`（`f435ba1`）；从上游 `v0.6.5`（`ab8b7c6`）新建 `fix/coop-sync-0.6.5` 并 cherry-pick 得到 `3964dd5`。主线 `main` 未动。
- **冲突**：仅 `runtime/coop/multi.inc` 的 `MULTI_SWAP` 列表一处。上游新增 `X(wbinds) X(fik)`，我们新增 `X(hn) X(chemfx)` 等 8 项——已合并为一行（两项都保留）。`coop.c`、`avatar.inc`、`enemies.inc` 自动合并成功，逐 hunk 复核：
  - `coop.c`：上游新增 `stop_anim_hard`/`astree_snapped`、`avl` 的 `fx_wade*` 字段、`footik.inc` include（在 `multi.inc` 前）、`footik_frame` 调用（在 `armor_frame` 后）；我们的 `reloadsync_due` 改动仍在原位，与上游行不冲突。
  - `avatar.inc`：我们的 HAIRNECK（V1 修正版：look 0 跳过 hairneck+headfix）、HAIRJUMP、`HLEKEEP` + 清零句柄缓冲、`multi_in_pid()` 均完整保留；上游 0.6.5 的足部 IK（`footik.inc`）、手持武器 `wbinds`、胸带等改动未触碰 HAIRNECK/HAIRJUMP/inputs_reset 区域。`multi_in_pid()` 在 `looks.inc` 中仍存在。
  - `enemies.inc`：上游新增 `wbinds`/`stasisfoe_hook_on` 钩子（1232–1332 区），我们的 `ENEMY_FOLLOW_MAX_AGE=3.0`、`FPSFAIR`、`ROTSMOOTH`、`heard_long` 常量改动均在各自位置；无重复/错位。
  - `multi.inc`：除 MULTI_SWAP 合并外，我们的 `HLEKEEP`/清理保留块在 0.6.5 的 `multi_frame` 中位置正确（0.6.5 未改该清理块）。
  - 上游 0.6.5 新增的 `stop_anim_hard`/`astree_snapped`（coop.c 文件级静态）**未**加入 MULTI_SWAP：它们是拔/收武器瞬间同帧的临时标志（上游设计），我们未改动，记录在案供 3 人实测观察。
- **0.6.5 新特性已包含**：斜坡/岩石脚部贴地（`footik.inc`）、浅水伙伴水波水花、拔/收武器动画&手持装备贴手（`wbinds`）、希卡石板髋部、胸带、SWMM+ 世界 mod 打包修复、简体/繁体中文菜单（PR #127）。
- **构建**：`build-20261216l-065.log` exit 0；`Co-op/VERSION`=0.6.5；manifest `version: 0.6.5`、`protocol: 107`（线协议仍 126）；仅 1 条上游原有 warning（`relay_skipped`）。
- **单测**：5 个模式（默认/guest/sim/events/upnp）全 PASS。
- **冒烟**：启动器不再弹更新（`updater.log`: current 0.6.5, latest 0.6.5）；首次启动重建 overlay（`overlay-setup.log` PROGRESS 100 done，属 0.6.5 预期）；游戏日志 `application version 0.7.101`、`[coop] multi: up to 7 extra avatars (20528 bytes of state each)`（增大来自 0.6.5 的 fik/wbinds）、无 `FATAL`、120 fps。测试进程已关闭。
- **部署**：整包 `build/coop-dist/Co-op/.` 覆盖到游戏目录（保留 `play`/`local`/`mods`）；备份 `savagewind.exe.official-0.6.4.bak`（官方 0.6.4）与 `savagewind.exe.fix-0.6.4-build10.bak`（0.6.4+修复 build 10）。最终 `savagewind.exe` SHA-256 `d35f1c5168aa5240…`。
- **队友**：所有人必须用 0.6.5+修复整包（协议 126 仍兼容 0.6.4，但 0.6.5 的 overlay 变了，首次启动会各自重建一次 overlay，约几分钟，属正常）。
- **未做**：真实 2–3 人联机实测；0.6.5 的足部 IK/武器绑定/中文菜单与我们的修复在真实游戏中的联机观感（需实测）。
- **整合后复查又补一处（build 11b）**：对比官方 0.6.5 zip 发现，官方 Co-op 还包含 `launcher_common.ps1`、`setup_coop.ps1`、`armor_dye.py`、`look_clips.py`，而我们的源码构建脚本 `Co-op/build_coop.sh` 没有复制这 4 个文件；0.6.5 的 SWMM+ 世界 mod 修复（`PACKFALLBACK`）正好在 `launcher_common.ps1` 里。已在 `build_coop.sh` 补上这 4 个文件的复制，并把它们加入 `build/coop-dist/Co-op`、manifest 与 zip，重打 zip 后同步到游戏目录 `Co-op\`（`launcher_common.ps1`、`setup_coop.ps1`、`armor_dye.py`、`look_clips.py`、`manifest.json`）与桌面交付包；`savagewind.exe` 字节未变（SHA 仍 `d35f1c51…`）。


> 2026-12-16 · 对象：`E:\肥鱼不乐园\SavageWind-Coop` 工作树中此前的 28 项修复（构建 1–9，18 个文件、+531/−116 行）。
> 方法：**逐 hunk 重读 diff 与周边原始源码**（不是凭印象）、核对线程/锁、内存/HLE、状态机、协议线布局、边界条件、日志与性能副作用；然后对修改后的代码重新构建（第 10 次构建 `build-20261216k.log`）、跑全部 co-op 单元测试、启动器冒烟。
> 未做：真实 2–3 人联机实测（需要用户与队友）。

## 一、结论摘要

- 28 项修复中，**逻辑主体全部成立**（没有发现会直接崩溃或破坏协议的错误；线布局与 `COOP_VERSION 126` 未改）。
- 校验过程中**发现并修正了 7 处真实缺陷/风险**（下节 A 组），另做了 2 处一致性改进（B 组）与 1 处文档/注释纠错。
- 校验后最终构建：**build 10**（`savagewind.exe` SHA-256 `7113c8b92934ac30…`），编译 0 error、仅在改文件里 1 条上游原有 warning（`relay_skipped`）；单元测试 5 模式全 PASS；启动器冒烟到 `application version 0.7.101`（Savage Wind 0.7.1-beta.1），日志 0 `FATAL`。
- 已部署到 `E:\Games\...\v0.7.0\Co-op\savagewind.exe`，官方原版备份仍为 `savagewind.exe.official-0.6.4.bak`。
- **上游提醒**：校验期间上游发布了 **0.6.5**（2026-12-15 17:28 UTC，协议仍 126）。启动器现在会弹窗询问是否更新；**点 Update 会用官方 0.6.5 覆盖掉本构建（修复全部丢失）**。请点 **Not now** 或 **Skip this version**；若想用 0.6.5 的新特性（脚踩斜坡、浅水涟漪、收武器等），需要把本仓库修复 rebase 到 0.6.5 后重新构建（另行处理）。

## 二、校验中发现并修正的问题（A 组，全部已改并重新构建/单测/冒烟）

| # | 位置 | 发现的问题（为什么） | 修正 |
|---|---|---|---|
| V1 | `avatar.inc` `armor_frame` HAIRNECK 改动 | 我们让 `hairneck()` 对原版 Link（`look==0`）不调用；但原代码是 if 链：`hairneck()` 失败后**会落到 `headfix()`**（默认开启，矩阵做法带缩放/外推风险）。于是原版 Link 不是“直接复制身体矩阵”，而是改走 `headfix`——与文档不符，可能重新引入头发拉伸。 | 改为：`hairneck_here` 为 true 时才依次尝试 `hairneck` → `headfix`；对原版 Link（且未设 A/B 环境变量）两者都跳过，走纯矩阵复制。 |
| V2 | `coop.c` RELOADSYNC 调用点 | `reload_guard_frame` 的返回在**60 秒超时**时也为 true；超时可能仍处于加载/拆卸（`local_in_world()` 为 false）。`reloadsync_apply` 会 `walk_actors` + 写 GDT flags，此时调用不安全（原死亡路径只在 `alive_ready` 后调用）。 | 用 `static bool reloadsync_due`：guard 结束只置位；仅当 `gc && local_in_world()` 才真正调用 `reloadsync_apply`（超时后世界回来时补做）。 |
| V3 | `gate.inc` WORLDPEND 重试 | ① 重放后仍超距时，`world_event` 末尾的 "not here" 日志每 0.5 秒刷一次；② 若该 flag 期间已被本地置 1，重放会每 0.5s 命中“already taken here too”并刷日志直到 5 分钟 TTL；③ `world_pend_cur` 只是下标，`world_pend_frame` 用“与末尾交换”删除条目后，cur 可能指错条目或越界；④ 同一 flag 再次到达时把新物品追加到旧列表（应为新事件重置）。 | ①② 重放路径不再打 not-here 日志；重放前 `gdt_get_bool(w.flag)==1` 直接丢弃。③ 新增 `world_pend_drop(i)` 维护 `world_pend_cur` 并加越界检查。④ 同键复用条目时重置 `w/n/at_ns`。 |
| V4 | `switches.inc` SWJOIN | ① `sw_was_together` 未在切区/加载的早退分支清零：若两人几乎同时进入新区域（`together` 一直 true），`joined` 不触发，新区域开关状态不重放；② 移动 `sw_was_together` 到大循环前时文件里出现重复声明（编译前静态检查发现并消除）。 | ① 在 `here != sw_area || !local_in_world()` 分支置 `sw_was_together=false`；② 函数开头只声明一次。 |
| V5 | `avatar.inc` `avatar_inputs_reset` | 保留了 `glide_h/mg_h/mg_move_h` 指针，但不像 shock/ice/fire 那样清零 0x20 缓冲区；旧的 slink 记录可能被下一 avatar 的 `slink_live_sound()` 当成“还在播”，从而跳过重新发声。 | 对 3 个保留句柄做与 shock/ice/fire 相同的 `memset(…,0,0x20)`。 |
| V6 | `coop_steam.c` SEND25 退避 | 退避状态原为 helper 全局（`block_until_ns/fails` 单份）：host 有多个 Steam guest 时，一个拥塞 peer 会把发给其他 peer 的包一起压掉。 | 改为按 peer 槽位（`[PEERS+1]`）各自的退避与失败计数。 |
| V7 | `coop_net.c` GUESTLOST 日志 | `else if (lost_said)` 分支只要 `host_lost` 变 false 就打 “host is back”，但当 `have_peer/peer_session` 被清空（停止联机）也会进这里，产生误导日志。 | 仅当 `have_peer && views[0].at_ns` 且 10s 内有包才打 “host is back”。 |

## 三、一致性与文档改进（B 组）

- `rot_step` 注释与交付文档写的“转向超过 ~35° 直接到位”不准确：`dot < 0.82` 对应整角 `2*acos(0.82) ≈ 70°`。已把源码注释与 `修复说明.md` 改为 ≈70°（行为不变：小角度 nlerp 平滑、大角度直接到位）。
- 校验期间确认 `reloadsync_apply` 末尾会 `flag_n=0` 重新基线，因此 `WORLDHOLD`（去掉 `else flag_n=0`）在死亡/读档路径不会留下陈旧基线；区域切换时 `world_reset()` 仍会清基线。
- 清理了仓库根目录中由之前 pip 安装遗留的空临时目录 `pip-*`（未跟踪，非修复内容）。

## 四、逐项校验表（原 28 项）

| 项 | 内容 | 结论 | 校验依据 / 备注 |
|---|---|---|---|
| 1 | `MULTI_SWAP` 加 `hn`/`chemfx` + 6 项多玩家状态；休眠清理保留 HLE 句柄 | ✅ 通过 | 核对：新增字段均为文件级 static（`avatarsnd.inc`/`astree.inc` 在 `avatar.inc` 末尾 include，早于 `multi.inc`），类型可 `__typeof__` 拷贝；`snd_step_map` 为纯 POD；`hn` 清 actor/id 使下次以不同 actor 进入 release 分支；`chemfx` 保留 h 且清 actor/on。 |
| 2 | HAIRNECK 仅 `look>0` | ⚠️ **V1 修正后通过** | 见 V1。 |
| 3 | 普通读档结束调用 `reloadsync_apply` | ⚠️ **V2 修正后通过** | 见 V2；`reload.inc` 各提前 return 改为 false 已核对。 |
| 4 | `ENEMY_FOLLOW_MAX_AGE` 1→3s；`heard_long` 常量 | ✅ 通过 | 与 host 侧 `heard_long`（原 3.0）一致；副作用：`HOLDFOLLOW` 条件（`host_runs=false` 但 `heard_long`）因此成死代码，不产生错误行为，只是不再需要；未删。 |
| 5 | `animal_max` / `npc_keep` 槽位公式 | ✅ 通过 | `slots=16-road_keep`（road_keep≤3），`loaded_max=slots-min(unloaded_hurt,3)≥10`，`npc_keep=min(npc_n,16-loaded_max)`，`animal_max=loaded_max-npc_keep≥4`；不会负数或越界。 |
| 6 | objects 发现半径 80→120 | ✅ 通过 | 与 `obj_near_any` 清理/共享的 120m 一致。 |
| 7 | drops 发送条件改 `drop_any_peer_near` | ✅ 通过 | 同区 + IN_WORLD + age≤3 + 距离判定；接收端仍按自己的距离 70m 过滤；`drop_partner` 仅用于日志。轻微代价：每 drop 每帧多次网络锁（≤32 drops、≤8 玩家），可接受。 |
| 8 | `DROPSHOLD`：`!here` 时不清 drop 表 | ✅ 通过 | `drop_alive()` 有 unit id/actor 校验，回来后失效 actor 走 !alive 分支；真换区（`here != area_was`）或 `!drops_on()` 仍清；`!here` 直接 return 前不执行后续逻辑与原行为一致。 |
| 9 | `WORLDHOLD`：去掉 `else flag_n=0` | ✅ 通过 | 见 B 组；`reloadsync_apply` 末尾 `flag_n=0`、`world_reset()` 负责换区/装载重基线。残余风险：非读档加载且区域/表数相同导致 `count==flag_n` 但内容不同时会按旧 `flag_val` 对比（极端情况，记录在案）。 |
| 10 | `OBJ_MAX` 160→320 | ✅ 通过 | 仅静态表变大（~+20KB，栈上 `owned[OBJ_MAX]` ≈1.3KB）；发包仍受 `COOP_OBJ_MAX` 轮转。 |
| 11 | `HAIRJUMP` 瞬移重建头部 puppet | ✅ 通过 | 仅 `d2>400`（>20m 瞬移）触发，`env_on` 默认开；在 `avatar_frame` 内作用于当前 per-avatar 上下文；`pup_drop` 已定义在前。 |
| 12 | FPSFAIR `follow_step`/`enemy_frame_dt` | ✅ 通过 | 60fps 时 `f=1` → `k` 不变；dt 只在 2ms–100ms 更新；glide 的 0.12m/帧上限同步缩放保持每秒速度；`enemies_frame` 提前 return 时 dt 不更新（保持旧值，可接受）。 |
| 13 | ROTSMOOTH `rot_step` | ✅ 通过（注释已纠错） | 最短弧（点积<0→s=-1）；`c2/t2` 不在 (0.25,4) 时 snap；大角度 snap；写入 body 与 `enemy_put_mtx` 均改用 `e->rot`；`yiga_snap` 直接到位。阈值注释见 B 组。 |
| 14 | EPOSEORIGIN：enemypose host relay + pad8 origin | ✅ 通过 | 校验 `pad8<COOP_MAX_PLAYERS`；host 收客机包后仅转发给其他 world guest（重写 session/echo），接收端 seq 槽按 origin 分离（pad8?pad8:L），不会与 host 自有序号互相顶掉；2 人时 pad8=0 与旧行为等价。`tests/test_coop_net.c` 的 pad8 断言已同步更新。 |
| 15 | enemyrag 阈值 0.3→0.5 / 0.15→0.30 / 0.3→0.5 + `erag_world_any` | ✅ 通过 | `erag_world_any` 与原 partner 语义一致（age<2.0、IN_WORLD）；`erag_send` 中两处距离判定替换正确；放宽阈值与“GETUPFIX”注释一致。 |
| 16 | RELAYACK：take_events 容量预检/回滚 | ✅ 通过 | 逐分支核对：target 满回滚 `w->in_last=e->id-1` 并 break（不消费不 ack）；broadcast 前对所有 `g!=L&&link_world(g)` 检查 `out_count<EVENT_QUEUE`，满即回滚 break；本地 `in_count` 满仍 break；`ev_pairwise` 判定前后一致；`link_push` 失败仅防御日志（预检后不应发生）。 |
| 17 | LEFTRETURN：left_session/left_addr + left_return_ok + unretire | ✅ 通过 | 30s 清理记录 left 并 retire；`left_return_ok` 要求槽位未使用且地址匹配；host_admit 新客机分支 unretire 并清 left；新 session 顶替路径清 left；前向声明 `unretire` 与 resume 逻辑一致。 |
| 18 | LOSTLOG：guest 的 host 只在 5s 有包时在线 | ✅ 通过 | 与 `coop_net_players(5.0)` 的语义一致，仅影响状态日志。 |
| 19 | GUESTLOST：guest 10s 无 host 包暂停世界流量、1Hz 探针 | ⚠️ **V7 修正后通过** | 核对 send_local 尾部：partner 路径的 ep/vp/op/eq/fp 都在 `if (send && world …)` 内；`ap/rp` 只受 `send` 门控（探针包速率 1Hz，可接受）；`send=false` 时整包不发；extra[] 仅 host 使用。锁：代码在 `lock` 持有区间内读 `views[0].at_ns`，安全。 |
| 20 | SEND25：Steam result 25 退避 | ⚠️ **V6 改进后通过** | 250ms/500ms/1s/2s 移位计算正确（fails=1→250ms…≥4→2s）；改为按 peer 槽隔离；成功清零。 |
| 21 | REJOINRECON：重聚 host 重新认领 owner==0 | ✅ 通过 | 边沿检测放在 `fb_together` 之后（`!together` 分支 return 前已更新 `together_was`）；仅 host、8s 窗口、`owner==0 && settled && !theirs`；`gen` 取 `ro.gen` 较大者+1；`changed_ns=now` 进入 1.5s calm。已知边界：若 host 刚读档（位置旧）而 guest 更新，会以 host 为准（已在限制中说明）。 |
| 22 | objects 跟随 `o->put` 用真实帧 dt | ✅ 通过 | 用上一帧 `o->driven_ns` 计算 fdt，限 4–100ms，避免第一次/大停顿时异常；其余逻辑不变。 |
| 23 | SWJOIN：任意区域回放 hit 开关 on/off，`sw_hits_in` 8→`SW_MAX` | ⚠️ **V4 修正后通过** | 所有 `sw_hits_in` 循环已改 `SW_MAX`（grep 核对）；`EvSwitch` 初始化字段顺序与原来一致；接收端 `e.area != local_area()` 过滤在同区重放时成立。 |
| 24 | `runes.inc` together 改任意同区世界玩家 | ✅ 通过 | 仅替换 together 计算，`me` 仍为本地位置；`coop_net_view` 恢复 -1。 |
| 25 | `beast.inc` catch-up together 任意同区世界玩家 | ✅ 通过 | 逻辑同 24；`rs` 后续不再使用，已用局部 `r2`。 |
| 26 | `sharedinv.inc` `sinv_twin_partner_here` 任意同区世界玩家（CDungeon） | ✅ 通过 | 与原逻辑等价（不检查 IN_WORLD 标志，与原实现一致）；`age<=5.0`。 |
| 27 | `story.inc` 共享过场发送门 `peer` 任意在世界的玩家 | ✅ 通过 | 仅放宽是否发送的判断；后面的 `rs.pos`/`rs.area`（等待剧情 ACK 的距离/区域）仍取 partner 的 state，partner 不存在时走原“不等待”逻辑。`story_hold` 多玩家 ACK 仍 backlog。 |
| 28 | `test_coop_net.c` pad8 断言更新为 `COOP_MAX_PLAYERS` 非法 | ✅ 通过 | 与 EPOSEORIGIN 校验一致；5 个测试模式全 PASS。 |

## 五、构建 10 后的实测记录

- `Co-op/build_coop.sh` 全流程 exit 0；编译日志 `E:\肥鱼不乐园\botw-coop-research\build-20261216k.log`。
- 单测：`tests/test_coop_net.c` 默认 / guest / sim / events / upnp 全部 exit 0。
- 冒烟：`Savage Wind Co-op.exe` 启动（先点掉 0.6.5 更新弹窗的 **Not now**）→ `savagewind.exe` 进程主窗口 “Savage Wind” Responding；`Co-op/play/savagewind.log` 新时间戳，`application version 0.7.101`，`[coop] multi: up to 7 extra avatars (19240 bytes of state each)`，无 `FATAL`，120 fps。
- 部署：`Co-op\savagewind.exe` = SHA `7113c8b92934ac30…`。

## 六、仍无法由静态/冒烟证明的部分（需真实联机）

- 重放/退避/中继/认领等运行时行为在真实 2–3 人联机中的观感与稳定性（如 WORLDPEND 在 40m 边界的重放、RELAYACK 在队列满时的重传延迟、REJOINRECON 对物理对象的观感、HAIRNECK 改动后头发是否仍会飞出）。
- 建议：三人用 build 10 联机后把各自 `Co-op\play\savagewind.log` 留存；若头发仍飞出，可 A/B `SAVAGEWIND_COOP_HAIRNECK_LINK=1`、`SAVAGEWIND_COOP_HAIR=0`、`SAVAGEWIND_COOP_HAIRJUMP_RESET=0`。
