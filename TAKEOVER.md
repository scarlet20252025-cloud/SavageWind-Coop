# Savage Wind Co-op 完整接手优化说明（TAKEOVER，给 GPT/Codex）

> 面向：接手的 GPT/Codex 或下一任维护者。**这不是只让你审查的交接，是让你（或你的 Codex 工作区）继续把剩余优化做完、做好、验证完并交付的完整接手包。**
> 时间：2026-12-16 21:45（Asia/Shanghai）。仓库：`E:\肥鱼不乐园\SavageWind-Coop`（用户 fork）。
> `origin` = `https://github.com/scarlet20252025-cloud/SavageWind-Coop`；`upstream` = `https://github.com/Jaumjvrs/SavageWind-Coop`。
> 基线：上游 **v0.6.6**（`e8d7cc6`）；已推送分支 `fix/coop-sync-0.6.6` 与 `main`（代码提交 `5b011ee`，含全部修复 + RECON + Motion；其后 `6b350ee` 仅增加/更新文档 `TAKEOVER.md` 并清理过期台账）。

---

## 0. 你的任务（接手，不是只审查）

1. 继续在 `fix/coop-sync-0.6.6` 基础上做系统性的联机同步/稳定性优化。**保留已有的全部修复与设计，不要回退**。
2. **先看当前工作树**：另一个 Codex 会话（分支 `codex/coop-flow`）正有一组**未提交**优化（§7），工作树可能仍在被并发编辑。以包内 `wip/` 快照为基准，接续完成它：构建 → 单测 → 冒烟 → 部署 → 文档；或把它整理成提交放到新分支。
3. 按 §5 的规范：每项改动必须经过构建、自动化测试、启动器冒烟、部署、记录；真实多人游戏验证只能由用户联机完成，**不要写“已验证”**。
4. 保持协议兼容约束：`COOP_VERSION 126` 不轻易升；已有包结构不变；新增事件类型才可被旧版静默忽略。

---

## 1. 必读顺序（约 30 分钟）

1. `TAKEOVER.md`（本文件）
2. `COOP-UNDERSTANDING.md` —— 架构地图（198 行：网络层、权威模型、子系统、日志关键词、设计边界）。**这是最重要的架构文档。**
3. `WORK-SUMMARY.md` —— 做过什么、构建/验证/交付记录、已知 backlog。
4. `VERIFICATION.md` —— 逐项校验（28 项 + V1–V7 + 上游整合 + RECON 设计/校验 + Motion 细节）。
5. `HANDOVER.md` —— 改动来源、最易误解点、审查挑刺清单（它的“main 仍 f4a4e06”一句已过时，以本文件 §2 为准）。
6. `Motion-审查与验证.md` —— 上一轮 GPT/Codex 审查报告（Motion 的前身）。
7. `FIXES-PROGRESS.md` —— 历史台账（build 1–16）；旧“待办清单”在 §8 被取代。
8. 代码：`runtime/coop.c`（include 顺序，620–711 行）→ `runtime/coop_net.h/.c` → `runtime/coop/*.inc`。

---

## 2. 当前状态（接手先核对，不要相信过期数字）

- **已推送**：`origin/fix/coop-sync-0.6.6` 与 `origin/main` = 代码 `5b011ee` + 文档提交（`6b350ee` 起；2026-12-16 21:39 起推送成功，origin 是用户 fork）。
  本地 `fix/coop-sync-0.6.6` 若落后于 `5b011ee`，先 `git fetch` / fast-forward，不要 force-push 覆盖。
