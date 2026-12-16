# Savage Wind Co-op 联机架构理解（工作笔记）

> 基于对 `E:/肥鱼不乐园/SavageWind-Coop` 源码（上游 0.6.6 + 本 fork 的修复）的阅读与实测日志整理，供后续维护/审查使用。
> 不改写上游 README/CHANGELOG；这里是“怎么读这套代码”的内部地图。

---

## 1. 一句话概括

Savage Wind 是 BOTW（Switch 1.9.0）的静态重编译 PC 版本（`savagewind.exe` + 运行时生成的 `swgame.dll`），所有游戏逻辑/物理都是重编译后的 guest 代码，宿主 runtime 提供 HLE、图形（Vulkan/nvn）、输入、音频。Savage Wind Co-op **不是独立服务器游戏**：它是插在 runtime 里的同步层（`runtime/coop.c`、`runtime/coop_net.c`、`runtime/coop/*.inc`），每个玩家都在自己的 PC 上跑完整游戏，通过 UDP/Steam 的少量数据包互相驱动/复制对方的世界对象与事件。

---

## 2. 运行形态与线程

- 游戏主线程（每帧）：`rt_coop_game_frame()`（`runtime/coop.c` 714 行起）——顺序是 `publish_local`（把本地玩家状态推给网络层）→ 读档守卫/状态恢复 → 各模块 `*_frame`（avatar、enemies、drops、world_frame、objects、switches、story 等）→ 各模块自己的事件消费/发送。
- 网络线程：`coop_net.c` 自己维护 socket（UDP，默认 47000）或 Steam 传输；收发在锁内更新 `views[]`、事件队列等；游戏线程通过 `coop_net_*` API 读取/发送。**网络线程只排队事件与更新视图，不调用游戏代码**；事件在游戏线程 `coop_net_next_event_from()` 取出后分发给 `gate/inc/...` 的 `*_ev()`。
- 多玩家上下文：`multi.inc` 为每个额外玩家保存一份 avatar 接收路径的静态状态（`MultiCtx`），每帧交换（`multi_run`）——所以任何“文件级/函数内 static”的 per-avatar 状态都必须列进 `MULTI_SWAP`，否则多人时会互相覆盖（我们修的 `hn`/`chemfx` 就是这类）。
- 启动器：`Co-op/Savage Wind Co-op.exe`（`Co-op/launcher/coop_launcher.c`）校验/准备 `Co-op` 目录、必要时运行 `setup_coop.ps1`/`build_overlay.py` 生成 overlay（把额外模型/外观打包进 co-op 自己的 overlay，不改游戏本体），然后以特定环境变量/工作目录启动 `savagewind.exe`。**不要直接运行 `savagewind.exe`**（缺少启动器注入的环境变量会异常退出）。
- overlay 重建时机：首次运行、改了 `Co-op/build_overlay.py`、或 `mods.txt`/mods 目录指纹变化后。0.6.5/0.6.6 升级后第一次启动会重建一次（装 Linkle 时约 5–15 分钟）。

---

## 3. 网络层（`runtime/coop_net.c` / `coop_net.h`）

### 3.1 传输与会话
- 传输：UDP（端口、房间码 = SipHash tag、challenge cookie）或 **Steam NetworkingMessages**（挂 Steam app 480；`coop_steam.c` + helper 进程 `coop_steam_proc.inc`）。Steam 模式下真实的 peer 地址是假的（`COOP_STEAM_FAKE_NET | n`），由 helper 转发给 Steam 对端。可直接 Steam 加入/房间码加入。
- 协议版本：`COOP_VERSION 126`（`coop_net.c:45`）。0.6.3.x～0.6.6 通用；不同版本会拒绝连接。**我们新增了 RECON 事件 56/57 但没改协议号 126**（旧版会静默忽略未知事件）。
- 会话：每端 `local_session`、对端 `peer_session`；`retired[]` 记被替换 session（旧包拒收）；`host_mode` 区分 host/guest；guest 需要 host 的 `your_id/role`（`COOP_ROLE_PARTNER`、`COOP_ROLE_WORLD`）。`resume`（`coop_net_resume_arm`）允许重启后回到同一会话。
- 多玩家（最多 `COOP_MAX_PLAYERS 8`）：host 对每个 guest 独立维护 `conn[g]`、事件队列 `wl[g]`；第一个 guest 是 partner，其余是 extra guest；`SAVAGEWIND_COOP_MULTIWORLD`（默认开）下 extra guest 也共享世界，host 把各 guest 的事件/状态互相中继（事件携带 origin 高字节）。
- 超时：`CONN_LIVE_NS 5s`、`CONN_FORGET_NS 30s`；host 清理久默 guest；我们加了 `LEFTRETURN` 允许同 session 返回、`LOSTLOG`/`GUESTLOST` 让 guest 感知 host 失联（10s 停世界流量、1Hz 探针，保留自动恢复）。

