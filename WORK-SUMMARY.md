# SavageWind-Coop 修复工作摘要

## 2026-12-23 11:30 · 合入上游 v0.7.2 + AUDIT-V072（最新）
- 上游 `a9ba56f..550c359`（v0.7.2，0.7.2 / protocol 129，3 提交）：#126 卡死存档（GDTQ 延后写 + SAVEREC 25s 自动恢复）、PR #169 神龛对象（HOSTAUTH、移动插座球 SOCKSEAT、跷跷板 SEESAWLOCAL、燃烧覆盖物）、JUMPWAKE 旧模型残留、Mac 分屏。fork 冲突取舍与学习经验见 docs/contact-decisions.md §100。
- 官方学习：read-your-writes 队列；恢复只在引擎状态+空闲 worker+无进度连续 25s；默认所有权与主动交互分层、远距传送/复活不抢；移动插座球交本地物理；模型更新调游戏自身函数；自由关节物理不每帧强写。
- AUDIT-V072：修复 GDTQ 队列跨 reboot 悬挂（`gdtq_reset()` 在 `coop_reset` 调用，防旧局排队 flag 写进新开局）；核对 JUMPWAKE/AVPUPDROP、socks 清零、HOSTAUTH 与 MAGPROX/BOTHNEAR、RIVERFLOAT 由 `mag_there` 替代旧名单、事件号无重复。
- 验证：build exit 0；exe `97f6ffc6d8e52b8311c29c1e785331cb1d5f856d656b0eb65244101bdc3706d6`；18 模式 NET_ALL_OK=1、crate 0、13 独立测试 EXIT=0；未实机。

## 2026-12-23 00:00 · 合入上游 v0.7.1（协议 129，§97，仅离线验证）
- 合入 `1306fb2..a9ba56f`（v0.7.1，6 commits，35 文件 +1054/-92，无冲突自动+6文件冲突解决）：城堡战/Ganon、地图与分屏小地图箭头（0.7.2 `STAMPS_ICONS=3000`，旧上限 1024 导致星星回退的官方修复）、Magnesis 立即接管（`+0x318` component / `+0x320` body，MAGKEEP）、BOSSHOLD（城堡 Boss/Ganon/神兽不再换手冻结）、FACEAXES 三轴、BEASTWP、PR #161/#162/#163/#164/#165；版本 0.7.1 / protocol 129（不兼容 0.7.0，全员需 0.7.1，要求 Savage Wind 0.7.2-beta.1）。
- fork 保留：per-origin reward_route、RECON、STORYGUARD、NPCMULTI、NETSAVE2、HELD2、OBJBODYRELINK、PLAYERROD、HLE_REBOOT、LYNELDORMANT2、MAGPROX-REVERT、HELDDIAG/MAPARROW-DIAG/BOSSLOG/MINIFLOORLOG；事件号 `WORLD_REPLAY=64`、`WORLD_REQ=65`（官方 BEAST_WP=56 占用原 56/57）；`OVERLAY_VERSION='2026-12-22-carryballs'`。
- 验证：构建 exit 0；18 模式 `NET_ALL_OK=1`；crate 0；13 独立测试全 EXIT=0；exe `537365e49910a51cdfd132313cdffb88eae3ead50a087ab2062e45d67a23e804`；**未实机、按要求暂不安装**（用户正在玩；重启并全员同 0.7.1 后生效）。

## 2026-12-22 23:13 · 复盘教训 MAGPROX 回归（§96）
- 主观臆断删除原有近身认领例外（MAGPROX）导致磁力接管回归；反汇编证明 mag_holding 永不匹配后回退。教训：未证实不改行为、先证明根因再修、用户说“以前正常最近改坏”先查 git 近期改动、收紧类改动必须保留兜底并配回归断言；详见 §96。

## 2026-12-22 23:02 · 依盖队 boss 取证 + BOSSLOG（最新）
- Kohga=Enemy_Assassin_Senior 2126854204：日志显示休眠态重新挂载（life 1/300）、所有权 host/guest 数次翻转、用户命中 54189 前无 hit here；同日志 SESSIONKILLS 重放 8392 条、帧率一度 9.7fps。加只读 BOSSLOG/bosspos 诊断（位置+AS+NO body），未改行为。exe `d4ab457a1f6dfbc6b85696a03744f6f6eb7d1fb5a424de620fd9fc9dab6b422e`；18 模式+crate+13 独立测试 PASS。

## 2026-12-22 22:21 · MAGPROX-REVERT（最新）
- 用户反馈磁力同步是近期改动后才坏的：定位到 9abcca4 的 MAGPROX 删除了近身更近者认领例外，而 mag_holding 因 mgr+0x318 是组件 this 永不匹配 → 移动中远端物体无法被磁力接管。恢复例外与 BOTHNEAR 余量，更新 contact 断言。exe `d49e431fe1a9afddc0e83afc809f44d9274e336b3b306a5f5b68a8c78e97648d`；18 模式+crate+13 独立测试 PASS；已安装，未实机。

## 2026-12-22 21:55 · LYNELDORMANT2 + MAPARROW-DIAG（最新）
- 人马反复复活死亡：DEADSAVE 把 host 已死休眠 actor（仍带 COOP_ENEMY_LOADED）当活体，反复清掉伙伴击杀 flag；现在 `peer_loaded` 增加 `!sk_dead(hash)`。
- 玩家地图箭头变星星：0.7.2 stamp 250 个对象后 mapmark overlay 箭头路径检查失败回退星形；加 MAPARROW-DIAG 只读日志（每 10s 一行）定位具体失败条件。exe `97932ae88c883b1ef220643e59dd7747e24c5c0cf7ccf3451c669504c6a51b00`；18 模式+crate+13 独立测试 PASS；已安装，需完整重启生效。

## 2026-12-22 03:22 · AUDIT-070 修复（最新）
- 高：恢复 gate.inc 丢失的 korok_note_shared()（#156/ KOROKOWN）；中：busy 新鲜度改按 runner 链接（coop_net_enemy_pos_of）；低：coop_reset 清 rguard；构建：Makefile coop_net 依赖补全、便携 Python 加 zstandard、CI 加 contact/flow/sync。exe `2776919113d0d5185cc4162da31011f2ba2142dabc4648c53da1dc169f51602a`；18 模式+crate+13 独立测试 PASS；未实机。

## 2026-12-22 03:02 · HELDDIAG（最新）
- 手持材料浮空只读审查：伙伴端 `Dm_CoopW_Item` puppet 可能因 `pup_drop` 条件不满足只 forget 不 despawn 冻结在原地；本地动画/objects 未见写路径。已加 LOOK_LOG 诊断日志（held item puppet dropped … alive/in world/area），未改行为；exe `e39811030becb985fbc7dac28b50f72e341caa0cd9ca449279fd1e13e5a9fd9e`，18 模式+crate+13 独立测试 PASS。

## 2026-12-22 02:51 · ROOMACQ（最新）
- 修复 progress_room_reset 未清 acq 与基线（audit-sync2 #4）：换会话/换房后旧房间 pending acq 可能被补满并发入新房间；现已清零并在下一帧重建基线。新增 test_a11 PASS；18 模式+crate+13 独立测试 PASS；exe `c501704cb9650c1c367e2cabead1133c04b95f148a4f8379a7bd87bfc8a1f94e`；未实机。

## 2026-12-22 02:46 · SMALLKEY2 + 游戏升级到 0.7.2-beta.1（最新）
- 修复 host 在部分链路 grant backlog 满时 SmallKey 全局不发（audit-sync2 #2）：host 仍广播 key，guest 失败仍由 ACQRETRY 成功后补发；新增 test_a10 PASS；18 模式+crate+13 独立测试 PASS；exe `611e1987a1066af597311b77be4b7171597e6549cd55b716b1253d2a0487f43a`。
- 游戏升级完成：sw-manifest 0.7.2-beta.1、SW Update.log 02:23 installed、extracted/swgame.dll 02:35 重建、swgame.dll.id=2d9ceb7fd82e381e；Co-op 未在运行（仅根目录 0.7.2 游戏 PID 34500），下一步安装 Co-op 0.7.0 到 Co-op 目录。

## 2026-12-22 02:18 · WORLDPEND_ORIGIN（最新）
- 修复 world_pend 去重不含 origin 导致 3–4 人同 flag 时后一 sender 覆盖前一 sender 条目、其物品丢失（§88）；新增 a9 回归 PASS；18 模式+crate+13 独立测试 PASS；exe `bb590f7dc45a4ae6de33ec2795286ec86c96c37e2f5b61c9df251249f1c2ce00`；未实机、未安装（游戏仍 0.7.1）。

## 2026-12-22 02:13 · 传送加载 0x8 取证 + MAGDIAG2（最新）
- 23:39 地图传送加载崩溃（guest 0x7000f765cc+0x1bc 读 0x8，CameraEventMovePos）：栈全在游戏事件/场景加载，加载窗口 co-op 只有 AVPUPDROP 删 puppet（同构建同路径成功 2 次）→ 疑游戏 0.7.1 自身间歇 bug；待升 0.7.2-beta.1 后复测与开关对照，本轮未改代码。
- 磁力：LEAD-26 反汇编证实 mgr+0x318 为磁力组件 this（[this+8]=actor，+0x190=physics instance），所以旧 MAGHOLD2 永不匹配；本轮只加只读 `MAGDIAG2` 日志打印 component/owner actor/physics instance，待实机确认后加 owner==o->actor 匹配。exe `551db888c85e65c18a1d2a44c005c4feddbd871c5bbb70ce221da2e7959ced73`；18 模式+crate+13 独立测试 PASS。