- **本机部署**：build 16（`fix/coop-sync-0.6.6` + Motion），`E:\Games\The Legend of Zelda Breath of the Wild v0.7.0\Co-op\savagewind.exe`，SHA-256 `2da5c8fb1d6c09928d786786622931ca14a7e93978a24d9ff040518b11476a8a`；启动器冒烟通过（0.7.1-beta.1，无 FATAL，manifest protocol 126）。游戏目录还留了 `savagewind.exe.official-0.6.4.bak` 与 `savagewind.exe.fix-0.6.6-build15.bak`（回滚用，不要删）。
- **自动化测试（build 16）**：`tests/test_recon.c` PASS（512 entries）；`tests/test_coop_net.c` 20 个模式全 PASS（默认、guest、sim、events、upnp、rejoin、names、multi-dish、multi-dish-guest、utf8、sync、multi-world、multi-target、multi-handover、multi、multi-objects、multi-guest、multi-target-guest、multi-objects-guest、multi-world-guest）。
- **未实测（只能用户联机验证）**：真实 2–3 人游戏内全部修复的实际效果；RECON 的 REQ→快照→force 应用链路（含加载期暂存、3 人并发、按请求者发送）；Motion 的运动预测手感；3 人 15–20 分钟闪退是否消失（根因 HLE 泄漏已代码级证实并修复）。观察日志关键词见 `COOP-UNDERSTANDING.md §8`，重点 `recon:`、`multi:`、`steam: send ... failed`、`enemyrag:`、`reloadsync:`、`multi ... re-claimed`、`recon ... after loading`。
- **当前分支与工作树**：checkout 在 `codex/coop-flow`（HEAD = `5b011ee`，与 fix 分支同一 commit），但有**未提交 WIP**（§7）。`main` 本地分支可能仍指向旧的 `f4a4e06`，远端已更新；不要被本地旧 `main` 误导。
- **其他本地分支**：`fix/coop-sync-0.6.4`、`fix/coop-sync-0.6.5`（历史版本，已被 0.6.6 取代）；`codex/coop-motion-replay`（Motion 原始提交 `ef7d917`，已 cherry-pick 为 `06bf1aa` 并在 fix 分支）。

---

## 3. 架构速览与不可遗漏的细节（检查清单）

> 详细版在 `COOP-UNDERSTANDING.md`；这里列出接手时最容易踩错、最影响正确性的点。**改任何模块前先对照本表。**

### 3.1 运行形态
- BOTW 重编译（`savagewind.exe` + 运行时生成的 `swgame` 库），co-op 是插在 runtime 的同步层，**每台 PC 跑完整游戏**。不是独立服务器，不改游戏逻辑本身。
- 主线程每帧 `rt_coop_game_frame()`（`runtime/coop.c:714` 起）：`publish_local` → 读档守卫/恢复 → 各模块 `*_frame` → 消费事件。**必须先看 `coop.c` 的 include 顺序（约 620–711 行）**：所有 `.inc` 是同一翻译单元的 static；`multi.inc` 最后，依赖前面全部 static。
- 网络线程（`coop_net.c`）：只更新 `views[]`/队列/传输；**不调用游戏代码**；游戏线程通过 `coop_net_*` 读/发，`coop_net_next_event_from()` 取事件分发给 `world_event_from`/各 `*_ev()`。