### 3.2 数据包类型（UDP 数据报，大小互不相同以区分）
| 包 | magic | 内容 |
|---|---|---|
| `CoopPacket` (state) | 1464B，最大 | 每 50ms：位置/yaw/速度/anim/anim_upper/weapon、gear/armor、held、aim、area、flags、bombs/shots/horse、your_id/role/players、名字无关 |
| `CoopEnemyPacket` | `SWCE` | 敌方条目（hash/damage/flags/pos/rot/as，最多 16；host 给每个 guest 合并后的版本） |
| `CoopEventPacket` | `SWCV` | 可靠事件包（每条 link 的 out 队列最多 128 条，每包≤8 条，带 id/ack/重发） |
| `CoopObjPacket` | `SWCB` | 物理对象表（`CoopObject`：hash/gen/flags/pid/pos/rot/vel，最多 16） |
| `CoopAsTreePacket` | `SWCA` | 对方玩家的动作树（AS tree，驱动动画） |
| `CoopPosePacket` | `SWCR` | 玩家布娃娃姿态 |
| `CoopEnemyPosePacket` | `SWCD` | 敌人布娃娃/击倒姿态（`CoopEnemyPose` 200B×2，`pad8` 在 0.6.4+ 被我们用作 host 中继 origin） |
| `CoopNamePacket` | `SWCN` | 玩家名字/tint/look/ping/host 选项位（share_opts/respawn/revive/enemy_hp…） |
| `CoopFaunaPacket` | `SWCF` | host 的小动物快照 |
| `CoopChallenge` | `SWCV` | 握手 challenge |
| `CoopVoicePacket` | `SWCS` | 语音 |
| fragment | `SWCK` | 超过 `COOP_MTU_PAYLOAD 1160` 的分片（最多 2 片，无重传，重组成原包） |

- **状态包是不可靠、最新优先**（`views[pid].st`）；**事件是可靠有序**（`EVENTS_PER_PACKET 8`、`EVENT_QUEUE 128`、ack 累积、丢包重发，队列满时 `coop_net_send_event` 返回 false 由调用方重试）。
- `world_event_from(c, type, data, len, origin)` 按 event type 分发到各模块（PING/DISH/FAUNA/REVIVE/SHAREDINV/KOROK/GONE/ENEMY_WEAPON/HOSTSAVE/BULLET/VITALS/WILD_*/EV_STORY 等），其余（EV_WORLD/EV_ITEM/EV_SWITCH 等）进 `world_event()` 大 if 链。
- 事件 type 占用：EV_WORLD=1、EV_ITEM=2、EV_SWITCH=5、EV_SWITCH_HIT=6、EV_STORY=7、EV_OBJ=8；`COOP_EV_*` 9–55（`coop_net.h`）；**我们新增 56 `COOP_EV_WORLD_REPLAY`、57 `COOP_EV_WORLD_REQ`（RECON）**。
- `take_events()` 是 host 中继核心：`ev_pairwise()` 的事件只发 partner（dish/area-fx non-bomb/WILD 等），其余广播给所有 world guest；origin 放在 type 高字节；host 自身也应用该事件（除定向给别人的）。我们修了：目标/广播队列满时不先 ack（`RELAYACK`），避免“ack 了却丢事件”。

---

## 4. 权威模型（谁说了算）