## 2026-12-22 01:51 · 合入上游 v0.7.0 + HLE_REBOOT（最新）
- 上游 v0.7.0（`1306fb2`，v0.7.2-beta.1 基座，#152 ENEMYEVENT/#154 可破坏物与滚石/#155 RELOADGUARD/#156 Korok）：8 文件 17 处冲突已解，保留 fork 本地修复；13 个独立测试全 PASS（含新增 enemy_event/korok_dedup/objects/reload，fork 适配只加桩不改断言）。
- HLE_REBOOT：定位并修复伙伴 avatar 护甲 puppet 反复 `FATAL no function at … lr=7001096d10`（"fres"/"Root"）：菜单退出 co-op→reboot 后 hle_alloc 堆复用，但 `hair_tex_mem/ears.mem/wbind.mem/dye_*` 等静态 HLE 缓存未在 coop_reset 清零，旧指针写入覆盖新 bmod 节点 vptr；现已清零全部跨 boot 静态 HLE 缓存。未实机。
- exe `93282e5af1df289b096abd0335b2d1333bb4c8e4a62668aa8cce5770f691e5bf`（0.7.0/protocol 128）；build exit 0、18 网络模式+crate PASS。
- 本机游戏仍是 **0.7.1-beta.1**（updater.log 00:19 用户推迟更新 Co-op 0.7.0）；游戏 0.7.2-beta.1 未落盘；Linkle 模组 308 文件全部 12-10、无新版；overlay 22:54 重建是 OVERLAY_VERSION 变化。0.7.0 需 0.7.2-beta.1（gamelib 2d9ceb7f…），未装到 0.7.1 目录。

## 2026-12-21 23:21 · 未解决难题统计（最新）
- 当前 exe `303f2655dbffffff3e0e0d689aa6b738332decc427a5d349e247bf482d30671e`（0.6.9.6/128）。
- 归档到 OPEN-LEADS：LEAD-26 磁力持有从未匹配（6 次抓取全“not in shared table”，0 次 held by our Magnesis）；LEAD-27 力之试炼 Guardian Mini 坐电梯上来时物理同步卡住抽搐/卡地底（猜测补丁已回退，只留 minipos 只读诊断；需双端日志再修）；LEAD-28 神龛石球反复 claim 1（OBJBODYRELINK 待实机确认）；LEAD-24 手持材料残留未解；LEAD-23 火球 PLAYERROD 已实现未实机。详见 docs/contact-decisions.md §85 与 HANDOVER 顶部。

## 2026-12-21 21:41 · 神龛石球对象反复 claim 1/抖动（OBJBODYRELINK，最新）
- 用户 21:36：球的物理同步又出现严重问题。日志（旧进程 PID 3956，Dungeon031）：StoneBall `984826922` 重复 `is the other player's now (claim 1, player 2)` 70+ 次，多个 StoneBall/IronBall 在生成 1 反复被认领，`socket ... one physics landing (claim 1)` 重复，`2 shared objects known (+2)` 重复（对象表清空重填）。
- 根因：`obj_alive` 要求 `rb+0x78==body`；活 actor 刚体被替换时旧对象条目被删除，`obj_found` 重新加入为 owner=0/gen=0，owner/rest/matched 丢失，双方反复 claim 1。
- 修复（§83）：`objects.inc` 新增 `obj_body_relink`：`!obj_alive` 但 actor/unit/id/PROC 仍活时重读 `actor_rb`/body 并保留 owner/gen/opid，重置 rest/last/have_put/matched。exe `82fda26692c0bf494bad278871643dfdd6562864d6c8fae2b0e730b7cfa12198`；构建 exit 0、18 模式+crate PASS；**未实机**（用户仍未重启，最新进程还是 19:25 PID 3956 旧 exe）。
## 2026-12-21 21:27 · 玩家法杖火球/冰/雷弹队友端可见（PLAYERROD，最新）
- 根因：法杖弹丸是无模型 Bullet（FireRodLv* 等），旧代码只同步敌方弹丸与弓箭，队友端没有任何显示。
- 实现（§82）：`shots.inc` 新增 `rod_frame`/`rod_views` 跟踪本地法杖弹丸并按现有 `CoopShotView` 槽位发送；`coop_net.h` 新增三种 shot-view kind；`build_overlay.py` 生成三个无 AI/物理的球体 puppet（带 elink 效果集：Wizzrobe_WeatherFireBall / Lizalfos_IceBall / ElectricBall）；`OVERLAY_VERSION=2026-12-21-rodview`，下次启动会重建一次 overlay（约数分钟）；接收端用现有 shots_view 沿 `pos+vel*age` 显示，无伤害。`SAVAGEWIND_COOP_RODVIEW=0` 关闭。
- exe `794bb95399a82b2660fa048802eac901dd178b3062803b39d6416c1128843ea2`；构建 exit 0，18 模式（contact 含新 kind 断言）全 PASS、crate 0、overlay 测试构建通过；**未实机**：显示/效果/外观仍待验证；火球队用了 Wizzrobe 冰球模型 + 火球效果（原生火球模型是多文件 bfres，overlay 不支持）。
## 2026-12-21 20:27 · ACQRETRY（客人满队列 grant 重试）+ STORYMATRIX（策略最新）
- ACQRETRY（§81.7）：`gate.inc` 新增 `acq_retry` 快照与 `acq_retry_frame()`，guest 的 grant 发送失败后每 500ms 重试，成功后补发 small keys；`progress_room_reset` 清空队列。修补 audit-sync2 确认的“3–4 人房 guest→host grant 积压满时奖励永久丢失”。
- STORYMATRIX：`story_ev` 先校验长度再取相机矩阵，畸形包不再清矩阵。
- exe `8e224c885e60e460f78ebc974b2e2696f2f01b9cab1ce282f714dfe7397227ca`；18 模式 PASS、crate 0；未实机；无定向单测。

## 2026-12-21 20:21 · 客人存档陈旧死亡 flag 不再杀房主活体人马（LYNELDORMANT，最新）
- 用户 20:14：又看不到人马，只有房主看得到。日志：guest 的 `MainField_Enemy_Lynel_Senior_1288562591=1` 令本地地图副本 dormant（life 1 无 body），且 DEADSAVE 反复向房主广播死亡把房主活着的 Lynel 杀掉；reload 后曾短暂 `got up again: life 4000 follows the other side` 又 gone/attach 再广播。
- 修改 `enemies.inc` DEADSAVE：客人侧若 `coop_net_remote_enemy_flags` fresh 且 `COOP_ENEMY_LOADED`，不 `enemy_death_share`，改为 `gdt_set_bool(c, dsflag, false)` 清掉本机过期死亡 flag 并记日志；否则保持原行为。
- 构建 exit 0，exe `0a2e2477631a74fdb150af8caf0e1bb441ae41185f08de71bb27af81c2487278`；18 模式 PASS、crate 0；**未实机**（客人是否立刻看见 Lynel 待验，必要时在会话内重建 dormant 地图副本）。

## 2026-12-21 20:11 · 队友传送离开残留抽搐躯体清理（AVPUPDROP，最新）
- 用户 19:56 截图：队友传送离开后原处留下残留抽搐躯体。`avatar_frame` 删除 avatar 的四个分支新增 `avatar_puppets_release(c)`，同帧释放 armor/gear/held/quiver/nock/glidefx/pouch puppets；原因假设为分散清理帧提前返回或 `!local_in_world()` 时 `pup_drop` 只 forget 不 despawn。exe `7e7b12bc3d4ee8814c12829d1d80132fcf4a4baebb9350b89cc59922e2581fef`；18 模式 PASS、crate 0；未实机。

## 2026-12-21 19:55 · 游泳传送保护 + 烹饪锅火焰保护（最新）
- TPSWIMGUARD（§81.2）：`tp_local_anim_ok` 收窄为 `revive_ground_anim`；游泳/攀爬/下落/滑翔时传送队友被拒绝（地点写入不重置动作，会遁地卡游泳）。上岸后可传。未实机。
- COOKPOTGUARD（§81.3）：`fire_match` 不把 hash=0 木柴火事件匹配到 `Item_CookSet*`；`fire_pending_frame` 忽略远端对烹饪锅的 out 事件（只记日志），不再熄灭本机锅；显式 map-hash 的 lit 仍可点亮。未实机。
- 用户同时反馈（未修）：火球仍看不到（LEAD-23）；手持食材/材料在队友端留在原地且 avatar 保持持物姿势（LEAD-24，缺接收端日志）；烹饪不能进行待确认是否锅火。
- 构建 exit 0（0.6.9.6/128），exe `910e2c9fcdedcc34fa741fc815bd7c872d3c6303e38e37937d12f68cf5a0154a`；18 模式 PASS、crate 0。