### 3.2 网络与协议（`runtime/coop_net.h/.c`，`coop_net.c` 约 4.5k 行）
- 传输：UDP（默认端口/房间码）或 SteamNetworkingMessages（helper 进程 `coop_steam_proc.inc`；result 25 队列满已做退避，`SEND25`）。`COOP_VERSION 126`（`coop_net.c` 顶部）是 0.6.3.x–0.6.6 互通用版本。
- 会话：`local_session`、`peer_session`、`retired[]`（旧 session 拒收）、`resume`；**不要清 `have_peer/peer_session`**（失联后同 host 回来要能自动恢复；`GUESTLOST` 只停世界流量并 1Hz 探针）。
- 多玩家（`COOP_MAX_PLAYERS 8`，默认 3 人）：host 对每个 guest 维护 `conn[g]`/`wl[g]`/`views[]`；`partner_pid` 是第一 guest，其余 extra guest 在 `SAVEWIND_COOP_MULTIWORLD`（默认开）且角色 `COOP_ROLE_WORLD` 时共享世界；`coop_net_view(pid)` 切视图，用完 `coop_net_view(-1)` 复位。所有“只看 partner”的判断在 3 人下都是 bug 候选（已有 `coop_net_world_players()`、`obj_near_players()`、任意同区判定等）。
- 包（按大小/magic 区分）：`CoopPacket`（state 1464B, 20Hz）、`CoopEnemyPacket`（SWCE，最多 16 项，host 合并给每个 guest）、`CoopEventPacket`（SWCV 可靠事件）、`CoopObjPacket`（SWCB，`CoopObject`）、`CoopAsTreePacket`、`CoopPosePacket`、`CoopEnemyPosePacket`（SWCD）、`CoopNamePacket`、`CoopFaunaPacket`、`CoopChallenge`、`CoopVoicePacket`、分片 `SWCK`（>1160B 拆最多 2 片、无重传）。
- 事件（可靠有序，`EVENT_QUEUE 128`，每包≤8，id/ack/重发）：type 低 8 位是类型，**高 8 位是 origin/权限目标语义**（`coop_net_send_event_to(pid, type…)`；`ev_pairwise()` 只发给 partner；`take_events()` 是 host 中继核心：`RELAYACK` 目标/广播队列满时不 ack 并回滚 `w->in_last`，等重发）。新增事件：`COOP_EV_WORLD_REPLAY 56`、`COOP_EV_WORLD_REQ 57`（RECON）；`COOP_EV_WORLD 1 / EV_ITEM 2 / EV_SWITCH 5 / EV_SWITCH_HIT 6 / EV_STORY 7 / EV_OBJ 8` 及 `COOP_EV_*` 9–55 见 `coop_net.h`。
- `CoopEnemyPosePacket.pad8` 用作 host 中继 origin（`EPOSEORIGIN`）；`CoopObject.flags` 高 4 位在 WIP 中被 host 用作 relay residence time hint（见 §7，必须保持 `o.flags & 0x0F` 语义）。
- 分片/重组、`COOP_MTU_PAYLOAD 1160`、`MAX_DATAGRAM`、`COOP_ENEMY_MAX 16` 等常数在 `coop_net.h` / `coop_net.c` 顶部；改线格式前先评估分片与旧版兼容。