这不是“服务器算一切”，而是**按对象混合权威**：
1. **host**：时间/天气/月相、血月；敌人归属决定与合并（`build_enemies_for`）；host 保存选项（Host saves for everyone）；玩家入房/中继/事件路由；会话挑战；世界事件的广播与 origin 归属。**我们新增：host 作为共享世界状态的权威日志源（RECON）**。
2. **每对象单一 owner**：
   - 敌人：host 选 owner（默认较近的 guest / 攻击者 / 交接规则）；owner 跑真实 AI 并发送 pos/rot/as 与累计伤害（血量=base−双方 damage 之和）；跟随方冻结 AI（`actor+0x518` 的 `ENEMY_SKIP_AI=0x40`）、每帧写物理刚体位姿（`follow_step`/`rot_step`）。交接有 `guest_runs`/`owner_pid`、`SWAPHOLD` 等防抖。
   - 物理对象：无 host 权威，两端都可 `claim`（`gen` 代数 + 1、`OBJ_CALM_NS` 冷静期、`OBJ_CLAIM_M` 抢占阈值）；owner 20Hz 发 `CoopObject`；跟随着 `rb_set_transform`/`rb_set_linvel`（加我们加的 `rb_set_angvel`/旋转前推）。`OBJ_MAX=320`、发现/共享半径 120m（overworld）。
   - 拾取：物品/箱子**不是物理对象同步**，走世界 flag + 事件（见 §5.4）；掉落物（`drops.inc`）有自己的 id（our = `COOP_DROP_ID|tag|counter`）、`COOP_EV_DROP`（位置/朝向/速度/角速度/durability 等）与 `COOP_EV_DROP_GONE`（PICKED/VANISHED），配 `drop_race`/`drop_picked` 防止双拿。
   - 攻击命中：受害者权威（攻击者在本地触发命中后，通过 `COOP_EV_AREAFX` / `COOP_EV_*` 告知受害者，受害者验证后掉血）。
3. **双方独立计算的**：各自本地的随机小动物（fauna/wildlife 默认）、各自的草（`grass.inc` 只同步被对方砍过的事件）、各自世界里的布娃娃初掷等（尽量用姿态包收敛）。
4. **世界 bool flags（GDT）**：只有在共享关系内才同步；两边都可置 1；接收方按距离/区域决定是否接受（默认 `SHARE_RADIUS 40m`，箱子/克洛格 120m，神庙/神兽/城堡等整区，`Shared progression` 时任务/传送点全图）。接收者有 `gdt_get_bool==1` 时不重复给物品（幂等）。
5. **Host saves for everyone**（`hostsave.inc`）：host 自动/手动保存时，guest 也执行对应的保存调用（写盘各自本地），并有 `SaveProhibition` 让 guest 不能自己存（取决于 host 设置）。我们没改机制，只确保日志与事件路径兼容。

---

## 5. 同步子系统地图（按 `runtime/coop.c` include 顺序）

> 每个 `.inc` 由 `runtime/coop.c` 按顺序 include（620–711 行），块内 static 共享同一翻译单元；改文件前先看 `coop.c` include 顺序（例如 `avatar.inc` 在末尾 include `astree.inc`/`avatarsnd.inc`；`multi.inc` 最后（除 commands）依赖前面所有 static）。

### 5.1 玩家化身（`avatar.inc`、`looks.inc`、`lookapply.inc`、`ragdoll.inc`、`aim.inc`、`grip.inc`、`astree.inc`、`avatarsnd.inc`、`avatarfx.inc`、`faces.inc`、`outline.inc`、`cyclefx.inc`、`horse.inc`、`voices.inc`）
- 远端 avatar 用 `Dm_CoopLinkE`（无特效/音效）或 `Dm_CoopLinkF/S`（overlay 有对方特效/音效集）；带 look 时用 `Dm_CoopLinkS_M`/`Dm_CoopLnkSA`（overlay 为每个外观生成的副本）。`CoopState` 里的 anim/anim_upper/gear/armor/held/aim 驱动动画树（`astree`）和 puppet（装备/防具/头发/滑翔伞/炸弹…）。
- 多玩家：`multi.inc` 的 `MultiCtx` 交换；**所有 per-avatar static 必须在 `MULTI_SWAP` 里**（我们补了 `hn`、`chemfx` 等 8 项，并保留 HLE 句柄避免泄漏）。
- 头发：`Dm_CoopA_Armor_Default_Head` 头 puppet（自带 Havok 发丝）；`HAIRNECK`（`ragdoll.inc`，bone modifier 对齐躯干→头骨链，写 `node+0x68`）原本用于长发 look（Zelda 等），**我们改为只对 `look>0`**，原版 Link 跳过 HAIRNECK/HEADFIX、直接复制身体矩阵；瞬移 >20m 时丢头 puppet 重建（`HAIRJUMP`）。`HEADFIX`、`HAIRBIND` 为其它可选路径（env 控制）。
- 位置/朝向：`avatar_frame` 每帧从状态平滑（`k = clamp(dt*12)`，>20m 直接跳），写 actor 矩阵；`evcalm_hide` 在共享过场时把 avatar 停到地下 -60m。