## 2026-12-21 11:04 · 合入上游 v0.6.9.6（#146）+ GUARDBUSY（最新）
- 上游 v0.6.9.6（`d78be19`，5 文件无冲突）：仅换甲模型的外观（无 Pack 目录的护甲模组）原先在 `patch_look_rstb` 被 `continue` 跳过，松散装甲模型 RSTB 大小不更新 → 装备即 c0000005 write at 0x8；现无 Pack 也走松散模型遍历，OVERLAY_VERSION→`2026-12-21-lookrstb`。伙伴端 `armor_puppet` 对 avatar.look==0 的仅换甲外观用 `partner_look()` 选 `Dm_CoopM*` 装甲 puppet（否则回退 Dm_CoopA_）。VERSION/CHANGELOG/HOWTO 升 0.6.9.6、协议 128。
- GUARDBUSY（§79）：`beam_guardian_aiming` 只表示 pre-shot 瞄准/grace，`beam_guardian_busy` = aiming || 550 ms shot/end recovery；`enemies.inc` guardian_pick/LOSTAIM/GUARDLOCK 用 busy；`beams_frame` 无条件调 `beam_copies_quiet` 修复伙伴离开（rav_n==0）后冻结 GuardianBeamCannon 不解冻。`test_coop_guardian` 全部通过（LEAD-13 关闭）。
- 验证：构建 exit 0（0.6.9.6/128）；18 模式 `NET_ALL_OK=1`、crate 0、9 独立测试 EXIT=0；exe `4339af42bcc3bcb37efdb6baf7d94793a224d2affd1abd4e8f154d78a96c62c2`；未实机。

## 2026-12-21 11:00 · GUARDBUSY：Guardian 瞄准/恢复锁拆分 + 炮塔解冻（最新）
- LEAD-13 解决：`test_coop_guardian.c:304` 失败因 `beam_guardian_aiming` 把 550 ms shot/end recovery 也当瞄准。拆分：`beam_guardian_aiming` 只含瞄准（lview/aimsrc/aim_grace），shot 后立即 false；新增 `beam_guardian_busy` = aiming || recovery；`enemies.inc` 的 guardian_pick 锁、LOSTAIM gaiming、GUARDLOCK firing、gpick 日志改用 busy。测试断言未改。
- 新修：`beams_frame` 的 `if (rav_n) beam_copies_quiet(...)` 在伙伴离开时跳过解冻，冻结的 GuardianBeamCannon (`ENEMY_SKIP_AI`) 一直不解冻；改为无条件调用。
- 验证：18 模式 `NET_ALL_OK=1`、crate 0、9 个独立测试全 EXIT=0，`test_coop_guardian` 输出 `PASS all Guardian sync tests`；exe `c22bfea583f7f5439535a8945c7cf794ad1b0331aa0530504184044843f8940d`（0.6.9.5）；未实机。

## 2026-12-21 02:41 · FARARROW-HEAD：远距无 actor 队友头顶箭头（最新）
- LEAD-22 残余：`SAVAGEWIND_COOP_ARROWONSCREEN=0` 且 `coop_arrow_head=1` 时，屏幕内 ≤15 m 的 `far_av` 队友（远距 fallback，`actor=0`）既无 edge arrow，又因 `in_tag_frustum_ok` 要求 `ra->actor` 而无头顶箭头。修复：新增 `arrow_head_frustum` 不要求 actor，替换头顶箭头的视锥判定（仍限 `LOOKS_TAG_FAR`、z≥0.3、|x|/|y|≤1.2）；屏幕外/遮挡仍走 edge 分支。
- 测试：`PASS arrows: overhead arrow frustum accepts far entries without an actor`；构建 exit 0；18 模式 `NET_ALL_OK=1`、crate 0、8 独立测试 EXIT=0；exe `41cef75e3fb8492f17df48196b8ed19b7598dd82f5c1277d20e0abed3d5e45e8`；未实机。

## 2026-12-21 02:32 · SAVEGUARD-2：保存期间 gate GDT 写入延迟（最新）
- 起因：LEAD-21 残余——#126 SAVEGUARD 后仍有 fork/旧路径在 BOTW 保存中直接写 GDT：`ownplayed_frame`、`tower_late_frame`、`towerterm_frame`、`questbusy_frame`、`shrine_door_check_frame`、`plateau_frame`（滑翔伞/英杰补发）。
- 修复：入口等待 `coop_save_busy()`（保留待写状态/不计保存时间），`towerterm_frame` 守卫在 `last_ns` 更新之前；其余行为与协议不变。
- 测试：新增 `test_a7_save_busy_defers_gate_writes`（保存中不写 `MapTower_03` 且不清 `tower_late`，结束后写入并清位），share_idempotency 测试全 PASS。
- 验证：构建 exit 0；18 模式 `NET_ALL_OK=1`、crate 0、8 独立测试 EXIT=0；exe `9c5a45d0ae59a56b4d23d2f6912a5698205efbd70e7614852b8bd20498e481cd`；未实机。

## 2026-12-21 02:19 · WILDORIGIN（wildlife 多 guest 轮询）+ STORYOLDEST（故事队列满淘汰最旧）（最新）
- LEAD-02：host 原是单一 `wild.roster/token`；不同 guest 交替 poll 时 `if (wild.peer != origin) wild.roster.token = 0` 使上一 guest 的 `poll->previous` 对不上，caught 删除与 CATCHONE 竞速仲裁静默跳过。修复：host 按 origin 保存上一轮 roster/时间（`wild_host_roster[]`/`wild_host_at[]`），处理 poll 前载入、发送成功后写回；`wild_prev_ok` 统一 token+4 s 校验并用于 `wild_scan` 与 `wild_host_race`；RT_ON_RESET 清空。
- LEAD-08 子项：`story_pend_add` / `story_ack_send` 满队固定覆盖 slot 0 → 改为 `slot_oldest` 按时间淘汰最旧；story pending 满队淘汰打印日志。
- 验证：构建 exit 0；18 模式 `NET_ALL_OK=1`、crate 0、8 独立测试 EXIT=0；新增 PASS wildlife/story 断言；exe `cb26c5c4ba6450c8a0dc36e9ca08484e48842b42c454f7e18c15bda6692f756a`；未实机（3–4 人交替捕捉、满队淘汰顺序）。

## 2026-12-21 02:05 · 木柴/营火同步 WOODFIX；手持材料残留加固（最新）
- 用户 01:16：木柴总是不同步，队友经常看不到自己放的木柴，点燃的也是。01:45 补充：问题在食材等材料（背包 Hold）；走远后材料留在原地浮空、人物保持手持动作；炸弹/装备正常。
- **木柴**：活日志 `:151131` 点燃后 `:151175` drop 副本 `gone here by itself`；更早 `:30540–30557` 5 个 lit 事件只点 2 个 Obj（3 个误配已点燃 FromBundle；0.8–0.9 m 被 1 m 合并）。根因链：`fire_seen` 不刷新移动后的 pos；`fire_match` 2.5 m 内取最近任意火、不排占用/已点燃；`fire_ev` 合并过宽；接收端从不创建 `FireWoodFromBundle`；FromBundle 首见受 5 s 入区抑制；`drops_frame` 离世不重置背包基线致同区读档假丢包（`:152972`）。修复：刷新 pos；0.2 m 同状态才合并；匹配优先未点燃 `Obj_FireWoodBundle`并排占用；FromBundle 立即发；0.5 s 无对象时 `spawn_now("FireWoodFromBundle")` + 点燃（≤4 次重试/失败清理）；离世重置背包基线。
- **手持材料/对象**：`held_items_frame` 按名字复用 puppets（不再按 slot 下标反复删建）；取不到骨骼时删 puppet 不留旧矩阵；`obj_near_players` 去掉 MainField 120 m 过滤（>120 m 原 `together=false` 清空/冻结副本、unpark 回旧位）；`obj_player_pos` 回退 `me`。材料 Hold 直接机制未证实（LEAD-24）。
- 构建 exit 0；18 模式 `NET_ALL_OK=1`、crate 0、8 独立测试 EXIT=0；exe `d087406892708838ae4b63ab341748531e62400553598550de76c9e29e523805`；未实机。

## 2026-12-21 00:26 · 武器轮盘假掉落修复 MENUDROP2；陨石杖火球未修（最新）
- 用户 00:05：陨石杖火球看不到；玩家武器有时会莫名其妙被丢出来。现场本机 guest 1 + 另 2 人，进程 33124 于 22:09 启动、v0.6.9.5 `67bc3c08…`。
- **武器随机丢落（MENUDROP2，§74.1/74.2）**：日志 `:21753`、`:22936` 武器轮盘打开期间在手 `Weapon_Spear_050` 被当作菜单掉落（离 Link 0.7 m、骨骼 0.61 m），发给队友后 `:21808 never left the pouch: not a drop` / `:21809 vanished here`（第二次 `:23166`）。修复：武器轮盘（`pause_state & 0x04`）不进入菜单掉落扫描；`drop_menu_shape_ok` 真实形状门限（水平 >=1.2 m、骨骼 >=1.0 m/0.8 m）。真实菜单掉落 1.6–3.5 m 仍保留，贴墙漏检由 pouch 兜底。contact 新增 PASS。
- **火球不可见（LEAD-23，§74.3，未修）**：玩家法杖弹丸为无模型 elink 特效 Bullet（`FireRodLv2Fire` → FlameBallLv2）；`shots.inc` 仅跟敌方弹丸（fire/ice/shock 无视觉 puppet，`COOP_SHOTV_NONE`），`arrows.inc` 仅弓箭。尚无玩家法杖弹丸发送/显示路径；未敢在用户在线时发布未验证的原生 bullet 生成，下一步隔离验证原生 spawn 显示与 AI/伤害副作用后再设计同步事件。
- 构建 exit 0（0.6.9.5 / 128）；exe `92c6b526ab3a12ea44726d00f9fca1614f91a631c3e7e83ee0dfafda857f686c`；18 网络模式 `NET_ALL_OK=1`、crate 0。**未实机**，需重启新构建验证轮盘假掉落消失；火球仍未修。