### 3.3 权威模型（“谁说了算”）
- **host**：时间/天气/血月；敌人 owner 选谁跑；host 保存；玩家入房/中继/事件路由；**RECON 共享世界状态的权威日志源**。
- **敌人**：host 选 `guest_runs/owner_pid`；owner 跑真实 AI，发 `CoopEnemyDamage{hash,damage,flags,pos[3],rot[4],as[32]}`（无速度/角速度/相位）；跟随着冻结 AI（`actor+0x518` `ENEMY_SKIP_AI 0x40`），`follow_step`/`rot_step` 每帧写刚体位姿；`ENEMY_FOLLOW_MAX_AGE 3.0s` 与 host `heard_long` 对齐；槽位 `npc_keep=min(npc_n,16-loaded_max); animal_max=loaded_max-npc_keep`。
- **对象**：无 host 权威，各端可 claim（`gen` 代数 + 冷静期/抢占阈值；tie 低 pid）；owner 20Hz 发 `CoopObject{hash,gen,flags,pid,pos,rot,vel}`；跟随着 `rb_set_transform`/`rb_set_linvel`/`rb_set_angvel`；`OBJ_MAX 320`、发现/共享半径 120m（overworld）、`OBJ_CALM_NS`/`OBJ_SETTLE_NS`；重聚 host 重新认领（`REJOINRECON`）。
- **世界 flag/箱子/物品**：`EvWorld{flag,hashid,area,pos}` + 若干 `EvItem{count,name}`（`EV_WORLD` 后跟 `EV_ITEM`）；`world_flags()` 监测 GDT bool → `acq_send()`；接收端按 `share_radius()`（默认 40m；箱子/克洛格 120m；神庙/神兽/城堡等整区；`shared_prog` 全图）与区域判断；`gdt_get_bool==1` 幂等跳过；`session_world_flags`（2048）用于读档恢复 `reloadsync_apply`；`WORLDPEND`（512）缓存超距/异区/加载中；**RECON**：host 会话日志（`recon_journal.inc`，512 条，过滤 `Location_*`/`Open_Dungeon`/`Enter_Dungeon`）→ guest 见新玩家位图时发 `WORLD_REQ` → host 按请求者 `recon_transfer.inc` 分批发 `WORLD_REPLAY` + `EV_ITEM` → 接收端 force apply（只接受 host 来源；已置位跳过；失败入 WORLDPEND 最多重试 8 次）。
- **掉落物**：`drops.inc` 自有 id `COOP_DROP_ID|tag|counter`、`COOP_EV_DROP`（pos/rot/vel/angvel/life/flags）与 `COOP_EV_DROP_GONE`（PICKED/VANISHED），`drop_race`/`drop_picked`；`DROPSHOLD`（短暂离世保留）、`DROPRESHARE`（新/回归玩家重发 resting drop）；默认各端一份掉落（`ONEWORLD` 默认关，实验性 2 人）。**不要把设计当 bug 改**（见 §4）。
- **玩家化身**：`avatar.inc` + 多 puppet（装备/防具/头发等，`Dm_Coop*` actor）、`astree.inc` 动画树、`ragdoll/aim/grip/cyclefx/horse/...`；`avatar_frame` 平滑（`k=dt*12`，>20m 瞬移）写 actor 矩阵；头发 puppet 自带 11 根 Havok 布料，`HAIRNECK` 仅 `look>0` 生效（原版 Link 跳过），>20m 瞬移重建头 puppet（`HAIRJUMP`）；Motion（`avatar_motion.inc`）收包估速+平滑预测（水平≤0.75m、≤100ms，包龄 80–180ms 撤回，`SAVAGEWIND_COOP_AVLEAD_XZ/AVLEAD` 可关）。
- **多玩家上下文**：`multi.inc` 的 `MULTI_SWAP` 是**文件级/函数内 static 的 per-avatar 状态列表**，漏一个就会串状态；漏 `hn` 曾导致 3 人每帧泄漏 5 个 HLE 节点（~15–20 分钟后 `0xC0000409`）。休眠 context 清理时保留 HLE 句柄（`hn` 节点、`chemfx`、`avl.glide_h/mg_h/mg_move_h`、`boltfx.h` 等），只清 actor/id。加任何 per-avatar static 必须：加入 `MULTI_SWAP` + 检查 dormant 清理是否需要保留句柄。
- **其他子系统**：`switches.inc`（`SWJOIN` 重聚回放 hit 开关）、`water.inc`（`WPREJOIN` 重聚重新认领 wheel/timer）、`runes.inc`（任意同区玩家）、`story.inc`（`STORYMULTI` 多玩家 ACK/等待）、`beast/sharedinv/hostsave/mapmark/ping/weather`、`pvp/beams/shots/arrows/voice/split/upnp/commands`。

### 3.4 设计边界（不要误改）
- 默认每人各自一份敌人/破坏物掉落（`ONEWORLD=1` 才共享，实验性、双方都开、2 人）；箱子通过 `EV_WORLD+EV_ITEM` 双端给；默认共享半径 40m；随机小动物/昆虫、草、部分环境各自世界；树倒不跨存档持久；门只同步动画不共享碰撞；不做确定性锁步/回滚。
- `MULTIWORLD=0` 或未授 `COOP_ROLE_WORLD` 的 extra guest 只共享 avatar 形象，不同步世界。
- 协议 126 是 0.6.3.x–0.6.6 互通用版本；新增 RECON 事件对旧版静默忽略；新功能只在双方都新时生效。

---