### 5.2 敌人（`enemies.inc`、`enemies_frame.inc`、`enemyrag.inc`、`enemyweapon.inc`、`fauna.inc`、`wildlife.inc`、`npc.inc`、`roadnpc.inc`、`lynel.inc`）
- 表 `enemies[]`（最多 256）、`ENEMY_RADIUS 120m`（host 扫表半径）、16 槽/包；`CoopEnemyDamage{hash, damage, flags, pos[3], rot[4], as[32]}`；跟随端 `enemy_follow`（`rot_step`+`follow_step`；`ENEMY_FOLLOW_MAX_AGE` 3s；`ease` 倒地缓动；`yiga_snap`）。
- 动作同步：只同步 slot-0 AS 名（`CoopEnemyDamage.as`）+ 部分上层 AS（Body_），无相位/seq；这是已知限制。
- 死亡/击倒：`COOP_EV_DOWN` 类（DOWNCOPY）、`enemyrag.inc`（`CoopEnemyPose` 22 骨骼姿态）在击杀/击倒时把布娃娃传过去；阈值 0.5s/0.30s（我们放宽）；`EPOSEORIGIN` 让 host 把 guest 的 pose 转发给其他 guest（`pad8`=origin）。`DEATHTHROW` 等内部选项保持。
- `enemyweapon`：敌人手持武器同步（事件）；`fauna`：host 的小动物快照（`CoopFaunaPacket`，0.6.4 已有 host 给 extra guest 的分支 `extra[i].fauna`）；`wildlife`（虫子等）与 `npc/roadnpc` 的部分判定仍是 partner-only 或单玩家逻辑（backlog）。

### 5.3 物理对象与机关（`objects.inc`、`switches.inc`、`water.inc`、`runes.inc`、`rails.inc`、`doors.inc`、`fire.inc`、`grassfire.inc`、`trees.inc`、`beast.inc`、`castle.inc`、`corpse.inc`? 等）
- `objects.inc`：白名单对象（`Obj_*`/`DgnObj_*`/球/桶/罐/宝箱等）；`obj_n` 表（`OBJ_MAX 320`）、`owner`（0/1/2 + `opid` 多玩家）、`gen` 代数；owner 每 20Hz 发 `CoopObject`（pos/rot/vel）+ flags（OWNED/CARRIED/STASIS）；跟随：`rb_set_transform`+`rb_set_linvel`+`rb_set_angvel`；`OBJ_CALM_NS=1.5s`、`OBJ_SETTLE_NS=3s`；我们加 `REJOINRECON`（重聚后 host 重新认领 owner==0 的已稳定对象 8s）、`OBJANG`（朝向估角速度+前推）、`o->put` 帧 dt 修正、发现/共享半径一致 120m。
- `switches.inc`：压板（`rb_set_linvel` 下压模拟）、hit 开关（`EV_SWITCH_HIT`，`sw_hits_in` 32 槽）、`SWJOIN`（任意区域重聚由 host 回放所有 hit 开关 on/off，pinwheel 例外）。
- `water.inc`：shrine 的轮子/水位/限时/延时开关（`COOP_EV_WATERPUZ`，owner/claim 逻辑，`WPREJOIN` 重聚 host 重新认领）；需要双方同区（`together` 支持 `MULTIWORLD` 多玩家 via `obj_near_players`）。
- `runes.inc`：Cryonis 冰柱（`RUNE` 事件 CREATE/GONE）、时停（Stasis）对象/敌人、magnesis 等；`together` 我们改为任意同区世界玩家。
- `doors.inc`：仅同步门开/关的 AS 动画，不改碰撞/AI（设计限制）。
- `fire/grassfire/trees`：火、蓝火、树倒（`EV_TREE/TREE_LIVE/TRUNK/FRUIT/TREE_HIT`）、`gone.inc`（ONEWORLD 下放置敌人/可破坏物的 flag）。