## 2026-12-20 22:02 · 上游 v0.6.9.5 合并与合并后审计（AUDIT-695，最新）
- 用户：官方又更新，更新后同样学习排查。合并 `upstream/main` `7f31bd9..64458a9`（v0.6.9.5，`f3823dd`，protocol 128）；merge `495ba57`；版本 **0.6.9.5**。
- 上游修复：`#145` FARSHARE（host 远离多个 guest 时敌人分包优先 g 已加载/共享条目；host 仅剩 damage 的条目补 owner，避免两 guest 双跑）；FARARROW（`rav[]` 未包含的远距队友用发送状态画箭头）。学习点见 `docs/contact-decisions.md §73.1`：固定槽位优先所有权信号、残缺 damage 条目必须补归属、UI 不依赖渲染 actor 列表。
- 合并后审计（AUDIT-695，§73.3）：P0 `stage_limit` 截断 g 已加载条目（13 foes 合并初版 12/13 → 修后 13/13；16/16）；P1 spawned 条目被本地 fresh 挤掉→顺序改为 spawned 在 local fresh 前；P2 `relay_owner` 无 ready view 回退到已加载 guest；FARARROW stale 去重只在 fresh 清位。残余：guest 本地 >16 已加载敌人时 host wl 3s 过期（上游同源，需协议/排序扩展）；`ARROWONSCREEN=0`+`coop_arrow_head=1` far 近距无箭头（未修）。
- 验证：完整构建 exit 0（无 error），exe `67bc3c0848547d7737322df9078bcfc1a074f66ed352b8d3510e669b041ab396`；18 网络模式（含 `multi-farhost`）`NET_ALL_OK=1`；crate PASS；8 份独立测试 PASS；`test_coop_guardian` 仅已知 line 304 失败（LEAD-13）。**未实机**。

## 2026-12-20 13:45 · 合并后深度审计与修复（AUDIT-694，最新；仅离线验证）
- 用户：合并后要求仔细检查其他 bug，避免再次出现严重问题。三路只读审计+复核（§72）：无必然 P0，但发现合并回归和高风险默认值。
- **修**：①`acq_send` 卢比双发（grant 钱包碎片 + 上游 EV_ITEM 循环）→ 删循环，A5 测试；②GuardianPick 默认 ON（上游注释自述 NOT WORKING YET）→ 改 opt-in `SAVAGEWIND_COOP_GUARDIANPICK=1`，默认 GUARDIANAIM；③`multi.inc` 休眠重置漏存 fork HLE 句柄 `gearsnd_h/actsnd_h` → 补保存/恢复；④`progress_room_reset` 漏 `orbcatch_reset()`/`session_beast_loc`/`menu_share_q` → 补，A6；⑤BEASTLATE 只服务一个神兽 → 每神兽独立状态 + 补 `Location_Remains`，新增 `test_beast_late_two_beasts`（stub `coop_net_world_players` 改返回 `fake_peers_mask`）；⑥`world_pend_frame`/`orb_wait`/`korok_hold_frame` 加 `coop_save_busy()` 等待；⑦事件 63 冲突 `_Static_assert`、RUPEE pad 校验、注释。
- **未改/边界**：`test_coop_guardian.c:304`（LEAD-13）仍失败；bmod 池默认关（残余泄漏，不冒二次挂链风险）；multi worker TOCTOU；protocol 128 与上游事件重叠（全员同 fork 构建）；同房间读档/换存档不触发 room reset（保留 pending 设计）。
- 验证：构建 exit 0（0.6.9.4 / protocol 128），exe `91abc0f203221a1ca63a41a8695407791bd0605bd1762aa8c7a447c3bcb742c1`；17 模式 + crate + 8 份独立测试 PASS（guardian 已知失败）。未实机；新回归测试覆盖 A5/A6 与多神兽 catch-up。

## 2026-12-20 12:45 · 合并上游 v0.6.9.3 / v0.6.9.4（最新，仅离线验证）
- 用户：“又更新了” → 合并 `upstream/main` `7f31bd9..64458a9`（8 commits、30 files +2325/-145；tag v0.6.9.3 / v0.6.9.4；0.6.9.4 / protocol 128 不变）；`merge --no-ff` 合并提交 **7c19bd8**；保留上游 Jaumjvrs/6576576/kdsirius 提交血缘。
- 上游内容直接对应本会话遗留：#125 3+玩家每帧 HLE 泄漏（2+伙伴在屏、120fps 约10分钟耗尽崩溃）+ worker/relay 竞态；#114 神兽地图点/加入不依赖 Shared progression + 死亡 reload 恢复；#124 3人/shared cutscenes off/被拒重试的 Blight Boss 缺失与黑屏；#126 SAVEGUARD 保存中延后 co-op GDT 写入；#72 神社计数只计本体120个、出神龛立即修复（solo 也修）；#144/#31 奖励幂等（任意已开 flag 不再发物品、CompleteTreasure/Clear 顺序、宝珠同祠≤1、CHESTOWNFLAG、菜单去重）、ORBCATCH 补发 Shared progression 漏的宝珠；Yiga reveal 删除保护；0.6.9.2 的 Guardian/商旅/马/动物/ORBNAME 保留。
- 冲突适配：保留 fork per-origin `reward_route()`（加 `clear_done` 字段，不引入全局 peer_clear/peer_ev）；保留 STORYGUARD（+上游 solo 检查 oe）与 BEASTLATE（host 在 MainField 向神兽内晚到队友发 11 类进度，并与上游公告/全 peers catch-up/重试合并）；保留 NPCMULTI road、动态 PROTOCOL 检测、启动器文件（build_coop.sh 取并集）；multi.inc MULTI_SWAP 并集（fork gearsnd_h/actsnd_h/snd_step_map/astree_noshield + 上游 gearlag），休眠重置采用上游 bmod_release+保留 HLE 句柄；commands 保留 fork 重置块并加 `share_boot_reset()`。
- 额外：fork 事件号 58 冲突（kill_probe KILL_QUERY=58 vs RUPEE_SHARE=58）→ `COOP_EV_RUPEE_SHARE=63`（60 PLATEAU/61 STRIKE/62 FLIGHT；RUPEE_SHARE 默认关）。
- 上游新测试适配 fork 桩：beast/shrine_korok 去掉重复 EvWorld typedef；share_idempotency 补 fork gate 依赖 stub 且 grant stub 记录 EV_WORLD/EV_ITEM（非改行为）。
- 验证：构建 exit 0；exe `2c8f4bec9f1d000eefa3a3bdf61c79b61e3a4986a04c041ad194c26980e8c9e2`（0.6.9.4 / protocol 128）；17 网络模式 PASS、crate PASS；上游 downed/downed_die/multi/beast/yiga_reload/shrine_korok/share_idempotency/orbcatch 全 PASS；**test_coop_guardian 仍因既有 LEAD-13（fork 550ms beam recovery 锁 vs 上游 shot 后立即释放）失败**，未改行为/未改断言。仅离线，未实机（LEAD-20）。
- 已安装/双分支推送/交付包见 HANDOVER 与交付说明。

## 2026-12-19 12:55 · 合并上游 v0.6.9.2 + NETSAVE2（最新，离线验证）
- 用户：`尽量不破坏联机体验`；`官方又更新了，记得合并并学习经验`。
- 合并上游 `upstream/main` `7f31bd9`（tag v0.6.9.2，作者 Jaumjvrs，9 files +190/-16）到 `codex/coop-contact`，保留血缘；版本 0.6.9.2 / protocol 128。解决 `gate.inc`（ORBNAME 写入 fork `reward_route()->shrine`）与 `roadnpc.inc`（保 fork `road_sync_name`/多 guest 循环，接 `road_retry`/`road_near`）冲突，未重新引入全局奖励路由。
- 上游经验（§70.2）：①同步视觉模型≠同步 AI 感知位置（AVAIMPOS 写 actor `+0x430`）；②GuardianPick 仅 Guardian_A、60m/5m 粘滞/6s 保持、lock-on 时不切目标；注释自述未完全工作但默认 ON，列为 LEAD-19 待实机；③奖励先后顺序看 CompleteTreasure 早于 Clear；④动物复制半径须在引擎保活距离内（45m）；⑤商旅删除/spawn 失败 5s 退避、骑手与马成对；⑥马匹所有权靠实际骑乘记录+horsemine，不靠邻近猜测；⑦所有上游修复均带 `SAVAGEWIND_COOP_*=0` 回退。
- NETSAVE2（§70.3，保体验修订）：AS 树改整 `CoopAsTree` memcmp（anim+输入/vel/fx/eat/charge/champ 全字段）；任何字段变仍 20Hz，仅 as/seq 触发 ASFLUSH urgent；清 dirty 以整 payload 相等复核；修 extra guest tree 误依赖主 session；新增 `SAVAGEWIND_COOP_NETSAVE=0` 恢复旧 pace。空敌人 1s 心跳、ACK-only 500ms、状态/非空敌人/pending/对象不变。模型：整树不变 ~34KB/s；移动/战斗 ~58KB/s（旧 ~82KB/s，不含对象）；未实测。
- 构建 exit 0；exe `2a20c89087f6e97373a73d3af64ffd8f39cba429b404507ecdbd0a4dc47b2660`；17 模式（含 net budget 与上游 beam/combat 合成 PASS）+ crate PASS。已安装、双分支推送（合并提交 a6223fd）、交付包更新。未实机（LEAD-18/19）。