## 4. 文件地图（关键）
| 文件 | 作用 |
|---|---|
| `runtime/coop.c` | 主帧、include 全部 `.inc`、`publish_local`、动画/spawn 辅助 |
| `runtime/coop_net.c/.h` | 网络线程、包/事件/会话/视图、Steam/UDP、多人路由、wire 结构、测试 API |
| `runtime/coop/gate.inc` | `world_event`、`world_frame`、`acq_send`、`session_flag_*`、`reloadsync_apply`、WORLDPEND、RECON 收发 |
| `runtime/coop/world.inc` | `EvWorld/EvItem`、share/session flags、半径/事件常量（含 56/57） |
| `runtime/coop/recon_journal.inc` / `recon_transfer.inc` | RECON 日志纯数据逻辑 / 按请求者分批发送 |
| `runtime/coop/avatar*.inc` / `astree.inc` / `ragdoll.inc` / … | 化身、puppet、动画、骨骼、头发、Motion 预测 |
| `runtime/coop/multi.inc` | `MULTI_SWAP`/`MultiCtx`/`multi_frame`/`multi_run` |
| `runtime/coop/enemies*.inc` / `enemyrag.inc` / `enemyweapon.inc` / `fauna.inc` / `wildlife.inc` | 敌人同步/布娃娃/武器/动物 |
| `runtime/coop/objects*.inc`（含 `object_motion.inc` WIP）、`switches.inc`、`water.inc`、`runes.inc` | 物理对象、机关、符文 |
| `runtime/coop/drops.inc` / `enemyloot.inc` / `korok.inc` / `critters.inc` | 掉落/拾取/克洛格/小生物 |
| `runtime/coop/story.inc` / `beast.inc` / `memories.inc` / `castle.inc` / `weather.inc` / `sharedinv.inc` / `hostsave.inc` | 过场/进度/天气/共享/存档 |
| `Co-op/` | `build_coop.sh`（读源码 `COOP_VERSION` 生成 manifest）、`build_overlay.py`、`launcher/`、`setup_coop.ps1`、`VERSION`、`CHANGELOG.md` |
| `tests/test_coop_net.c` / `tests/test_recon.c` / `tests/test_coop_sync.inc` | 协议 20 模式测试 / RECON 单测 / 同步纯函数测试 |
| **WIP（未提交，§7）** | `runtime/coop/grant_queue.inc`、`owner_vote.h`（新）；`object_motion.inc`（从 objects.inc 抽出+重写）；`coop_net.c/h`、`enemies.inc`、`objects.inc`、`gate.inc`、`world.inc` 改动 |

---

## 5. 工作规范（每次改动都要走）
1. 先读 `CONTRIBUTING.md`、仓库 `AGENTS.md`、`Co-op/COOP-HOWTO.md`（共享规则/设计）。
2. 不提交/上传任天堂文件、密钥、固件、提取资源、存档、生成代码/反汇编；不覆盖用户游戏文件/设置/存档；部署只覆盖 `Co-op` 目录文件，保留 `play/`、`local/`、`mods/`。
3. 改生成器/补丁源，不改 `generated/`；不要动无关代码；保持相邻函数的缩进/命名/错误处理；`git diff --check`。
4. 协议：不改变既有包布局；新增事件类型（旧版忽略）可保 `COOP_VERSION=126`；需要升版本须双方同步更新并向用户明确说明。
5. 每项改动验证链：**构建 → 单测 → 启动器冒烟（无 FATAL）→ 部署 → 文档**（`VERIFICATION.md` / `FIXES-PROGRESS.md` / `TAKEOVER.md`）。新行为尽量加环境变量开关（A/B 可回退）。不要引入新的无界内存/队列。
6. 构建命令（MSYS2 UCRT64）：
   ```
   MSYSTEM=UCRT64 /c/msys64/usr/bin/bash.exe -lc 'cd /e/肥鱼不乐园/SavageWind-Coop && PY312=/e/Python312/python.exe bash Co-op/build_coop.sh'
   ```
   构建日志放 `/e/肥鱼不乐园/botw-coop-research/build-YYYYMMDDxx.log`；仓库需要 LF（`core.autocrlf=false`），否则 `EXPECTED_GAMELIB_ID=82b4531e3d8307d8` 检查失败。工具链：`E:\msys64\ucrt64`（经 junction 到 `C:\msys64`）、`E:\Python312`、venv `tools/venv/Scripts/python.exe`（lz4/capstone/unicorn）、生成器 venv `build/gen-venv`。