### 5.4 世界 flag、物品与拾取（`world.inc`、`gate.inc`、`korok.inc`、`critters.inc`、`enemyloot.inc`、`drops.inc`、`sharedinv.inc`、`korok.inc`）
- **世界 flag**：`world.inc` 定义 `EvWorld{pos[3],hashid,flag[96],area}` 和 `EvItem{count,name[64]}`；`EV_WORLD` 后跟若干 `EV_ITEM`。`world_flags()` 监测 GDT bool 变化并生成 `acq`，`acq_send()` 发送；接收 `world_event()` 按距离/区域/共享设置决定是否应用；应用后 `gdt_set_bool` + lock chest/删除 actor + 记 `applied[]` 防回声；`session_world_flags`（2048）用于 reloadsync 恢复；`WORLDPEND`（512）缓存超距/异区/加载中的事件，回到区域/距离后重放；**RECON（我们新增）**：host 侧会话日志 + guest 重连/加入拉取快照强制补齐。
- **距离/区域规则**：`share_radius()` 默认 40m（`SAVAGEWIND_COOP_SHARE_RADIUS`），`world.inc` 内 `GLOBAL`（神庙/神兽/城堡等整区）、宝箱/克洛格 120m；`shared_prog_on()`（Host 选项 `coop_share_prog`，`CoopNamePacket.share_opts`）放宽任务/传送点/进度；`global_prog` 变量控制。
- **Drops（`drops.inc`）**：丢弃/投掷的物品 actor 被跟踪；每个 drop 有 id（`COOP_DROP_ID|tag|counter`）、`COOP_EV_DROP`（pos/rot/vel/angvel/life/flags）、`COOP_EV_DROP_GONE`（PICKED/VANISHED）、`drop_race`、`drop_picked`、`DROPSHOLD`（短暂离开世界不清表）、`DROPRESHARE`（新/回归玩家重发 resting drop）、`drops_throw_hit`（投掷武器击中任意玩家 avatar，多玩家用 `rav[]`）。树掉落（TREEDROP）另有 TREE flag/live 机制。默认“各自掉落一份”的模型见 `enemyloot.inc` 注释（默认各自 roll；`SAVAGEWIND_COOP_ONEWORLD=1` 才一份世界，实验性、2 人）。
- **Koroks**：`korok.inc`（`HiddenKorok` flag 同步 + 克洛格实体显示/标记）；`EV_KOROK`/`COOP_EV_ITEM` 种子；`korok_share_hold`/`kor_sent`。部分场景仍在 partner 距离下工作。
- **Critters**：虫子/鱼等（`critters.inc`）部分事件同步。
- **Shared inventory / Shared progression**（`sharedinv.inc`）：可选开关（默认关），通过 `COOP_EV_SHAREDINV` 与 `CoopNamePacket.share_opts` 做物品增量/下限对账、心/耐力/神庙/塔/任务/克洛格种子/卢比等；`shared_exclusive` 概念；我们改了圣祠 twin 规则/任务等个别 partner-only 判定为任意同区世界玩家。
- **Hostsaves**（`hostsave.inc`）：Host 保存时 guest 跟随保存/读档；`COOP_EV_HOSTSAVE`；`SaveProhibition`。
- **Memories/Story/Castle/Beast**：`story.inc`（`EV_STORY`、`COOP_EV_STORYREQ`、`EV_STORY_ACK`、`story_hold` 等待、`story_mine` 延迟启动等）；我们加 `STORYMULTI`（多玩家 ACK/等待）。`beast.inc` 神兽进度（`EV_WORLD` + catch-up）；`memories.inc` 过场记忆；`castle.inc` 海拉鲁城堡进度。