## 2026-12-19 04:03 · FRP 流量调查与数据包发送节奏优化（NETSAVE 首版，已被 §70 修订）
- 用户：FRP 上行流量消耗非常大，检查数据包能否优化；若联机导致则优化。
- 证据（FRP 仪表盘 API，frps 0.71.1）：联机 UDP 代理当日 `todayTrafficIn 543,446,572 B`、`todayTrafficOut 650,871,968 B`（合计 1.19 GB；占全服当日入流量 98.0%、出流量 57.4%）→ 联机是主因（§69；日累计，非单局测量）。
- 改动（协议 128 / 线布局不变）：新增 `runtime/coop/net_budget.h`；`coop_net.c`：①空敌人包（1280+8 B）从 20Hz 改为 1s 心跳 + `hour` 变化/刚变空即时发；②事件纯 ACK 包（1024+8 B）从 2s 窗口内每 50ms 改为首个下一 tick + 每 500ms（安静窗口约 40→≤5 包），有未确认事件仍每 tick；③AS 树包（288+8 B）从每 tick 改为变化时发 + 500ms 心跳（ASFLUSH 保留；§70 改为整 payload 比较）。
- 预计单流：整树不变约 82→34 KB/s，有输入/移动或敌人/NPC 约 82→58 KB/s，对象多时降幅按占比缩小；未实机。
- 测试：`PASS net budget: enemy packet / event ack / AS tree send pacing`；build exit 0、17 模式 + crate PASS；exe `cc5a0789a17f6686a70717c3f86c2c474d753485c8f44f76c50f9eaf04aa6b59`；已安装/提交/推送（`ba653dc`）。

## 2026-12-19 00:45 · NPC 状态机加固 + 磁力对象归属（离线验证）
- 用户：NPC 仍原地踏步 + 磁力物体抽搐；`实机验证困难，先把能做的和能检查的都做到完美，别凭主观臆断`。
- NPC 当前日志实据：22 分钟 262 次 follows / 253 次 own AI；Zora126 34/33；Zora028/029 在 16 槽边界重 tracked 42/34；30 个 unique NPC。详见 `docs/contact-decisions.md §67/§68`。
- 改动：NPC TTL 1→3 s；发送上限 10→16 + 三档优先级 + host 长表补 NPC；选表 5 m 迟滞；跟随平滑帧率无关；跟随每帧写 `npc_put`（去掉按 shown 的 skip）；`npcpos` 加 `shown/ai/body/remote`。
- 磁力：主动持有再抬 gen（`obj_active_keep`）；移动中的远端物体不被旁观者靠近抢（`obj_moving_claim_ok`）；磁力对象优先发（`Obj.mag`）；`MAGDIAG` 抓/放日志。
- 纯逻辑测试 2 组新增；build exit 0、17 模式 + crate PASS；exe `1e55c9ee3a119be8562a1ec1c76d367de80777caa001d15d6f1948f2da60c05d`；未实机（LEAD-17）。

## 2026-12-19 00:03 · 水咒盖侬战斗与退出神兽后的崩溃
- 用户 23:54：三人打完水咒盖侬，另两人黑屏卡死；战斗极卡、水位/物理结构抽搐、盖侬招式不同步；23:57:48 本机 0xC0000409 崩溃。核对：这一局仍是 21:54 启动的旧进程 32716（11:29 构建 `6d0156ab…`），22:08 后修复未加载；23:58 PID 33380 才加载 23:45 构建。
- 日志证据与假设见 `docs/contact-decisions.md §66`；崩溃 `FATAL: no function at f800000070010965`（退出神兽回 MainField 创建 player 0 avatar 时）记 LEAD-16，未修。
- 修复：GANDAMAGE（`stuck_oneshot()` 加 `Damage_Last*`，boss 接管卡 `Damage_Last_Loop` ≈80s）；SHCEND（`shrine_door_watch` 只在 MainField 发 `door_retry`，止住 `Open_Dungeon007` 每 250ms 重试/2857 行日志）。
- exe `7eb1c0174d030270a7868e28e8430c7514021009d57a7afd71777913e951d658`；17 模式 + crate PASS；未实机。

## 2026-12-18 晚 · Vah Ruta 静止器/冰封喷水口同步
- 用户 23:28 反馈神兽内静止器物体「本机动了队友完全没动」、冰封喷水口后队友水车停而本机仍喷水/转，怀疑物理判定修改。日志核对：运行中的 21:54 进程是 11:29 构建 `6d0156ab…`，22:08 后修复全未加载；且 `ice_frame` 的 `together` 只有 CDungeon/overworld，神兽 `MainFieldDungeon/RemainsWater` 里 Cryonis 完全不发送（日志 25605 后无任何 cryonis 行）；PHYS4P 后对象表涨到 80，`DgnObj_IbutsuWaterPlane*` 576 次 claim、`DgnObj_RemainsTerminalBody_A` 55 次 claim，16 槽对象包被挤爆。
- 修复（§65）：VAHICE（神兽内 Cryonis 同区判定与对象一致）、VAHWATER2（skip 收窄到静态水体；PulleyLift 保留并作为平静机关；终端体/入口跳过）、STASISCLAIM（对方活跃 STASIS/CARRIED 认领优先于本机被动所有权）、STASISPRIO（stasis/carried 对象排在对象包最前）。
- exe `5be788a0dca015229da17acfc6327945e3500bb3ef431366ed261efae02a96b3`，17 模式 + crate PASS，已热替换；未实机，需退出重开后双方一致构建验证。
- 22:08–23:05 批次（LYNELROAR/RESPAWN-SAVE/VAHWATER/BEASTLATE/RECONALL）一并记录在 `docs/contact-decisions.md` §61–§64。

## 2026-12-18 · 回归审查后修复
- 子代理 recent-review 复审 c56bbaf..e1c9e78 找出 4 个高危回归：drop_hold_q 栈越界、远距掉落重试落入 spawn_now、主接管漏清理 layer1、STORYRETRY 重复发送；均已修复（§53）。另修 guest TBox 在 host 未加载时掉落被误删（§54）、EVANIM 容量（§51）、敌包预留槽精确计算（§52）。
- 最新 exe 66a70b97401f768886d096dbabac5fab4d77a17d1e4e3638bb3f13d2d3982a83；17 模式 + crate 单测通过；未实机验证。

## 2026-12-18 · 过场与四人同步/掉落收尾
- story 重试/队列/ACK、四人敌包/对象包槽位公平、同区远距掉落 far 队列、wildlife 多 guest 接入、TBox 掉落 host 单源（详见 docs/contact-decisions §44–§50）。
- 最新构建 exe 9d3ecfa444e1072dbc784950374720010329480d9817370cd54545dfa9e1075e；17 模式 + test_coop_crate 通过；未实机验证。

## 2026-12-18 · TBOXDROP 与知识迁移
- 破箱卢比按“箱子破坏+掉落物”修复：obj_breakable 纳入 TBox_*，crate_source/crate_watched 支持 TBox，drops.inc 对 Rupee 使用钱包基线判定拾取；新增 tests/test_coop_crate.c 通过；exe aa0e6523…（未实机验证，§33）。
- 将官方 v0.6.8 #133 与本地 Guardian 锁定修复关联，总结统一 owner 锁/授权日志重放等迁移模式（§34）。

## 2026-12-18 · RUPEE_SHARE
- 新增独立卢比共享事件（COOP_EV_RUPEE_SHARE=58）：非 acq 钱包增益缓冲 2s 后发送，接收端加到钱包；17 模式通过；exe 36f0d990…。未实机验证，见 §30。
## 2026-12-18 · 崩溃点与官方方法学习
- swgame.dll+c276336 反汇编为向 `[rcx]` 指向处写入 vtable/函数表指针，rcx 首字段为 0 时崩溃；Linkle 卓拉服、Lynel ewloose 都落此点，来源未定（§28）。
- 记录官方 v0.6.8 #133 的修复方法论：统一锁覆盖所有 owner 交接分支、纯函数 guardlock_active + 合成单测、单一主题/可回滚配置/明确未测边界（§29）。

## 2026-12-18 · KILLS-REJOIN 与 Guardian 单测差异
- gate.inc::sk_frame 跟踪其他玩家 IN_WORLD 变化并重发 SESSIONKILLS（另 15s 兜底），修复同 id 重进/读档后仍见已杀怪；17 模式 PASS，exe 65dcb503…。
- 上游 tests/test_coop_guardian.c 适配桩后断言失败，原因是本地 beam_recovery 发射后锁定语义与上游期望不同，已记录 docs/contact-decisions §26，测试文件恢复；未改本地锁定语义。

## 2026-12-18 · 合并上游 v0.6.8
合并 2a406ab（macOS 实验版 #132、Guardian/Stal 交接修复 #133，protocol 127）；冲突保留本地 owner 投票/GuardLock 与 beam replica frame。构建 0.6.8，17 模式测试 PASS；上游 test_coop_guardian.c 因本地 strikes 依赖未能编译，未通过。exe 893bc2b7… 已安装磁盘，运行中进程需重启。详见 contact-decisions §24。