7. 单测：
   ```
   clang -O1 -Iruntime tests/test_recon.c -o build/test_recon.exe && ./build/test_recon.exe
   clang -O1 -Iruntime tests/test_coop_net.c -lws2_32 -liphlpapi -o build/test_coop_net.exe
   for m in "" guest sim events upnp rejoin names multi-dish multi-dish-guest utf8 sync multi-world multi-target multi-handover multi multi-objects multi-guest multi-target-guest multi-objects-guest multi-world-guest; do ./build/test_coop_net.exe "$m" || exit 1; done
   ```
   注意 Windows/DSH 下 glob/引号陷阱：看到 `0 tests` 当失败。
8. 冒烟：用启动器 `E:\Games\The Legend of Zelda Breath of the Wild v0.7.0\Co-op\Savage Wind Co-op.exe` 启动（不要直接跑 `savagewind.exe`，缺启动器注入会 `0xC00000BE`）；等 20–30s 看 `Co-op/play/savagewind.log` 有 `application version 0.7.101`、无 `FATAL`，再结束进程。首次覆盖整包会重建 overlay（几分钟）。
9. 部署：`cp build/coop-dist/Co-op/savagewind.exe "<游戏>\Co-op\savagewind.exe"`（游戏未运行）；整包部署时保留 `play/local/mods`，并留一份 `savagewind.exe.fix-0.6.6-buildNN.bak`。
10. 交付：按用户要求放 `E:\作业\交付\<中文名>\`（**不要桌面**），含 `01-先看这里.txt`、`修复说明.md`、可执行文件/zip、回滚说明，zip 后用 `present` 卡片。不要把中间旧包留在桌面/交付目录里。
11. 文档与日志：进度/结论要带实测数字、被否掉的理由；区分静态推断/单测/冒烟/真实联机；日志关键词排障见 `COOP-UNDERSTANDING.md §8`。

---

## 6. 环境事实（不用重新探测）
- 仓库 `E:\肥鱼不乐园\SavageWind-Coop`；游戏 `E:\Games\The Legend of Zelda Breath of the Wild v0.7.0\Co-op\`；日志 `Co-op/play/savagewind.log`。
- 用户设置：3 人 Steam 联机（player 0 host + player 1/2），`coop_connection=1`、`coop_share_prog=0`、`coop_share_inv=0`、`coop_shared_story=1`、`ONEWORLD` 未开、未用 Linkle（原版 Link）。
- 用户日志历史：曾出现 host 失联后 `state packets received` 停增、`heard 1195+ s ago`、`steam: send to peer #1 failed (result 25)`（已修日志/退避/探针；不要假定这是全部症状原因）。
- 本机工具：MSYS2 UCRT64 `C:\msys64`（E 盘实体）；Python `E:\Python312\python.exe`；git 走 HTTP/1.1（`-c http.version=HTTP/1.1`）避免 TLS 卡住；GitHub 凭据已在 keyring（`gh auth status` 可用）。

---

## 7. 接手起点：`codex/coop-flow` 未提交 WIP（快照 2026-12-16 21:43:41）
> 工作树正被另一 Codex 会话并发编辑；包内 `wip/` 是快照：`coop-flow-wip.patch`（对 HEAD `5b011ee` 的 tracked 改动）+ 新文件 `grant_queue.inc`、`owner_vote.h`、`object_motion.inc` + `WIP-STATE.md` / `git-status-at-snapshot.txt`。**它们不属于 build 16，未经过构建/测试！** 接手先读快照，决定继续、修正后提交到分支，或另开分支。