### 5.5 其它模块
- `mapmark.inc`/`mapicon.inc`：地图图钉/标记（共享 map markers 可选）、玩家星标与箭头；`ping.inc`（X 标点共享）；`weather.inc`（host 天气/血月）；`time`（host 时钟）；`weather/time` 用状态包/事件同步。
- `pvp.inc`：玩家间伤害、炸弹、近战/风（多 avatar 仍只覆盖 partner 的数组，backlog）。
- `beams.inc`/`shots.inc`/`arrows.inc`：守护者激光、远程攻击、箭矢飞行（`EV_ARROW_FLY`）；我们未大改，只沿用。
- `split screen`：`coop_split.cpp`、`split*.inc`、`splithud`/`splitaudio`；host 的 split 模式用房间内 peer。
- `voice`：`coop_voice.c`（语音聊天/音量/静音/AGC，逐包 `CoopVoicePacket`，与事件无关）。
- `steam`：`coop_steam.c`/`coop_steam_proc.inc`（Steam 传输 helper；`SEND25` 我们加退避）；（`#29` Steam transport）。
- `upnp`：`coop_upnp*.c`（NAT 端口映射）。
- `commands.inc`：`coop` 开发命令/重置。

---

## 6. 多玩家（3+）机制要点

- 玩家 id：host=0，guest=1..7；`partner_pid`（host 的第一个 guest/当前 partner）、`my_id`、`players_mask`。
- host 为每个 guest 独立维护：视图、事件队列、对象视图、敌人包（合并）、名字；extra guest 在 `SAVAGEWIND_COOP_MULTIWORLD=1` 且 host 授 `COOP_ROLE_WORLD` 时视为 world 玩家（`link_world(g)` 真）；否则只共享 avatar 形象（phase 1）。
- `coop_net_send_event()`：guest 只发 host（host 应用并转发给其他 world guest）；host 直接广播给所有 world guest；`ev_pairwise` 的事件只发给 partner。
- **我们修复的多玩家问题**：`MULTI_SWAP` 漏 `hn`（HLE 泄漏每帧 5 节点 → 15–20 分钟 0xC0000409）、漏 `chemfx`/magne_snd_pup 等；`drops` 发送条件原只看 partner；`switches/runes/beast/sharedinv/story` 的 partner-only 判定；`enemyrag` 的任意世界玩家距离与 host 中继（`EPOSEORIGIN`）；`avatar` 倒地 pid 用 `multi_in_pid()`；`STORYMULTI` 多玩家过场等待；小动物快照 extra guest 支持（0.6.4 已有）。

---

## 7. 代码地图（关键文件）

| 文件 | 作用 |
|---|---|
| `runtime/coop.c` | 主帧 `rt_coop_game_frame()`、注册 hook、spawn/动画辅助；include 全部 `coop/*.inc`；`publish_local` 等 |
| `runtime/coop_net.c/.h` | 网络线程、包格式/校验、可靠事件、views、会话/角色、Steam/UDP 传输、多人路由、对象/敌人/姿态/名字/fauna 的 wire 结构（`coop_net.h` 定义） |
| `runtime/coop/gate.inc` | 入口/世界事件/世界 flag（EV_WORLD/EV_ITEM 处理、`world_frame`、`session_flag_*`、`reloadsync_apply`、`world_pend`、RECON 发送/接收/强制应用、`sk_frame` 等） |
| `runtime/coop/world.inc` | 世界 flag 基础设施：`EvWorld/EvItem`、`named[]`、share/session flags 定义、`share_radius`、`EV_WORLD/EV_ITEM` 常量、新事件 56/57 |
| `runtime/coop/recon_journal.inc` | （我们新增）RECON host 会话日志纯数据逻辑（`ReconEntry`/`recon_upsert`/`recon_note_*`） |
| `runtime/coop/avatar.inc` | 远端 avatar 创建/动画/外观/骨骼 puppet；包含 `HAIRNECK` 调用点（`armor_frame`）、`avatar_frame`（平滑、HAIRJUMP）、`avatar_inputs_reset`、结尾 include `astree.inc`/`avatarsnd.inc` 等 |
| `runtime/coop/multi.inc` | 多玩家上下文 `MULTI_SWAP/MultiCtx/multi_frame/multi_run/rav_update` |
| `runtime/coop/enemies*.inc`, `enemyrag.inc` | 敌人表/归属/跟随/布娃娃/武器 |
| `runtime/coop/objects.inc`, `switches.inc`, `water.inc`, `runes.inc` | 物理对象、开关、水机关、符文 |
| `runtime/coop/drops.inc`, `enemyloot.inc`, `korok.inc`, `critters.inc` | 掉落物/敌人掉落/克洛格/小生物 |
| `runtime/coop/story.inc`, `beast.inc`, `memories.inc`, `castle.inc`, `weather.inc`, `sharedinv.inc`, `hostsave.inc` | 过场/神兽/回忆/城堡/天气/共享进度/保存 |
| `runtime/coop/ragdoll.inc`, `aim.inc`, `grip.inc`, `cyclefx.inc`, `horse.inc`, `looks.inc`, `lookapply.inc`, `faces.inc`, `outline.inc`, `avatarsnd.inc`, `avatarfx.inc`, `astree.inc` | avatar 的骨骼/动画/音效/外观 |
| `Co-op/` | 构建脚本（`build_coop.sh`、`build_overlay.py`）、启动器（`launcher/`）、`setup_coop.ps1`、`launcher_common.ps1`、VERSION、CHANGELOG |
| `tests/test_coop_net.c` | 协议单测（guest/sim/events/upnp 等模式）；我们新增 `tests/test_recon.c` |