## 2026-12-17 23:10 · LYNELSTABLE
- Lynel 战斗 owner 频繁切换（this side runs ↔ follows）与武器 ewloose 交接：host 端给 2 秒回撤宽限，交接时清 follower loose 指针；构建 exe `6053381f…`，17 模式 PASS，已热替换；未实测 Lynel 血量基准错乱与崩溃复现。详见 contact-decisions §21。
## 2026-12-17 21:25 · BIGKILL
- 远处队友传送到已杀大怪（Enemy_Giant_Middle 1602515170）处仍见怪复活：日志显示该大怪没有 `MainField_Enemy_Giant_Middle_<hash>` gamedata flag，`enemy_death_share` 提前返回未广播。已改为旗标缺失也广播 EV_WORLD + sk_record，接收端按 hash 杀本地副本并记录 SESSIONKILLS（`fdval<0` 也接受）；掉落物晚到补发未做。新 exe SHA `e98ef509…` 已热替换；旧进程需重启。详见 contact-decisions §17。
## 2026-12-17 20:55 · TUTORIALOWN
- 卡卡利科战斗教学神殿机器人 `Enemy_Guardian_Mini_Practice` 改回各端本地独立（不共享）：此前作为 follower AI off 不攻击导致教学卡死；新 exe SHA `fa79bf9c…` 已热替换，旧进程需重启；详见 contact-decisions §16。
## 2026-12-17 20:34 · DEATHLOOP
- 长距离 tp 到雪地后反复死亡：默认 respawn-to-partner 把玩家送回仍在危险区域的伙伴处 → 冷/敌营再次致死循环；新增 90 秒内连续死亡保护（第二次死亡留在存档点，不再送回伙伴），构建 exe SHA `aa9dc282…` 已热替换；需重启进程。详见 contact-decisions §15；未双端实测。
## 2026-12-17 20:22 · CUCCOVIEW 2
- 任务咕咕鸡（地图放置 Kokko，Kakariko 鸡圈十只）改回各端本地独立，不再共享，避免一方丢进鸡圈删除 actor 导致队友视角立即消失/任务鸟被带走；实现：animal_name 移除 Kokko，仅 spawned_seen/enemies_frame 的运行时生成路径放行 Animal_Kokko_*（反击鸡群仍可见，Demo013_0 仍本机）。
- 新 exe SHA `f9c59a89…` 已热替换游戏目录（含 DOORSLIDE 回滚），运行中进程需退出重开；双端复测待做。详见 contact-decisions §14。
## 2026-12-17 19:55 · DOORSLIDE 回归与回滚
- 实机回归：DOORSLIDE 默认 ON 后，远端开关门触发本地 `play_anim("Slide"/"Close_Slide")` + 刚体移动，用户进入盔甲店后门内无法打开本地门（无交互提示；日志见 contact-decisions §13）。判定手动动画破坏了门交互/AI 状态一致性。
- 回滚：`SAVAGEWIND_COOP_DOORS` 必须显式 `=1` 才启用（默认关闭 DOORSLIDE 与旧动画路径）；`DOORAI` 仍默认关闭。新 exe SHA `96db668b…` 已热替换本机游戏目录，运行中旧进程需重启；门状态随重载/重开恢复。详见 contact-decisions §13。
## 2026-12-17 · DOORPROBE + DOORSLIDE（提交待推）
- 用户真实开门探针确认：DoorRoot AI Wait→Open + 动作字段，Open 短暂回 Wait 属正常；裸 A_AI_CHANGE_CHILD 只改子状态位、不移动刚体/不设动作字段，DOORAI 默认保持关闭。
- 实现滑动门同步（默认 ON）：`play_anim("Slide")` + 门刚体经 `A_RB_MOVE_KEYFRAMED` 沿局部 X 平移 1.5m，3.5s 后恢复刚体并播 `Close_Slide`；推/拉/双开门保持本地；`SAVAGEWIND_COOP_DOORS=0` 关闭。
- 自动单机测试测得刚体 (1845.13,223.27,956.47)→(1846.52,223.27,955.96) 并恢复；构建 exe SHA `11fa606e…` / zip `45bcf7c0…`，17 模式 PASS，已安装本机；探针默认关闭。双人实机走门待玩家验证。逆向记录：docs/coop-door-reverse-engineering.md、contact-decisions §12。
**更正（18:08）**：§11 DOORAI 原生门 AI 方案实测失败（child Open 0.1s 内即回 Wait，门未真正打开），已默认关闭 `SAVAGEWIND_COOP_DOORAI`；旧动画门同步也默认关闭；本机当前构建为无门同步的安全版。此前“门已原生打开”的表述作废，详细证据见 [contact-decisions §11](docs/contact-decisions.md)。

## 2026-12-17 · DOORAI（原生门 AI）：`doors.inc` 通过 `actor+0x558` 控制块识别 DoorRoot AI（`+0x50..+0x80` 四个 AS 字段），调用 `A_AI_CHANGE_CHILD(ai,"Open")` 让原游戏 AI 真正开门（含碰撞与自动关闭，不再 `play_anim` 假同步）；真机验证 child Wait→Open（`DOORAI TEST result=OPENED`），17 模式 PASS，构建 exe `41b803ae…` / zip `7b8cc0c4…`；已安装本机（保留 play/local）。CUCCOVIEW/DOORSTATE/MAPTPBOMB 同包。详见 [contact-decisions §11](docs/contact-decisions.md)。

## 2026-12-17 · MAPTPBOMB（3721213）：朋友日志定位 host 闪退为地图传送队友 + 遥控炸弹的 NULL avatar 解引用（`0xC0000005 @0x3a4`，`pup_need ← bombsnd_frame`）；已在 `pup_need` 和 `bombsnd_frame` 加 avatar 存在/存活守卫。含此前的 CUCCOVIEW（恢复咕咕鸡共享可见、过场仍本机）与 DOORSTATE（默认关闭仅动画的门同步，避免堵门）。构建 exe `b7db6bac…` / zip `96333dff…`，17 模式 PASS，本机已覆盖安装；朋友需更新同一构建。详见 [contact-decisions §09–§10](docs/contact-decisions.md)。

## 2026-12-17 · CUCCOVIEW / DOORSTATE（459784c）

联机实测发现：咕咕鸡过场已不再卡死，但队员看不到咕咕鸡围攻（`Kokko` 此前从共享动物列表移除且 `Demo013_0` 本机化）；已恢复 `Kokko` 共享（保留 `local_reaction("Demo013_0")` 本机过场，不恢复阻塞等待），让反击鸡群可见。另房门仅播动画不搬碰撞，出现一端开一端堵/出不来；已默认关闭 `doors.inc` 的纯动画同步（`SAVAGEWIND_COOP_DOORS=1` 可开回），待实现真正的门 AI/碰撞状态同步。构建 exe `40a883cc…`、zip `e37fded8…`；17 模式 PASS；本机已覆盖安装 Co-op（保留 play/local）；朋友需同步更新同一新构建。详见 [contact-decisions §09](docs/contact-decisions.md)。

## 2026-12-17 · NPCMULTI（c1f20a6）

在 0.6.7 Contact（f615e83）之上修复 3+ 人房的 NPC/道路 partner-only 限制：host 用 `coop_net_enemy_candidate` 遍历所有 guest，`npc_owner_choice`（sync_policy.h）按距离/边距/谈话/暂停选择 owner（`struct Npc.owner_pid`）；NPC 条目经现有 OWNER 位（由 `build_enemies_for` 转换为每客机 GUEST_RUNS/relay）路由；host 的 `npc_follow` 用 `coop_net_enemy_pose(hash, owner_pid)` 读 owner guest 的位姿与 MTXPOS；`npc_scan` 距离遍历所有世界玩家；`roadnpc.inc` 按 origin guest 复制/保留 traveller，`road_talk_pose` 按 link 查 LOOK；`enemies_frame` 副本重建重置 `keese_paired`。构建：`build/coop-dist/Co-op/savagewind.exe` SHA-256 `9f8d8888…`，zip SHA-256 `29a0a0a5…`（0.6.7，protocol 127）；`tests/test_coop_net.c` 17 模式全 PASS（contact 含 16 组 `npc_owner_choice` 断言）。未安装、未三机实测；详见 [contact-decisions §08](docs/contact-decisions.md)。

## 2026-12-17 · Contact Battle 0.6.7

[技术决策记录](docs/contact-decisions.md) 按问题归纳证据、方案取舍与待验证假设。

用户优先关注多人围攻、物理和卡死。已合入上游 68d15f1，保留定制修复，使用协议 127 和 Savage Wind 0.7.1-beta.1。全员使用同一份定制包。见 [交接](HANDOVER.md) 与 [测试记录](FIXES-PROGRESS.md)。

- 独立发卢比可能越过拥堵链路上的宝箱标记。将钱包分块与物品同批排队，重放按分块位置区分相同金额。共享钱包开启时跳过额外发放。蓝色符文炸弹沿用官方资源脚本。
- 动作快照与命中分开发送，换主时可能沿用旧轨迹。新增按来源区分的攻击窗口，切换控制端时清除近战轨迹，已离手射弹保留发射信息。锁定对象与实际碰撞对象分开，允许挡枪。死亡消息只关闭攻击窗口，避免重复扣血。
- 守护者红线在多人靠近时可能错误切换。距离接近时优先保持目标，发射后保留原生射线和盾反。未统一原生物理时钟，保护间隔可能吞掉快速连击，队列满仍有漏报风险。详见 [设计边界](docs/contact-battle-067.md)。