改动意图（按文件）：
- **`owner_vote.h` + `enemies.inc`**：敌人 owner 防抖投票。`OwnerVote{pid,first,last}`，`owner_confirm()` 要求同一 challenger 连续多个网络样本（≥180ms、且样本间隔≤400ms）才确认换手；挑战期间保持当前 runner；新 API `coop_net_enemy_candidate(pid,hash,player[3],&sample_ns)`（带样本时刻与 `enemy_load_hold` 过滤）替代 `coop_net_enemy_flags_of`+`get_remote`；`coop_net_enemy_runner(pid,hash,since,age,as,cap)` 检查指定 runner 的 pos/AS（修复交接失败检测与中继来源）；房间缩到单个 guest 时不再残留已离开 guest 的 `owner_pid`；交接失败只隔离失败 runner（`fail_pid`），健康第三人可在 `OWNER_HOLD_NS` 后接替（原来 30s 全禁）。`e->vote` 只在多人分支清零。
- **`grant_queue.inc` + `gate.inc`/`world.inc`/`coop_net.c`**：`acq_send` 改为 `coop_net_send_grant(world, items, n)` 一次提交一份“世界 flag+物品”grant；每个目标 link 独立 `pending[GRANT_BACKLOG=512]` 队列（未编号），按 `GRANT_WINDOW = EVENT_QUEUE/4`（32 条）水位才 `grant_drain` 进线队列并分配可靠 id，避免挤占 live events；队列满整份拒收（不部分发送）；`coop_net_send_event(EV_WORLD, …)` 兼容转调；`coop_net_queue_replay` 需要 `!wl[pid].queued` 且 `out_count+1+count≤32`；`take_events` 收到 ack 后 `grant_drain`；host relay 的 `EV_WORLD/EV_ITEM` 走 `relay_enqueue` 保留每个 origin 的 FIFO，且目标 link `relay_room` 不足时不 ACK；`world.inc` 的 `EV_WORLD` 改用 `COOP_EV_WORLD`、`ACQ_ITEMS=COOP_GRANT_MAX(8)`。
- **`coop_net.c` 对象样本**：`coop_net_object_sample(hash,out,age,sample_ns,delay_s)` 返回样本时刻与延迟估计（基于 pings，封顶 0.10s；3 人 guest 经过 host 的 relay 延迟 = 直接 ping + 来源 guest ping）；`coop_net_remote_object` 包装它。`take_remote_objects` 用 host 放在 `flags` 高 4 位的 25ms residence ticks（仅非 host 且 `o.pid!=0` 才信；`relay_object()` 在 host 转发 `build_objects_for` 时打时间戳）把 `at` 回推，避免同一样本因 host 缓存被重复计为“新样本”（120ms 内同 pid/gen/held 判重）；`build_objects_for` 用每目标独立的 `static turns[COOP_MAX_PLAYERS]` 轮转（不再单个 `static turn`，避免第一个 guest 饥饿其他 guest）。
- **`object_motion.inc` + `objects.inc`**：把 OBJANG 的 `obj_angvel_from/obj_rot_lead` 抽到新文件，并新增 `ObjectMotion`（sample/frame/gen/pid/pos/vel/rot/spin/correction/delay）与 `object_follow()`（带包龄+relay 延迟的 lead 外推，速度封顶时长 `1.25/|v|`，最大 0.15s；拖带修正 correction；不要跨丢包无限积分）。objects 的 `Obj` 结构改为 `ObjectMotion motion`，删除旧的 `ro_prev_rot/ro_w/ro_rot_ns/ro_rot_age/ro_rot_have`；`objects_frame` 增加 `local_pid` 供 owner/candidate 使用。**这个文件可能尚未写完/未接入全部调用点，先编译。**

接手建议：先在独立分支上应用快照（`git apply --check` 等），补全/检查 `objects_frame` 调用点，构建 + 全部测试 + 冒烟；把 `owner_vote`/`grant`/`object_sample` 分成独立提交；然后做 §8 的下一批。

---