---

## 8. 日志关键词速查（联机排障）

- `[coop] status: we are player N (guest|host), ... ping ..., heard X s ago ... state packets sent/received ... relay drops` —— 连接状态；`heard 1300 s ago` 表示失联。
- `[coop] status: N players connected (mask 0x.., me N)` / `multi: up to 7 extra avatars`。
- `[coop] steam: send to peer #n failed (result 25)` = Steam 发送队列满（`SEND25` 退避后减少）；`host lost`/`host is back` = GUESTLOST。
- `[coop] share from the other player: <flag> - ...`：接受/拒绝/not here。
- `[coop] enemyrag: ... no pose came / the partner's killing hit / our copy takes the runner's ragdoll pose`；`[coop] enemy ... own AI again (dead)`。
- `[coop] objects: ... moved here: taken over / is the other player's now / RIVERFLOAT / re-claimed after a rejoin`。
- `[coop] drops: ... picked up / vanished / joined or came back / our ... told them`。
- `[coop] water: ... re-claimed after a rejoin / moved here: ours`；`[coop] switch ... host shared hit switch state`。
- `[coop] story: waiting for the other player(s) ... / stopped waiting ...`。
- `[coop] reload: ... / reloadsync: restored N ...`；`[coop] share from ... kept until we are there`。
- **`[coop] recon: ...`**（我们新增）：`asked the host for the session's shared world state`、`player N asked for the shared state: sending M journal entries`、`snapshot sent (M journal entries)`、`applied <flag>`、`applied <flag> after loading`、`not applied here after 8 tries: dropped`。
- `[coop] hairneck: ... 5 of 5 trunk-to-head bones placed`；`hairneck_unlink` / `headfix` 日志；`[coop] avatar: cleared animation targets`。
- `[coop] lookup`/`[coop] look:` (puppet/外观资源)；`[coop] host save: ...`；`[coop] pvp:`；`[coop] bullet:`（子弹时间）；`[coop] mapmark:`；`[coop] grass:`。
- `exit.log`：`game exited, code ...`（`0xC0000409` = 旧 3 人 HLE 泄漏闪退，出现在 0.6.4 之前/未修复构建）。
- 日志路径：`Co-op/play/savagewind.log`（当前）、`savagewind.prev.log`（上次）、`Co-op/local/updater.log`、`Co-op/local/overlay-setup.log`。

---

## 9. 设计边界与刻意取舍（读代码时不要误当 bug）

- 每个玩家从自己的游戏拿各自的一份敌人/破坏物掉落（除非 `SAVAGEWIND_COOP_ONEWORLD=1`，实验性、2 人、需全员同开）；箱子等由 `EV_WORLD + EV_ITEM` 共享（物品同样两边都给，仅当 flag 未置时）。
- 默认共享距离半径 40m（箱子/克洛格 120m，神庙/神兽等整区）；远处宝箱默认保持关闭（除非 ONEWORLD/`CHESTFAR` 等）。
- 随机小动物/昆虫、草、部分环境效果是各自世界的；树被砍倒不跨存档持久（树没有游戏 flag）；门只同步动画不改碰撞；玩家远距离（不同区域）不显示 avatar。
- `Multi` 的额外 guest 在 `MULTIWORLD=0` 或 host 未授 `COOP_ROLE_WORLD` 时只共享 avatar 形象，不同步世界。
- 没有确定性锁步/回滚（BOTW 重编译版多人：Havok/浮点/帧率不定，不现实）；物理/敌人是单 owner 模拟+他人跟随插值。
- 协议号 126 是 0.6.3.x–0.6.6 的互通用版本；新增 RECON 事件不升版本，旧版静默忽略（因此新旧混用能连，但新功能只在双方都新时生效）。