## 历史摘要


> 2026-12-16 · 仓库：`E:\肥鱼不乐园\SavageWind-Coop`（fork 自 `Jaumjvrs/SavageWind-Coop`）
> 配套文档：`HANDOVER.md`（给外部审查者/GPT 的交接与审查重点）、`COOP-UNDERSTANDING.md`（对联机 mod 的架构理解）、`FIXES-PROGRESS.md`（逐次构建台账）、`VERIFICATION.md`（逐项校验与 0.6.5/0.6.6/RECON 记录）

---

## 1. 背景与目标

- 用户与朋友 3 人通过 Steam 联机玩 Savage Wind（BOTW 的 PC 重编译版 Native）上的 Savage Wind Co-op mod，原版 0.6.4（协议 126）。
- 起始问题：3 人联机约 15–20 分钟定时闪退（0xC0000409，Linkle 环境下更频繁）；怪物位置/物理不同步；存档/地图可交互物状态不同步；物理对象不同步；物品拾取不同步；角色头发被拉成长条飞出。
- 工作方式：分支工作在用户 fork 上，不改上游 `main`；每次改动后编译、单测、启动器冒烟，部署到本机游戏目录，并产出给用户和朋友的交付包；所有改动有中文注释/台账。
- 后续扩展：0.6.5、0.6.6 上游更新合入；第 6 轮同步优化；第 7 轮 RECON 权威会话日志/反熵快照；第 8 轮（GPT 审查后）Motion：RECON 按请求者发送 + 远端 avatar 预测 + 构建协议号修正 + 中文 README。

---

## 2. 分支与提交（本机仓库）

| 分支 | 内容 | 末提交 |
|---|---|---|
| `main` | 已同步到修复分支并推送（2026-12-16 21:39；fork 创建时为上游 v0.6.4 `f4a4e06`） | `5b011ee` |
| `fix/coop-sync-0.6.4` | 0.6.4 上 28 项修复 + V1–V7 校验修正 | `f435ba1` |
| `fix/coop-sync-0.6.5` | 合入上游 0.6.5（含 `build_coop.sh` 补 `launcher_common.ps1` 等 4 个文件） | `55fc5bf` |
| **`fix/coop-sync-0.6.6`（当前）** | 合入上游 0.6.6 + 第 6 轮（WPREJOIN/EXTRAP/OBJANG/STORYMULTI）+ 第 7 轮 RECON + 第 8 轮 Motion（GPT 审查优化）+ 中文 README；含 `recon_journal.inc`、`recon_transfer.inc`、`avatar_motion.inc`、`pending_routes.inc`、`tests/test_recon.c`、`tests/test_coop_sync.inc` | `7193ed2`（含 `06bf1aa` Motion、`02ca5ed` README 等） |

`fix/coop-sync-0.6.6` 相对 `v0.6.6`（`e8d7cc6`）的提交：
- `9939195` 0.6.6 integration + sync round 6（WPREJOIN / EXTRAP / OBJANG）
- `c7b4637` STORYMULTI：共享过场等待/ACK 覆盖所有同区在范围内的世界玩家
- `44186d2` RECON：host 权威会话日志 + 新玩家/重连快照重放（新事件 56/57）+ `test_recon` 单测

上游合并：`v0.6.4 (f4a4e06) → v0.6.5 (ab8b7c6) → v0.6.6 (e8d7cc6)`；0.6.6 合并时 rebase 无冲突（`multi.inc` 的 `MULTI_SWAP` 兼容：`pouch` + `wbinds`/`fik` + 我们的 `hn`/`chemfx` 等 8 项都在）。

---

## 3. 最终构建与部署状态