## 8. 待办与路线图（按价值排序；可与用户确认优先级）
1. **完成并验证 §7 WIP**（owner 投票、grant 队列、对象样本/外推、每目标轮转），补对应纯函数单测（`tests/`），确认 relay/ACK 顺序不变量。
2. **真实联机验证清单**（必须用户 3 人联机）：a) `recon:` 日志：新客机/重连/读档后请求→发送→applied（含加载期 `after loading`、>8 次 dropped）；b) 3 人 15–20 分钟无 `0xC0000409`；c) `multi:` 上下文/`MULTI_SWAP` 无串状态；d) 敌人 owner 换手/布娃娃 `enemyrag`/`EPOSEORIGIN`；e) 对象重聚 `re-claimed after a rejoin`；f) 掉线 `host lost`/`host is back`、Steam result 25 退避；g) 头发（原版 Link 不再 HAIRNECK，>20m 重建）。
3. **状态对账扩展（RECON v2）**：把 switches/water/objects/drops/korok/gone/trees 统一到“状态提供者”接口；周期摘要哈希 + 差异请求（anti-entropy）；避免 `session_world_flags`/journal 容量上限；`reloadsync` actor 未加载重试；`EV_WORLD` 超距/异区 WORLDPEND 已做但可统一。
4. **物理质量**：敌人样本环插值（80–120ms 缓冲+外推）、动作 seq/相位（协议 127 候选）、`EPOSE_MAX/ERAG_IN` 扩容（需评估）；对象偏差触发跟随 + 角速度已有 WIP；考虑固定步长/缓冲。
5. **多玩家补齐**：PvP 多 avatar 数组化；wildlife per-pid；`drops_throw_hit` 多 avatar；2 人 HOLDFOLLOW 死代码清理；npc/roadnpc partner-only 判定；fauna extra guest。
6. **网络韧性**：guest 失联重连 UX（提示/自动重试）；host migration（迁移 RECON journal/objects/时间/天气/settings）；Steam 队列满的完整测试（`tests/test_steam.sh`）；分片（>2 片/重传）评估。
7. **轻量独立状态服务器**（非物理服务器）：room/账号/会话、事件序号+版本、周期 summary/anti-entropy、对象 ownership 租约、存档快照上传/恢复、NAT 穿透/中继、主机迁移（路线见 `COOP-UNDERSTANDING.md §11`）。
8. **文档与交付收尾**：每次更新 `VERIFICATION.md`/`FIXES-PROGRESS.md`/`TAKEOVER.md`；交付放 `E:\作业\交付\<中文名>\`；旧交付/旧日志及时清理，避免混淆（见 §9）。

---

## 9. 清理/归档记录（2026-12-16 21:45）
- 已清理：`E:\肥鱼不乐园\botw-coop-research\deliver-20261216`（61M 旧 0.6.4 交付）、`friend-pkg-066`（420M 旧友包）、`official-0.6.5.zip`、旧构建日志（1–15；保留 `build-20261216s-motion.log` 与 `build-20261216r-recon.log`? 如被删以本包 build log 为准）、GitHub 授权临时文件（`gh-token.tmp` 等）；`E:\作业\交付\SavageWind-0.6.6-Motion`（旧 GPT 交付）与旧 zip；游戏目录旧 `.bak`（build10/11/14；保留 `official-0.6.4` 与 `build15`）。
- 保留：`E:\作业\交付\` 下最新用户包 `旷野之息联机修复版-0.6.6-RECON`（+zip）与 GPT 审查包（+zip）；`E:\作业\交付\旷野之息-桌面整理归档\`（历史桌面归档，可删）；本接手包。
- 仓库：只读改动未触碰 `codex/coop-flow` 的 WIP；文档更新以本包 `TAKEOVER.md` 与 fix 分支最新提交为准（若未合并入仓库，请以包为准或 `git add` 后提交）。

---

## 10. 接手自检（开始干活前请逐条确认）
- [ ] 读完了 §1 的 1–4；知道 §3 的不变量清单。
- [ ] 确认了 git 当前分支/HEAD/远端状态；没有覆盖 `codex/coop-flow` 的 WIP 或未提交数据。
- [ ] 已把 §7 WIP 快照应用到干净分支并跑通构建 + `test_recon` + 20 模式 `test_coop_net` + 启动器冒烟（无 FATAL）。
- [ ] 知道哪些结论已实测、哪些未实测；不把单人冒烟当多人验证。
- [ ] 交付只放 `E:\作业\交付\`，不覆盖用户存档/设置；回滚备份保留。