---

## 10. 我们新增/修改的机制（相对上游 0.6.6，详见 `VERIFICATION.md`/`FIXES-PROGRESS.md`）

- 修复类：`MULTI_SWAP` 完整性/`HLEKEEP`；`HAIRNECK` 限 look>0 + `HAIRJUMP`；`RELOADSYNC` 延时到 `local_in_world`；`WORLDPEND`（512、force 条目、已置跳过、`world_pend_drop` 索引维护、重放日志抑制）；`REJOINRECON`（objects 重聚重新认领）；`SWJOIN`（hit 开关回放）；`WPREJOIN`（water 轮/限时开关重认领）；`STORYMULTI`（多玩家过场 ACK/等待）；`FPSFAIR`（enemy_frame_dt/o->put dt）；`ROTSMOOTH`（朝向 nlerp）；`EXTRAP`（敌人位置估速前推）；`OBJANG`（对象角速度+朝向前推）；`EPOSEORIGIN`（3 人布娃娃中继）；`DROPSHOLD`/`DROPRESHARE`/`drops_throw_hit` 多 avatar；`drops any-peer`；`switches/runes/beast/sharedinv/story` 多玩家判定；`GUESTLOST`；`RELAYACK`；`LEFTRETURN`；`SEND25`（Steam 退避，按 peer）；`LOSTLOG`；`SESSION_FLAGS_MAX 2048`；`OBJ_MAX 320`；`build_coop.sh` 补 4 个 ps1/py 文件。
- 新架构：`RECON`（`COOP_EV_WORLD_REPLAY 56` + `COOP_EV_WORLD_REQ 57`、`recon_journal.inc`、`tests/test_recon.c`、`SAVAGEWIND_COOP_RECON=0`）。

对应的新环境变量开关：
`SAVAGEWIND_COOP_HAIRNECK_LINK`、`SAVAGEWIND_COOP_HAIRJUMP_RESET`、`SAVAGEWIND_COOP_EXTRAP`、`SAVAGEWIND_COOP_OBJANG`、`SAVAGEWIND_COOP_RECON`、`SAVAGEWIND_COOP_RELOADSYNC`、`SAVAGEWIND_COOP_RELOADGUARD`、`SAVAGEWIND_COOP_SHARE_RADIUS`、`SAVAGEWIND_COOP_ONEWORLD` 等（旧有）。

---

## 11. 进一步架构演进（尚未实现，路线）

1. **轻量独立状态服务器**（非物理服务器）：room/账号/会话、事件日志序号+版本、周期 summary/anti-entropy、对象 ownership 租约仲裁、存档快照上传/恢复、NAT 穿透/中继、主机迁移（把当前 host 日志/状态快照转给新 host）。可继续复用当前网络层传输（UDP/Steam）并让服务器成为新的事件/权威源；需要新的“服务器模式”协议与房间 UI。
2. **主机迁移**：把 host 的 RECON journal、objects 表、时间/天气、host 设置、session 状态序列化交给新 host；guest 重新向新 host 请求快照。
3. **更强一致性**：`RECON` 扩展到 objects/switch/water/drops 等（或统一为“状态提供者”接口）；定期摘要 + 差异请求；对物品/进度加入版本号以支持撤销（目前 flag 只 0→1）。
4. **物理层**：对象速度/角速度外推/插值已有部分（OBJANG）；可加固定步长/缓冲插值；不做全局确定性锁步。
5. **存档**：服务器保存 BOTW 存档文件快照（需游戏内保存动作触发，不能凭空生成）；host migration 时校验/同步。

---

*本笔记随代码改动更新；如与 `VERIFICATION.md`/`FIXES-PROGRESS.md` 冲突，以那两份（带日期/构建号）为准。*