- **build 16（当前最终，含 Motion）**：`build-20261216s-motion.log`，exit 0；`manifest.json` `protocol: 126`。
  - `savagewind.exe` SHA-256：`2da5c8fb1d6c09928d786786622931ca14a7e93978a24d9ff040518b11476a8a`
  - `Co-op/VERSION` = `0.6.6`；manifest `version: 0.6.6`、`protocol: 107`（线协议仍 **126**）。
  - 部署：整包 `build/coop-dist/Co-op/.` 覆盖到 `E:\Games\The Legend of Zelda Breath of the Wild v0.7.0\Co-op\`（保留 `play`/`local`/`mods`）。
  - 备份（同在 `Co-op\`）：`savagewind.exe.official-0.6.4.bak`（官方 0.6.4）、`savagewind.exe.fix-0.6.4-build10.bak`、`savagewind.exe.fix-0.6.5-build11.bak`、`savagewind.exe.fix-0.6.6-build14.bak`。
  - 本机 `mods.txt`：`0 HDTextures / 1 Linkle`；`mods\Linkle` 已安装（397MB，来自 `E:\肥鱼不乐园\mods-backup\Linkle-20261215-2328`）；co-op overlay 已用 Linkle 重新构建（`local/overlay`，PROGRESS 100 done）。
- **交付物**：
  - 最新：`E:\作业\交付\旷野之息联机修复版-0.6.6-RECON\` 与同名 `.zip`（`01-先看这里.txt`、`修复说明.md`、`VERIFICATION.md`、`FIXES-PROGRESS.md`、`savagewind.exe`、`SavageWind-Coop-0.6.6-修复版.zip`、`退出游戏后双击更新本机.bat`、`给队友的更新步骤.txt`）。
  - 朋友包（含 Linkle，build 14 的 Co-op）：`E:\作业\交付\旷野之息-桌面整理归档\旷野之息联机包-0.6.6含Linkle\` 与同名 zip（如需带上 RECON，用新 `SavageWind-Coop-0.6.6-修复版.zip` 替换其中旧 Co-op zip 即可）。
  - 旧版桌面交付（`旷野之息联机修复版-20261216`、`-0.6.5`、`-0.6.6`、`旷野之息联机包`、`旷野之息远程异地联机手册` 及各自 zip）已全部从桌面移到 `E:\作业\交付\旷野之息-桌面整理归档\`；桌面不再放旷野之息交付物。
  - 本机旧日志备份：`E:\肥鱼不乐园\botw-coop-research\log-backup-20261216\`。

---

## 4. 修复内容总览（详见 `修复说明.md` / `FIXES-PROGRESS.md` / `VERIFICATION.md`）

### 4.1 0.6.4 首轮 28 项（`c1f3187`）
- **3 人 HLE 泄漏闪退**：`multi.inc` 的 `MULTI_SWAP` 漏了 `hn`（hairneck 5 个骨节点）与 `chemfx`，3 人时两 avatar 每帧切换上下文 → 每帧 `bmod_new_named` 分配 5×0x140 字节不回收 → ~15–20 分钟耗尽 HLE → 0xC0000409。补 `X(hn)`、`X(chemfx)` 等 8 项（`magne_snd_pup/eat_snd_pup/gearsnd_h/actsnd_h/snd_step_map/astree_noshield`）及休眠清理时保留 HLE 句柄（`glide_h/mg_h/mg_move_h/boltfx.h`、`chemfx` 保留 h 清 actor/on）。
- **头发飞出**：`HAIRNECK` 只对 `look>0`（Linkle 等）生效，原版 Link 两个骨骼修正（HAIRNECK/HEADFIX）都跳过、直接复制身体矩阵（`SAVAGEWIND_COOP_HAIRNECK_LINK=1` 回退）；avatar 瞬移 >20m 时重建头部 puppet 重置 Havok 布料（`SAVAGEWIND_COOP_HAIRJUMP_RESET=0` 关闭）。
- **读档/重聚状态回滚**：普通读档（reload guard 结束且 `local_in_world()`）也调用 `reloadsync_apply`；`SESSION_FLAGS_MAX` 512→2048；`REJOINRECON` 重聚时 host 重新认领无主物理对象；`SWJOIN` 重聚任意区域回放 hit 开关 on/off（`sw_hits_in` 8→`SW_MAX`）；`DROPSHOLD` 短暂离开世界保留 drop 表；`DROPRESHARE` 新/回归玩家重发已有掉落；`WORLDPEND` 超距/异区 `EV_WORLD+EV_ITEM` 缓存 5 分钟并在回来时重放。
- **怪物位置/物理**：`ENEMY_FOLLOW_MAX_AGE` 1→3s 对齐 host 的 3s；`animal_max` 槽位公式修正（`min(npc_n, 16-loaded_max)`）；`follow_step` 帧率无关（`enemy_frame_dt`）；`rot_step` 朝向最短弧 nlerp（~70° 以上直接到位）；布娃娃阈值 0.3→0.5 / DOWN 0.15→0.30；`erag_world_any` 任意世界玩家距离；3 人 `CoopEnemyPosePacket` 由 host 中继（`pad8` 作 origin，接收端按 origin 分槽）；`RELAY_POS_NS` 1→2.5s。
- **物理对象**：发现半径 80→120m；`OBJ_MAX` 160→320；跟随预测 `1/30` 改真实帧 dt。
- **拾取/多玩家**：drops 发送条件改任意同区世界玩家；`switches/runes/beast/sharedinv/story` 的 partner-only 判定改任意世界玩家；`drops_throw_hit` 遍历 `rav[]`、额外 guest 用 `send_event_to`；`avatar` 倒地状态 pid 用 `multi_in_pid()`。
- **网络健壮性**：`LEFTRETURN`（30s 静默清理的非 partner guest 同 session 可返回）；`RELAYACK`（host 转发队列满不 ack，等重发）；`LOSTLOG`（guest 状态日志的 host 需 5s 内有包）；`GUESTLOST`（guest 10s 未见 host 状态包暂停世界流量、1Hz 探针、保留自动恢复）；`SEND25`（Steam result 25 退避 250ms→2s，按 peer 隔离）。

### 4.2 校验修正 V1–V7（`e1a4e34`，`VERIFICATION.md`）
- V1 HAIRNECK 改动曾落入 HEADFIX（已改为原版 Link 两者都跳过）；V2 reloadsync 超时未等 `local_in_world()`；V3 WORLDPEND 日志/已置位/索引/重复添加 4 小 bug；V4 SWJOIN 区域切换不重置 `sw_was_together` + 重复声明；V5 `avatar_inputs_reset` 保留句柄未清零缓冲；V6 SEND25 全局退避改按 peer；V7 GUESTLOST “host is back” 日志条件。

### 4.3 上游整合与构建修正
- 0.6.5 整合（`fix/coop-sync-0.6.5`）与 0.6.6 整合（当前分支）：保留 0.6.5/0.6.6 全部新特性（foot IK、wbinds 手持武器、浅水水花、胸带、中文菜单、Second Wind+角色 mod、模组任务、腰带小包、#129 崩溃修复、无盾动画、STANCENS 等）。
- `Co-op/build_coop.sh` 补上官方包里有、源码构建脚本漏复制的 4 个文件：`launcher_common.ps1`、`setup_coop.ps1`、`armor_dye.py`、`look_clips.py`（0.6.5 的 SWMM+ PACKFALLBACK 在 `launcher_common.ps1`），并更新 manifest/zip。

### 4.4 第 6 轮同步优化（`9939195` + `c7b4637`）
- **WPREJOIN**（`water.inc`）：重聚边沿 6s 窗口 host 重新认领 `owner==0` 的水机关轮子与限时/延时开关。
- **EXTRAP**（`enemies.inc`）：两包估速、按包龄前推 ≤60ms（0.5–15 m/s 才用；`SAVAGEWIND_COOP_EXTRAP=0` 关）；`struct Enemy` 新增 `ex_pos/ex_vel/ex_ns/ex_age/ex_have`。
- **OBJANG**（`objects.inc`）：两包朝向估角速度（钳 30 rad/s）、前推 ≤60ms 并 `rb_set_angvel`（`SAVAGEWIND_COOP_OBJANG=0` 关）；`struct Obj` 新增 `ro_prev_rot/ro_w/ro_rot_ns/ro_rot_age/ro_rot_have`。
- **STORYMULTI**（`story.inc`）：共享过场等待从只看 partner 改为 `wait_mask`（所有同区、在 `story_range` 内、在世界的其他玩家）；`story_hold` 按 origin 收集 ACK（全部 started / 任一 not-started / 玩家消失或死亡 / 120s 超时；EV_STORY 自己开始同一过场清对应位）。

### 4.5 第 7 轮 RECON：权威会话日志 + 反熵快照（`44186d2`）
- 设计：`host` 维护会话日志（`runtime/coop/recon_journal.inc`，条目 = flag + 最多 8 个物品 name/count；容量 512；记录点 = host 看到/自身产生的正常 `EV_WORLD`/`EV_ITEM` 及本地 `acq_send`）；guest 检测到世界玩家位图新增（加入/重连）→ 发 `COOP_EV_WORLD_REQ 57`；host 收到后以 50ms/≤8 事件节拍广播快照 `COOP_EV_WORLD_REPLAY 56` + `EV_ITEM`；接收端 `force` 应用（绕过区域/距离），flag 已置则跳过（幂等不重复给物品）；加载中进入 `WORLDPEND`（容量 512、force、最多重试 8 次）；发送中接到其他 guest 请求会在本次发完后重发。
- 兼容：新事件类型 56/57，旧版忽略未知类型；**协议号仍 126**；`SAVAGEWIND_COOP_RECON=0` 可关闭。
- 测试：新增 `tests/test_recon.c`（PASS）；`tests/test_coop_net.c` 5 模式 PASS；构建/冒烟 PASS；**真实多人联机下的 REQ→快照→force 应用链路尚未实测**。

---

## 5. 验证记录

| 项 | 结果 |
|---|---|
| 构建（build 16，Motion） | `Co-op/build_coop.sh` exit 0；manifest `protocol: 126` |
| `tests/test_recon.c` | PASS（512 entries 容量上限） |
| `tests/test_coop_net.c`（20 模式，含 sync） | 20 模式全 PASS（Motion 后复核） |
| `tests/test_coop_net.c` | 5 模式（默认/guest/sim/events/upnp）全 PASS |
| 启动器冒烟 | 4s 起游戏，`application version 0.7.101`，无 FATAL，120fps，`multi: 20920 bytes/avatar` |
| 真实 2 人联机（12-16 12:46–13:03，build 14，guest=player 1，Steam relay，Linkle look） | 日志 3371 行 coop，无 FATAL/error/failed；ping 27–42ms；state packets sent 6830 / received 6683；wrong room 0；relay drops 0；退出码 0。观察到 `enemyrag no pose` 兜底 ~10 次（约 0.40s 后判死）、退出前 `host lost`(GUESTLOST) 正常触发；Linkle 外观/`hairneck 5/5` 正常 |
| 真实 3 人联机 | **未实测**（额外 guest、RECON 快照、STORYMULTI、WPREJOIN、enemypose 中继等在 3 人下都未验证） |

---

## 6. 已知问题与 backlog（后续可做）

1. **击杀确认延迟 0.4s**：对方击杀但无“被击飞的布娃娃轨迹”时（`no pose came`），本机等 ~0.40s 才把怪判死，玩家体感可能是“最后一击慢半拍”。可考虑缩短兜底时间或收到死亡 AS 即结束等待。
2. **主机退出无 UI 提示**：host 停包 10s 后 GUESTLOST 停流量，但玩家只看到队友消失；可在 UI 加“房主已离开”提示。
3. **真实 3 人/重连/读档场景的 RECON 验证**：需要一次“先开箱再让朋友加入/重连”的联机测试，观察 `recon:` 日志。
4. 其余 backlog（`FIXES-PROGRESS.md`）：`wildlife`/`fauna` per-pid、PvP 近战/炸弹多 avatar 数组化、`npc/roadnpc` 的 partner-only 判定、`korok/gone/trees` 读档恢复、`drops` 读档重放、`EV_OBJ` 无 area、对象表满淘汰、独立轻量状态服务器/主机迁移/存档快照等（架构路线见 `COOP-UNDERSTANDING.md` 第 9 节）。
5. `EXTRAP`/`OBJANG` 为启发式外推，真实手感待验证（有环境变量开关）。
6. 上游 0.6.5/0.6.6 的 `Second Wind`、角色 mod、模组任务等新特性未在本机实际验证过（本机只有 Linkle）。

---

## 7. 复现/继续工作

- 环境：MSYS2 UCRT64（`E:\msys64`，`C:\msys64` junction）、Python 3.12（`E:\Python312`）、clang 23.1.7；`PY312=/e/Python312/python.exe`。
- 构建：`MSYSTEM=UCRT64 /c/msys64/usr/bin/bash.exe -lc 'cd /e/肥鱼不乐园/SavageWind-Coop && PY312=/e/Python312/python.exe bash Co-op/build_coop.sh'`
  - 输出：`build/coop-dist/Co-op/` 与 `build/coop-dist/SavageWind-Coop.zip`。
- 单测：`clang -O1 -Iruntime tests/test_coop_net.c -lws2_32 -liphlpapi -o build/test_coop_net.exe && for m in "" guest sim events upnp; do ./build/test_coop_net.exe $m; done`；`clang -O1 -I runtime tests/test_recon.c -o build/test_recon.exe && ./build/test_recon.exe`。
- 部署（游戏未运行）：`cp -r build/coop-dist/Co-op/. "<游戏目录>/Co-op/"`（保留 `play`/`local`/`mods`）。
- 冒烟：`Start-Process "<游戏目录>\Co-op\Savage Wind Co-op.exe"`（勿直接运行 `savagewind.exe`）；若上游又发布新版，启动器会弹更新提示，**不要点 Update**（会覆盖修复版）；等待 20–40s 看 `Co-op/play/savagewind.log` 有 `application version 0.7.101`、无 `FATAL`。
- 日志：`Co-op/play/savagewind.log`（当前）、`savagewind.prev.log`（上一次）、`exit.log`（退出码历史）、`Co-op/local/updater.log`、`overlay-setup.log`。
- 合并新上游：`git fetch upstream --tags -c http.version=HTTP/1.1` → `git checkout -b fix/coop-sync-<ver> v<ver>` → `git rebase --onto v<ver> <上一个上游 tag> fix/coop-sync-0.6.6`（或 cherry-pick）→ 解决 `MULTI_SWAP` 等冲突 → 构建/单测/冒烟 → 更新 `VERIFICATION.md`/`FIXES-PROGRESS.md`/`修复说明.md` → 交付到 `E:\作业\交付\<中文名>\` + zip + present。
- 交付要求：放在 `E:\作业\交付\<中文名>\`（不是桌面），带 `01-先看这里.txt` + zip + present。

---

*本文件由 2026-12-16 多轮修复/校验工作整理；详细逐项见 `VERIFICATION.md`，逐次构建见 `FIXES-PROGRESS.md`。*
