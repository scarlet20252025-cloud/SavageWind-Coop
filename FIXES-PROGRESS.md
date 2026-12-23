# SavageWind-Coop（用户 fork）修复进度台账

## 2026-12-23 11:30 · 合入上游 v0.7.2（550c359；#126 SAVEREC/GDTQ、PR #169 HOSTAUTH/SOCKSEAT/SEESAWLOCAL/燃烧物、JUMPWAKE；协议 129 不变）+ AUDIT-V072（§100）
- 合入 upstream `a9ba56f..550c359`（tag v0.7.2，3 提交，19 文件 +647/-52）：版本 0.7.2 / protocol 129（与 0.7.1 互通，全员更新更佳）；要求 Savage Wind 0.7.2-beta.1。冲突 2 文件：`runtime/coop/objects.inc`（4 块）与 `tests/test_coop_share_idempotency.c`（保留 fake_save_busy stub + 加上游 gdtq_put stub）。
- 采用官方：GDTQ 保存期间延后 GDT 写（gdt_get 返回排队值，gdtq_frame 保存结束后写）、SAVEREC 在 GSM 无进度 25s 且 KSM 空闲/场景非加载时自动恢复卡死保存（调游戏 save icon 关闭、清 lock/flags/state）；HOSTAUTH 神龛默认所有权 + 主动交互租约 + 深渊复活 rebase；SOCKSEAT 移动插座球一次性安放到本地插座交本地物理；SEESAWLOCAL 跷跷板仅在 Stasis 时共享；燃烧覆盖物与木板删除/远距卸载判定；JUMPWAKE 调用游戏模型更新 0x7001525f3c 清掉远距传送残留模型；Mac 分屏。fork 保留 PLAYERROD/OBJBODYRELINK/HLE_REBOOT/LYNELDORMANT2/MAGPROX-REVERT/HELD2/WOODFIX/SAVEGUARD-2/GUARDBUSY/NETSAVE2/RECON/NPCMULTI/per-origin reward_route 等。
- 冲突取舍：farbrk `unhurt` 用官方 `overworld` 规则；多玩家换主保留 fork `(pid||gen)` 条件并加官方 sock_* 清零；RIVERFLOAT 用官方 `river_env/float_kind/river/shrine_float`（fork 旧 TBox/metal 名单由官方 `mag_there`+HOSTAUTH 取代）；跷跷板采用官方 seesaw_local 并保留 fork motion.sample 重置。
- **AUDIT-V072 已修**：GDTQ 静态队列未跨 reboot 清除，旧局排队 flag 可能写进新开局；`beast.inc` 新增 `gdtq_reset()`，`coop_reset` 调用。审计确认 JUMPWAKE 与 AVPUPDROP 兼容、socks 经 `!local_in_world`/area 清零、事件号无重复（最大 65）。
- 验证：构建 exit 0；exe `97f6ffc6d8e52b8311c29c1e785331cb1d5f856d656b0eb65244101bdc3706d6`；18 网络模式 `NET_ALL_OK=1`；crate 0；13 独立测试 EXIT=0；**未实机**。

## 2026-12-23 00:00 · 合入上游 v0.7.1（协议 129，§97，仅离线验证）
- 合入 `1306fb2..a9ba56f`（v0.7.1，6 commits，35 文件 +1054/-92，无冲突自动+6文件冲突解决）：城堡战/Ganon、地图与分屏小地图箭头（0.7.2 `STAMPS_ICONS=3000`，旧上限 1024 导致星星回退的官方修复）、Magnesis 立即接管（`+0x318` component / `+0x320` body，MAGKEEP）、BOSSHOLD（城堡 Boss/Ganon/神兽不再换手冻结）、FACEAXES 三轴、BEASTWP、PR #161/#162/#163/#164/#165；版本 0.7.1 / protocol 129（不兼容 0.7.0，全员需 0.7.1，要求 Savage Wind 0.7.2-beta.1）。
- fork 保留：per-origin reward_route、RECON、STORYGUARD、NPCMULTI、NETSAVE2、HELD2、OBJBODYRELINK、PLAYERROD、HLE_REBOOT、LYNELDORMANT2、MAGPROX-REVERT、HELDDIAG/MAPARROW-DIAG/BOSSLOG/MINIFLOORLOG；事件号 `WORLD_REPLAY=64`、`WORLD_REQ=65`（官方 BEAST_WP=56 占用原 56/57）；`OVERLAY_VERSION='2026-12-22-carryballs'`。
- 验证：构建 exit 0；18 模式 `NET_ALL_OK=1`；crate 0；13 独立测试全 EXIT=0；exe `537365e49910a51cdfd132313cdffb88eae3ead50a087ab2062e45d67a23e804`；**未实机、按要求暂不安装**（用户正在玩；重启并全员同 0.7.1 后生效）。

## 2026-12-22 23:02 · 依盖队 boss 卡原地/无伤害取证 + BOSSLOG 诊断（§95）
- 日志：Enemy_Assassin_Senior 2126854204（Kohga，300HP）重新 attach 为 life 1/300 休眠态，所有权 host↔guest 频繁翻转；用户命中直到 54189/54432 才记录；同期 SESSIONKILLS 重放 8392 条、fps 跌至 9.7。加 BOSSLOG（minipos 扩至 Assassin_Senior + NO body 位置日志）。exe `d4ab457a1f6dfbc6b85696a03744f6f6eb7d1fb5a424de620fd9fc9dab6b422e`；18 模式+crate+13 独立测试 PASS；未实机。

## 2026-12-22 22:21 · MAGPROX-REVERT：恢复近身认领例外，修复磁力同步回归（§94）
- 用户确认磁力之前正常、近期改动后不正常。回归来自 9abcca4 MAGPROX 删除 `(my_d<2.0 && 更近)` 例外；而`mgr+0x318` 是磁力组件 this，mag_holding 永不匹配 → 移动中的远端物体无法被磁力接管。恢复例外（含 BOTHNEAR 余量），更新 contact 断言。exe `d49e431fe1a9afddc0e83afc809f44d9274e336b3b306a5f5b68a8c78e97648d`；18 模式+crate+13 独立测试 PASS；已安装，未实机。

## 2026-12-22 21:55 · LYNELDORMANT2（人马反复复活死亡）+ MAPARROW-DIAG（§93）
- 实机日志：Lynel 1288562591 循环 attach(life 1) → DEADSAVE 清 flag（见 host LOADED，实为已死休眠 actor）→ 被 partner killing hit 杀 → gone → 再 attach。修复：peer_loaded 增加 `!sk_dead(hash)`，伙伴本会话确认击杀的 flag 不再被清。
- 地图“箭头变星星”：0.7.2 stamp 对象 100→250，maparrow overlay 路径无日志输出（pane 检查失败回退星形）；加只读 MAPARROW-DIAG 日志定位失败条件，未改行为。
- exe `97932ae88c883b1ef220643e59dd7747e24c5c0cf7ccf3451c669504c6a51b00`；18 模式+crate+13 独立测试 PASS；已安装；未实机。

## 2026-12-22 03:22 · AUDIT-070 修复（§92）
- 恢复 `korok_note_shared()`（gate.inc 合并误删，伙伴新 Korok 不播场景）；ENEMYEVENT busy 新鲜度改用 `coop_net_enemy_pos_of(gid,...)`；coop_reset 清 `rguard`；Makefile 补 coop_net 头/inc 依赖；build_coop.sh 便携 Python 补 zstandard；CI 加 contact/flow/sync。exe `2776919113d0d5185cc4162da31011f2ba2142dabc4648c53da1dc169f51602a`；18 模式+crate+13 独立测试 PASS；未实机。

## 2026-12-22 03:02 · 手持材料浮空只读诊断 HELDDIAG（§91）
- 代码审查：伙伴端浮空物最可能是 `Dm_CoopW_Item` puppet 在 `pup_drop` 时 `pup_alive=0` 或 `!local_in_world` 只 forget 不 despawn 而冻结；Item_ 不进 objects、本地动画未被覆盖。新增 LOOK_LOG 下 `held item puppet … dropped (...)` 诊断；未改行为。exe `e39811030becb985fbc7dac28b50f72e341caa0cd9ca449279fd1e13e5a9fd9e`；18 模式+crate+13 独立测试 PASS。

## 2026-12-22 02:51 · ROOMACQ：换房清 acq 与基线（§90）
- progress_room_reset 现在清空待发送 acq 及 flag/pouch/rupee/key 基线；防旧房间的延迟进展被发到新房间。新增 test_a11 PASS；18 模式+crate+13 独立测试 PASS；exe `c501704cb9650c1c367e2cabead1133c04b95f148a4f8379a7bd87bfc8a1f94e`；未实机。

## 2026-12-22 02:46 · 主机 SmallKey 部分 grant 被拒仍发送（SMALLKEY2，§89）；游戏已升级 0.7.2-beta.1
- host 的 acq_send 在部分 link grant 被拒时仍广播 SmallKey 给可接收 link（原来全局 ok 使所有 guest 都丢钥匙）；guest 仍走 ACQRETRY。新增 test_a10 PASS；18 模式+crate+13 独立测试 PASS；exe `611e1987a1066af597311b77be4b7171597e6549cd55b716b1253d2a0487f43a`；游戏已升级到 0.7.2-beta.1（swgame.dll.id 2d9ceb7fd82e381e，02:35 重建），可安装 0.7.0。

## 2026-12-22 02:18 · world_pend 多 sender 同 flag 丢物品修复（WORLDPEND_ORIGIN，§88）
- `world_pend_add_ex` 按 origin 隔离：B 的同 flag 不再覆盖/解绑 A 的 pending 条目与 EV_ITEM 流（原会丢 A 的物品）。新增回归 test_a9 PASS；18 模式+crate+13 独立测试 PASS；exe `bb590f7dc45a4ae6de33ec2795286ec86c96c37e2f5b61c9df251249f1c2ce00`；未实机。

## 2026-12-22 02:13 · 传送加载 0x8 崩溃取证；磁力组件指针诊断 MAGDIAG2（§87）
- 23:39 地图传送加载 read 0x8：栈全在游戏 fast-travel 场景加载（guest 0x7000f765cc+0x1bc），x6/x7 含 CameraEventMovePos；加载窗口 co-op 仅 AVPUPDROP 删 puppet 紧邻（同版本成功 2 次），假设游戏 0.7.1 自身 bug，待 0.7.2 复测；未改代码。
- LEAD-26：反汇编证实 mgr+0x318 是磁力组件 this（[this+8]=所属 actor，actor+0x190=physics instance），非 actor/rb/body → 旧匹配永失败。新增只读日志 `magnesis: component … owner actor … physics instance … (shared object: …)`；确认后再改匹配。exe `551db888c85e65c18a1d2a44c005c4feddbd871c5bbb70ce221da2e7959ced73`；18 模式+crate+13 独立测试 PASS。

## 2026-12-22 01:51 · 合入上游 v0.7.0（0.7.2-beta.1 基座）+ HLE_REBOOT 崩溃修复（§86）
- 上游 `1306fb2`（tag v0.7.0）：#152 ENEMYEVENT、#154 可破坏物原生删除/滚石 calm、#155 RELOADGUARD Game Over/GSM、#156 Korok 去重、STALRESET 中继；要求 Savage Wind 0.7.2-beta.1（gamelib 2d9ceb7fd82e381e），应用 0.7.0/protocol 128；8 文件 17 处冲突已解，保留 fork 本地增强（ENEMY4P/AGGRO、LYNELSTABLE/HOLD/HANDFAIL、GANDAMAGE、GUARDIANPICK opt-in、DEADSAVE、OBJBODYRELINK、MAG*/STASISCLAIM、NETSAVE2/FARSHARE 等）；测试适配补桩不改断言。
- **HLE_REBOOT**（崩溃根因修复，待实机验证）：4 次 `no function at … lr=7001096d10` 崩溃均发生于 menu 退出 co-op → reboot 后；崩溃点 aim.inc:157 遍历 bmod 节点虚函数，节点 vptr 被 "fres"/"Root" 等模型数据覆盖。原因：hle_alloc bump 在 RT_ON_RESET 重置，但 `hair_tex_mem`/`ears.mem`/`wbind.mem`/`dye_*` 等静态缓存指针未清，旧 boot 地址被新 boot 复用 → 旧缓存写入覆盖节点。`coop_reset` 现清零全部跨帧静态 HLE 缓存（含 avl/rip/wfx/chemfx/boltfx/champ/stasisfx/magbeam/fik/hitsnd/stalpart/tp_warp/door_*/gf_buf/ew_mem/wade_hs/wade_sh/road_talk_mem 等）。
- 构建 exit 0，exe `93282e5af1df289b096abd0335b2d1333bb4c8e4a62668aa8cce5770f691e5bf`（0.7.0/128）；18 模式+crate+13 独立测试 PASS；**本机游戏仍是 0.7.1-beta.1（00:19 用户推迟更新），Linkle 模组未更新（全为 12-10 文件）——Co-op 0.7.0 未安装，须先把 Savage Wind 升到 0.7.2-beta.1 并启动一次重建 swgame.dll 后再装**。

## 2026-12-21 23:21 · 未解决难题归档（OPEN-LEADS LEAD-26–29，§85）
- 磁力：上一局日志 6/6 抓取 `shared object: not in the shared table`、`held by our Magnesis` 0 次 ⇒ 持有归属/发送优先级逻辑从未触发；未改行为，待确认 +0x318 指针语义（LEAD-26）。
- 力之试炼 Guardian Mini 卡地底/抽搐：用户说明为电梯上来时物理同步卡住；MINIFLOOR 猜测已回退（f7de58f/2fc0c89），仅保留只读 `minipos` 诊断（20054b5）；当前 exe `303f2655…`；未实机（LEAD-27）。
- 神龛石球/铁球反复 claim 1 → OBJBODYRELINK 0c8b905 已入最新构建，待 `relinked` 日志确认（LEAD-28）；手持物品残留未解（LEAD-24）；火球 PLAYERROD 已实现未实机（LEAD-23）。

## 2026-12-21 21:41 · 神龛石球物理同步抖动（OBJBODYRELINK，§83）
- 用户：球的物理同步又出现严重问题。日志：Dungeon031 内 StoneBall/IronBall 反复 `claim 1`（984826922 重复 70+ 次）、`socket ... one physics landing (claim 1)` 重复、`2 shared objects known (+2)` 重复 → 对象表被清空重填。
- 根因：`obj_alive` 要求 rb+0x78==body；活 actor 的刚体被游戏替换后，`objects_frame` 把整条 Obj 删除并由 `obj_found` 以 owner=0/gen=0 重新加入，owner/rest/matched 丢失 → 双方只能反复 claim 1，物理跟随反复重置。
- 修复：`objects.inc` 新增 `obj_body_relink(c,o,now)`，`!obj_alive` 时 actor 仍活则 `actor_rb` 重读 rb/body 并保留 owner/gen/opid，只刷新 rest/last、清 have_put/matched。构建 exit 0，exe `82fda26692c0bf494bad278871643dfdd6562864d6c8fae2b0e730b7cfa12198`（0.6.9.6/128）；18 模式 PASS、crate 0；**未实机**。
## 2026-12-21 21:27 · 玩家法杖火球/冰/雷弹队友端同步（PLAYERROD，§82）
- 用户反复反馈陨石杖火球队友看不到；原因是玩家法杖弹丸为无模型 Bullet，旧代码完全没有发现/发送/显示。
- 实现：`shots.inc` 每2帧扫描并跟踪本地 `FireRodLv*/IceRodLv*/ThunderRodLv*` actor（rod_shots[8]），估算速度，`rod_views` 复用 `CoopShotView` 三个槽位；`coop_net.h` 增加 `COOP_SHOTV_FIREBALL/ICEBALL/THUNDERBALL`；`build_overlay.py` 新增 `Dm_CoopW_FireBall`（Wizzrobe 冰球模型 + Wizzrobe_WeatherFireBall 效果集）、`Dm_CoopW_IceBall`（+Lizalfos_IceBall）、`Dm_CoopW_ThunderBall`（DgnObj_ElectricBallGenerator_B 模型 + ElectricBall），`OVERLAY_VERSION` → `2026-12-21-rodview`（启动重建一次 overlay）；接收端走现有 shots_view 直线插值 puppet，无伤害/AI。`SAVAGEWIND_COOP_RODVIEW=0` 可关。
- 验证：完整构建 exit 0，exe `794bb95399a82b2660fa048802eac901dd178b3062803b39d6416c1128843ea2`（0.6.9.6/128）；18 网络模式全 PASS（contact 新增新 kind 校验）；crate 0；临时 overlay 构建 exit 0 且三个 puppet 含模型/elink。**未实机**（外观/效果/三槽冲突待验）。
## 2026-12-21 20:27 · 客人 grant 满队列重试 + story 矩阵校验顺序（ACQRETRY / STORYMATRIX，§81.7）
- ACQRETRY：audit-sync2 确认 guest 的 `coop_net_send_grant` 失败后奖励永久丢失 → 新增 `acq_retry[4]` 快照与 `acq_retry_frame()`（500ms 重试，含 wallet 碎片与 small keys），`world_frame` 调用、`progress_room_reset` 清空；已收到 link 依接收端幂等跳过。
- STORYMATRIX：`story_ev` 先校验 `sizeof(EvStory)` 再 `story_take_matrix`，畸形包不再清掉该 origin 相机矩阵。
- 构建 exit 0，exe `8e224c885e60e460f78ebc974b2e2696f2f01b9cab1ce282f714dfe7397227ca`；18 模式 PASS、crate 0；未实机；未新增定向单测。

## 2026-12-21 20:21 · 客人本机存档死亡 flag 不再杀房主活体人马（LYNELDORMANT，§81.6）
- 用户：又看不到人马，只有房主看得到。日志：guest 存档 `MainField_Enemy_Lynel_Senior_1288562591=1` 使本地副本 dormant（life 1 无 body），DEADSAVE 反复把该死亡广播给房主、杀掉房主活 Lynel。修改 `enemies.inc`：客人发现对方 fresh 且 `COOP_ENEMY_LOADED` 时不再 `enemy_death_share`，改调 `gdt_set_bool(c,dsflag,false)` 清本机过期死亡 flag 并记日志；无对方加载保持原逻辑。构建 exit 0，exe `0a2e2477631a74fdb150af8caf0e1bb441ae41185f08de71bb27af81c2487278`；18 模式 PASS、crate 0；**未实机**。

## 2026-12-21 20:11 · 队友传送离开残留抽搐躯体清理（AVPUPDROP，§81.5）
- `avatar_frame` 删除 avatar 的四个分支（loading/dead、avatar gone、!show despawn、look 变化）新增 `avatar_puppets_release(c)`：同帧释放 armor/gear/held/quiver/nock/glidefx/pouch puppets，防后续清理帧提前返回或 `!local_in_world()` 只 forget 不 despawn 留下抖动的 NPC puppet。构建 exit 0，exe `7e7b12bc3d4ee8814c12829d1d80132fcf4a4baebb9350b89cc59922e2581fef`；18 模式 PASS、crate 0；**未实机**。

## 2026-12-21 19:55 · 传送时游泳状态保护 + 烹饪锅火焰保护（TPSWIMGUARD / COOKPOTGUARD，§81）
- 用户反馈：游泳状态传送队友遁地卡游泳；烹饪时食材拿在手、站在锅前不能烹饪（疑新 bug）；火球仍看不到；手持物品问题未修。
- `tpbuddy.inc`：`tp_local_anim_ok` 只允许 `revive_ground_anim`（站立/行走/战斗等）；游泳/攀爬/下落/滑翔时拒绝传送到队友（位置写入不重置 Swim* 动作，会被拉入地下并卡住）。
- `fire.inc`：runtime hash=0 火事件不再匹配 `Item_CookSet*`；烹饪锅忽略远端 out 事件（不再被远端熄灭），显式 hash lit 仍可点亮。新增 `fire_is_cookpot`。
- 构建 exit 0（0.6.9.6/128），exe `910e2c9fcdedcc34fa741fc815bd7c872d3c6303e38e37937d12f68cf5a0154a`；18 模式全 PASS、crate 0；**未实机**。LEAD-23/24 仍未修。


## 2026-12-21 11:04 · 合入上游 v0.6.9.6（#146 仅换甲外观 RSTB/加载崩溃修复 + 伙伴装甲 puppet，协议 128）（§80）
- 合并 `upstream/main` `d78be19`（tag v0.6.9.6，单提交 5 文件 +36/-14，无冲突）：`build_overlay.py patch_look_rstb` 在 look 没有 Pack 目录时不再跳过松散装甲模型遍历，修复装备其护甲时 RSTB 大小不匹配崩溃（c0000005 write at 0x8）；OVERLAY_VERSION → `2026-12-21-lookrstb`；`avatar_puppet` 用 `partner_look()` 为 avatar.look==0 的仅换甲外观选择 `Dm_CoopM*` 装甲 puppet（否则 Dm_CoopA_ 回退）。VERSION/CHANGELOG/HOWTO 升 0.6.9.6。
- 合并前已提交 GUARDBUSY（§79）：`beam_guardian_aiming` 仅 pre-shot 瞄准、`beam_guardian_busy` 含 550 ms recovery，`test_coop_guardian` 全 PASS；`beams_frame` 无条件调用 `beam_copies_quiet` 修复伙伴离开后冻结炮塔不解冻。
- 验证：构建 exit 0（0.6.9.6/128）；18 模式 `NET_ALL_OK=1`；crate 0；9 个独立测试（含 guardian）EXIT=0；exe `4339af42bcc3bcb37efdb6baf7d94793a224d2affd1abd4e8f154d78a96c62c2`；**未实机**（仅换甲外观装备不崩、伙伴装甲 puppet 显示）。

## 2026-12-21 11:00 · GUARDBUSY：解决 LEAD-13 Guardian 测试契约 + 炮塔 rav_n==0 不解冻（§79，仅离线验证）
- LEAD-13：`beams.inc` 把 `beam_guardian_aiming` 收窄为 pre-shot 瞄准/ grace（shot 后即 false，符合上游断言）；新增 `beam_guardian_busy`（aiming 或 550 ms launch/end recovery）；`enemies.inc` 四处 owner/target/GUARDLOCK 判断改用 busy，保留 recovery 保护。
- 新发现：`beams_frame` 的 `if (rav_n) beam_copies_quiet(...)` 导致伙伴离开（rav_n==0）时已 `ENEMY_SKIP_AI` 的 GuardianBeamCannon 永不解冻；改为无条件调用（与当前 upstream 一致）。
- 验证：18 模式 `NET_ALL_OK=1`、crate 0、9 个独立测试（含 guardian）全部 EXIT=0；`test_coop_guardian` 输出 `PASS all Guardian sync tests`。exe `c22bfea583f7f5439535a8945c7cf794ad1b0331aa0530504184044843f8940d`（0.6.9.5，随后并入 0.6.9.6）；未实机。

## 2026-12-21 02:41 · FARARROW-HEAD：无 actor 远距队友的头顶箭头（§78，仅离线验证）
- 根因：`looks.inc` 头顶箭头条件用 `in_tag_frustum_ok` 要求 `ra->actor`；`ARROWONSCREEN=0` + `coop_arrow_head=1` 时，屏幕内 ≤15 m 的 far_av 条目（无 actor）既无 edge arrow 也无头顶箭头。
- 修复：`sync_policy.h arrow_head_frustum`（不要求 actor）；`looks_tags_frame` 头顶箭头改用该判定；`geometry` 仍限制 `dist<=LOOKS_TAG_FAR`、z>=0.3、|x|/|y|<=1.2。测试新增 `PASS arrows: overhead arrow frustum accepts far entries without an actor`。
- 构建 exit 0；18 模式 `NET_ALL_OK=1`、crate 0、8 独立测试 EXIT=0；exe `41cef75e3fb8492f17df48196b8ed19b7598dd82f5c1277d20e0abed3d5e45e8`；未实机。

## 2026-12-21 02:32 · SAVEGUARD-2：补齐保存期间的 gate GDT 延迟写（§77，仅离线验证）
- `runtime/coop/gate.inc`：`ownplayed_frame` 的 `free_now` 排除 `coop_save_busy()`；`tower_late_frame`、`towerterm_frame`（在更新 `last_ns` 前）、`questbusy_frame`、`shrine_door_check_frame` 入口 `if (coop_save_busy()) return;` 保留待写状态。`runtime/coop/plateau_frame.inc plateau_frame` 顶部等待条件加 `|| coop_save_busy()`。
- 测试：`tests/test_coop_share_idempotency.c` 新增 `test_a7_save_busy_defers_gate_writes`（保存中不写 `MapTower_03` 且保留 `tower_late`，保存结束后写入并清位），`PASS`。
- 构建 exit 0（0.6.9.5/128）；18 模式 `NET_ALL_OK=1`、crate 0、8 独立测试 EXIT=0；guardian 已知 line 304；exe `9c5a45d0ae59a56b4d23d2f6912a5698205efbd70e7614852b8bd20498e481cd`；**未实机**。

## 2026-12-21 02:19 · WILDORIGIN（多 guest wildlife 按 origin 保存 roster/token）+ STORYOLDEST（故事队列淘汰最旧）（§76，仅离线验证）
- LEAD-02 WILDORIGIN：`runtime/coop/wildlife.inc` host 增加 `wild_host_roster[COOP_MAX_PLAYERS]`/`wild_host_at[]`，处理 poll 时载入该 origin 上轮 roster、发送成功后写回；`sync_policy.h wild_prev_ok` 统一 token 与 4 s 新鲜度校验（wild_scan + wild_host_race），修复 3–4 人 guest 交替 poll 时 caught 删除/CATCHONE 静默失效；RT_ON_RESET 清空。
- LEAD-08 STORYOLDEST：`story_pend_add`/`story_ack_send` 满队不再固定覆盖 slot 0，按 `at` 淘汰最旧（`slot_oldest`），story pending 淘汰记日志。
- 新增断言：`PASS wildlife: per-guest previous token and freshness`、`PASS story: full queue evicts the oldest pending entry`。
- 构建 exit 0（0.6.9.5/128）；18 模式 `NET_ALL_OK=1`、crate 0、8 独立测试 EXIT=0；guardian 已知 line 304；exe `cb26c5c4ba6450c8a0dc36e9ca08484e48842b42c454f7e18c15bda6692f756a`；**未实机**。

## 2026-12-21 02:05 · 木柴/火堆同步 WOODFIX；手持材料 HELD2/HELDMATCH（§75，仅离线验证）
- 用户 01:16：木柴总是不同步（队友经常看不到自己放/点燃的木柴）；01:45 补充：手持食材等材料后走远，材料留在原地浮空、人物保持手持动作（炸弹/装备正常）。
- **木柴/火堆**（§75.1/75.2）：活日志 `:151131` 点燃后 `:151175 the shared Obj_FireWoodBundle gone here by itself`、`:30540–30557` 5 个 lit 事件只点到 2 个 Obj（3 个误配已点燃 `FireWoodFromBundle`，相距 0.8–0.9 m 被 1 m 合并）；源码 `fire_seen` 不刷新移动后的 pos、`fire_match` 取 2.5 m 内最近任意火且不排占用/已点燃、`fire_ev` 合并 <1 m 不同木柴、接收端从不补建 `FireWoodFromBundle`、发送端对 FromBundle 有 5 s 入区抑制。修复：刷新 pos；同状态 <0.2 m 才合并；匹配排除被占用并优先未点燃 `Obj_FireWoodBundle`；FromBundle 不受 5 s 抑制；hash=0 lit 事件 0.5 s 无对象时 `spawn_now("FireWoodFromBundle")` + 化学点燃（≤4 次重试，失败清理）；`drops_frame` 离世时重置背包基线消除同区读档假丢包（`:152972`）。
- **手持材料**（§75.3/LEAD-24）：`held_items_frame` 改为按物品名复用 puppet（不再按 slot 下标，消除槽序变化反复删建）；`gear_world` 无骨骼时删 puppet 不留旧矩阵；`obj_near_players` 去掉 MainField 120 m 过滤（持物者走远 >120 m 原会 `together=false` 清空/冻结远端副本、unpark 回旧位），`obj_player_pos` 回退 `me`。材料 Hold 的直接根因仍待实机确认。
- 新断言：`PASS firewood: bundle event merge, match rank and missing campfire`、`PASS objects: same-area peer list keeps far world players`。
- 构建 exit 0（0.6.9.5/128）；18 网络模式 `NET_ALL_OK=1`、crate 0、8 独立测试 EXIT=0；guardian 已知 line 304；exe `d087406892708838ae4b63ab341748531e62400553598550de76c9e29e523805`；**未实机**。

## 2026-12-21 00:26 · 武器轮盘误判掉落修复 MENUDROP2；陨石杖火球定位（未修）（仅离线验证）
- 用户 00:05 反馈：陨石杖火球看不到；玩家武器有时会莫名其妙被丢出来。现场为本机 guest 1 + 另 2 人，进程 33124（22:09 启动，v0.6.9.5 `67bc3c08…`）。
- **MENUDROP2 已修（§74）**：`savagewind.log:21753/22936` 打开武器轮盘时，在手 `Weapon_Spear_050` actor 距 Link 0.7 m、距最近骨骼 0.61 m，被旧 0.7 m/0.6 m 门限当成菜单掉落发给队友，随后 `:21808 never left the pouch: not a drop`、`:21809 vanished here`（`:23166` 第二次）——背包未减少的假掉落。修复：`drops_menu_watch` 在 `pause_state & 0x04`（武器轮盘）时不扫描；`sync_policy.h drop_menu_shape_ok` 将门限提高到水平 >=1.2 m、骨骼 >=1.0 m（was_held）/0.8 m（新 actor），真实菜单掉落 1.6–3.5 m 保留，贴墙漏检由 pouch 兜底。测试新增 `PASS drops: weapon-wheel pose and real menu-drop shapes separated`。
- **火球未修（LEAD-23 / §74.3）**：`FireRodLv2Fire` 等纯 elink 特效 Bullet（无模型），`shots.inc` 只跟敌方弹丸且 fire/ice/shock `COOP_SHOTV_NONE`；`arrows.inc` 只管弓。玩家法杖弹丸无发送/显示路径。未发布未经验证的 bullet 生成，先隔离验证原生 spawn / 关 AI 是否显示再加事件同步。
- 构建 exit 0（0.6.9.5 / 128），exe `92c6b526ab3a12ea44726d00f9fca1614f91a631c3e7e83ee0dfafda857f686c`；18 模式 + crate PASS；MENUDROP2 未实机（需重启新构建在队友端确认轮盘不再出现假武器）。

## 2026-12-20 22:02 · 上游 v0.6.9.5 合并 + 合并后审计 AUDIT-695（仅离线验证）
- 合并 `upstream/main` `7f31bd9..64458a9`（v0.6.9.5，tag 提交 `f3823dd`，protocol 128）；merge commit `495ba57`，应用版本 **0.6.9.5**。上游：`#145` FARSHARE（3+ 玩家远距敌人归属：g 已加载/共享条目优先，host 仅剩 damage 的条目补 owner，避免两 guest 都跑同一敌人）+ FARARROW（未渲染 avatar 的队友也按发送位置画伙伴箭头）。
- 合并冲突仅 `runtime/coop_net.c`：保留 fork `merge_damage`/ENEMYPICK 顺序，`build_enemies_for` 按上游拆为 `pack_local`/`pack_relayed`（fork 版带 cap），合入 `farshare_on/shared_by_guests`。
- 合并后审计（AUDIT-695，§73）：P0 fork ENEMYRESERVE 的 `stage_limit=16-min(fresh,4)` 截断 g 已加载条目（>12 个共享敌人或三人同区 host 本地 >12 已加载条目 → g 缺包双跑；子代理探针合并初版 13 foes 仅 12/13，上游 13/13）→ 改为所有 pick 包 cap 16，不再截断已加载条目；P1 其他 guest 的 run-time SPAWNED 被 host-local fresh 挤掉（上游同源）→ 顺序改 `local0→relay0→relay1(spawned)→local1(fresh)→relay2`；P2 `relay_owner` 无 ready view 时回退到已加载 guest，避免 FARSHARE 双跑；FARARROW stale `rav` 去重只在 `fresh` 时清位。测试夹具补 `views[g].st.flags=COOP_FLAG_IN_WORLD`；events 模式按 hash 查 12345。
- 新增/调整：`multi-farhost`（18 模式一部分）含 13/16 foes、`farhost_local_known`、`farhost_spawn_prio`、`farhost_noready`。完整构建 exit 0（0.6.9.5/128，无 error）；18 模式 `NET_ALL_OK=1`；crate PASS；8 份独立测试 PASS；`test_coop_guardian` 仍仅已知 line 304 失败（LEAD-13）。
- exe SHA-256 `67bc3c0848547d7737322df9078bcfc1a074f66ed352b8d3510e669b041ab396`；**未实机**（无 3–4 人联机、无 FARARROW 画面验证）；残余：guest 本地 >16 已加载敌人时 host wl 3s 过期仍可能让 FARSHARE 漏掉（上游同源设计限制，需协议/排序扩展），`ARROWONSCREEN=0`+`coop_arrow_head=1` 近距屏内 far 条目无箭头（上游同源，未修）。

## 2026-12-20 13:45 · v0.6.9.4 合并后深度审计与修复（AUDIT-694，§72，仅离线验证）
- 用户：“再认真检查一下有没有别的bug，别像上次那样出现那么严重的问题”。三路只读审计（奖励/保存/神兽；事件/网络；多玩家 HLE/Guardian）+ 人工复核，无必然 P0，但确认并修复：
  1. **P1 卢比双发**：`gate.inc acq_send()` 既把钱包碎片放进 grant（`coop_grant_wallet`）又保留上游独立 `EV_ITEM` 循环 → 共享宝箱/任务卢比接收端翻倍。删除独立循环；新增 A5（2500→3 片/总和 2500；修复前 6 片/5000）。
  2. **P1 GuardianPick 默认 ON**：上游注释明确 NOT WORKING YET（目标 +0xc50 0.4s 归零/不瞄 avatar）但调用点默认 ON；fork 改为 opt-in（`SAVAGEWIND_COOP_GUARDIANPICK=1`），默认回既有 GUARDIANAIM。
  3. **P1 multi 休眠句柄泄漏**：休眠清理漏保存/恢复 fork 的 `gearsnd_h`/`actsnd_h`（hle_alloc(0x20)）→ 每次 park/重建再分配。已补。
  4. **P1 房间重置漏状态**：`progress_room_reset()` 加 `orbcatch_reset()`、`session_beast_loc=0`、`menu_share_q` 清零；新增 A6。
  5. **BEASTLATE 多神兽**：改每神兽独立 area/peers/rounds/next_ns；catch-up 加 `Location_Remains<Beast>`；新增 `test_beast_late_two_beasts`（修复前 Fire 永不发）。
  6. **SAVEGUARD**：`world_pend_frame`、`orb_wait` 结算、`korok_hold_frame` 在 `coop_save_busy()` 时等待。
  7. **加固**：事件 63≠58/59 的 `_Static_assert`、RUPEE_SHARE `pad==0`、过时协议注释。
- 未改/已知边界：`test_coop_guardian.c:304`（LEAD-13）仍失败；bmod 节点池默认关（残余泄漏风险，不启用）；multi worker TOCTOU；protocol 128 与上游重叠（事件 56–63 需全员同 fork 构建）；房间 reset 仍以网络 session 变化触发、同房间读档不清 pending。
- 验证：构建 exit 0（0.6.9.4 / protocol 128，无 error），exe `91abc0f203221a1ca63a41a8695407791bd0605bd1762aa8c7a447c3bcb742c1`；17 模式 `NET_ALL_OK=1`、crate `CRATE=0`；8 份独立测试全 PASS，仅 guardian 已知失败。未实机。

## 2026-12-20 12:45 · 合并上游 v0.6.9.3 / v0.6.9.4（#125/#114/#124/#126/#72/#144/ORBCATCH；§71，仅离线验证）
- 用户：“又更新了”（承接“尽量不破坏联机体验”）。`upstream/main` `7f31bd9..64458a9`（8 commits、30 files +2325/-145，tag v0.6.9.3 / v0.6.9.4）以 `merge --no-ff` 合入 `codex/coop-contact`，合并提交 **7c19bd8**；版本 **0.6.9.4** / protocol **128** 不变。
- 上游关键修复：#125 3+玩家每帧 HLE 泄漏（2+伙伴在屏、120fps 约10分钟耗尽崩溃）/worker/relay 竞态（原子 multi_in、_Thread_local multi_mine、bmod_release+保留 HLE 句柄、relay 锁外发）；#114 神兽地图点/旅行点对队友公布（不依赖 Shared progression）及死亡 reload 恢复；#124 3人/shared cutscenes off/被拒重试的 Boss 缺失与黑屏（全 peers catch-up、500ms 重试、SiteBoss 半径）；#126 SAVEGUARD 保存中延后 co-op GDT 写入；#72 只统计本体120神社/出神龛立即修复（solo 也修）；#144/#31 EV_WORLD/EV_ITEM 幂等（任意已开 flag 不再发物品、CompleteTreasure/Clear 顺序、宝珠同祠≤1）、CHESTOWNFLAG、菜单事件去重、`orbcatch.inc` 补发 Shared progression 漏的宝珠（扣已付心/精力）；Yiga reveal 删除保护。
- 冲突适配（保 fork）：per-origin `reward_route()`（新增 `clear_done`）替代全局 peer_clear/peer_ev；STORYGUARD（含上游 solo 检查 oe）；BEASTLATE（host 在 MainField 向神兽内晚到队友发全部进度）与上游公告/全 peers/重试合并；NPCMULTI 扫描保留；`build_coop.sh` 保留动态 PROTOCOL 检测与并集文件列表；`multi.inc` MULTI_SWAP 并集并采用上游 bmod_release 句柄保留。
- 额外修复：fork 事件 58 冲突（kill_probe KILL_QUERY=58 vs RUPEE_SHARE=58）→ `COOP_EV_RUPEE_SHARE=63`（60 PLATEAU、61 STRIKE、62 FLIGHT；RUPEE_SHARE 默认关）。
- 上游新测试适配 fork 桩：beast/shrine_korok 去重 EvWorld typedef；share_idempotency 加 fork gate 依赖 stub 并让 grant stub 记录 EV_WORLD/EV_ITEM。
- 验证：构建 exit 0；17 网络模式 PASS、crate PASS；上游 downed/downed_die/multi/beast/yiga_reload/shrine_korok/share_idempotency/orbcatch 全 PASS；**test_coop_guardian line 304 仍因既有 LEAD-13（550ms beam recovery 锁 vs 上游 shot 立即释放）失败**，未改语义/断言。仅离线，未实机。exe `2c8f4bec9f1d000eefa3a3bdf61c79b61e3a4986a04c041ad194c26980e8c9e2`。

## 2026-12-19 12:55 · 合并上游 v0.6.9.2（7f31bd9）+ 学习其经验 + NETSAVE2（§70，仅离线验证）
- 上游 v0.6.9.2（作者 Jaumjvrs，tag v0.6.9.2，9 files +190/-16）：Guardian 改瞄更近玩家 + avatar 感知位置 `+0x430`、灵魂球 ORBNAME 去重、商旅复制保活/5s 重试/无马骑手不发、玩家马按 HORSEMINE 实骑记录判定、运行时动物复制半径 45m。`merge --no-ff` 保留血缘；冲突在 `gate.inc`（ORBNAME 适配 fork 的 `reward_route()->shrine`，不引入全局 `peer_clear_name`）与 `roadnpc.inc`（保留 fork `road_sync_name`/多 guest 循环，接上游 `road_retry`/`road_near`）。经验详见 §70.2。
- 风险注记（LEAD-19）：GuardianPick 函数注释自述“NOT WORKING YET, so OFF by default”，实际调用默认 ON，changelog 称已修——保留上游默认 on，待实机验证；不把发布说明当证据。
- NETSAVE2（§70.3，回应“尽量不破坏联机体验”）：AS 树改为整 `CoopAsTree` 比较（anim + f/normal/vel/bools/str/charge/combo/horse_aim/charge_lv/fx/fx_mask/eat/eat_seq/champ），任意字段变化仍 20Hz 发，仅 as/seq 变化触发 ASFLUSH urgent；发送后按整 payload 相等清 dirty；修复 extra guest tree 误依赖主 partner session；新增 `SAVAGEWIND_COOP_NETSAVE=0` 恢复旧 pace。流量预期收窄为“整树不变时 ~34KB/s，否则 ~58KB/s（旧 ~82KB/s，不含对象）”，旧 0.5–0.85GB/h 不再当承诺。
- 构建 exit 0，0.6.9.2/protocol 128；exe `2a20c89087f6e97373a73d3af64ffd8f39cba429b404507ecdbd0a4dc47b2660`；17 模式（含 `PASS net budget` 与上游 beam/combat 合成断言）+ crate PASS。**未实机**。
- 发布：已安装 Co-op 目录、双分支推送（合并提交 a6223fd）、交付包更新（`SavageWind-Coop-0.6.9.1-合并版` 名称沿用，内含 0.6.9.2 文件）。旧 04:03 NETSAVE 首版的“已安装”仍属历史事实。

## 2026-12-19 04:03 · FRP 流量调查与数据包发送节奏优化（NETSAVE，§69，仅离线验证；NETSAVE2 见 §70）
- FRP 仪表盘（frps 0.71.1）证据：联机 UDP 代理当日 `todayTrafficIn 543,446,572 B / todayTrafficOut 650,871,968 B`（合计 1.19 GB；占全服当日入流量 98%、出流量 57%）——联机流量是 FRP 消耗主因（计数为日累计，不是 session 隔离测量）。
- 修改（线协议 128 不变）：`runtime/coop/net_budget.h` 新增；`coop_net.c`：空敌人包 20Hz→1s 心跳/`hour` 变化/刚变空，事件纯 ACK 20Hz→首包即时+每 500ms（安静窗口 ≈40→≤5 包），AS 树包每 tick→变化时发+500ms 心跳（ASFLUSH 保留）；host 对每个 guest 分别计状态。
- 预计单流安静场景约 82→34 KB/s、有敌人/NPC 或持续输入约 82→58 KB/s（仅整树不变时可达前者），未实机。
- 测试：新增 `PASS net budget: enemy packet / event ack / AS tree send pacing`；build exit 0、17 模式+crate PASS；exe `cc5a0789…`；已安装/提交/推送（`ba653dc`）。**后续 §70 修订了 AS 树比较与 extra guest 边界。**

## 2026-12-19 00:45 · NPC 同步状态机加固 + 磁力持有归属（§67/§68，仅离线验证）
- 用户报 NPC 原地踏步 + 磁力物体抽搐，要求先做能离线做完/检查的严谨修正（实机困难）。
- NPC：`NPC_MAX_AGE` 1→3 s（对齐 `LYNELHOLD`）；`NPC_SEND_MAX` 10→16 且按“本机在跑 > host 指派的 guest 归属 > 其余”优先发；`npc_scan` 选表 5 m 迟滞（治 Zora028/029 重 tracked 42/34 次）；跟随平滑改帧率无关 `npc_follow_step(dt)`；去掉 `same` 跳过 `npc_put`；`npcpos` 加 `shown/ai/body/remote p/as/age`。
- 磁力：`obj_moving_claim_ok` 去掉“更近 2 m 的旁观者”例外；`obj_active_keep` 统一主动持有再抬 gen（carry/Stasis/Magnesis/gyro）；`struct Obj.mag` 让磁力对象与 Stasis/carry 同列发送优先级；`MAGDIAG` 抓放一行日志。
- 纯逻辑测试：contact 模式新增 `npc: TTL window, frame-rate independent follow step, keep hysteresis`、`object ownership: active re-assert and no passive claim...`。build exit 0、17 模式 + crate PASS；exe `1e55c9ee…`；**未实机**，`npcpos` 采样与双持有 Magnesis 仍是开放边界（LEAD-17）。

## 2026-12-19 00:03 · 水咒盖侬战斗卡动作 / 神兽内 Open_Dungeon 重试循环（GANDAMAGE / SHCEND）
- 用户 23:54 反馈三人打完水咒盖侬后另两人黑屏卡死、战斗中水位/物理结构抽搐、盖侬招式不同步；23:57:48 本机崩溃（0xC0000409，`FATAL: no function at f800000070010965`，退出神兽回 MainField 后创建 player 0 avatar 时）。**关键**：整局仍是 21:54 启动的旧进程 32716（11:29 构建 `6d0156ab…`），22:08–23:45 修复全未加载；23:58 后的 PID 33380 才加载 23:45 构建 `5be788a0…`。
- GANDAMAGE（§66）：`stuck_oneshot()` 加 `Damage_Last*`（boss 接管后卡 `Damage_Last_Loop` ≈80s，同 LYNELROAR）。
- SHCEND（§66）：`shrine_door_watch` 的 `door_retry` 只在 `MainField` 发送；止住 `Open_Dungeon007` 在 RemainsWater 每 250ms 重试（2857 行日志）。
- 崩溃（LEAD-16）未修：旧构建、guest 间接调用目标损坏，待新构建复现。
- 构建 exit 0、17 模式 + crate PASS；exe `7eb1c017…`；**未实机**。

## 2026-12-18 晚 · 实机问题批（LYNELROAR / RESPAWN-SAVE / VAHWATER+BEASTLATE / RECONALL / VAHICE）
- 22:08 **LYNELROAR**：`stuck_oneshot()` 加入 `Roar*`，Lynel 接管卡 RoarLoop 约 40 秒后能自恢复（§61）。
- 22:27 **RESPAWN-SAVE**：`coop_respawn` 默认改 `2`（Last save point，不再死亡自动传送队友）；本机 ini 同步；UI/downed 兜底一致（§62）。
- 22:47 **VAHWATER / BEASTLATE**：Vah Ruta 静态水体/机关从对象同步排除；`beast_catchup_frame` 支持 host 在神兽外给内部晚到队友发 Die_PGanon/Clear_Remains/IsGet_App_*/Enter_Remains/Appear（§63）。
- 23:05 **RECONALL**：host 每秒扫描 `named[]` 进度旗标写入 RECON journal；guest 读档/重进世界后重新请求快照（§64）；tests/test_coop_sync 加 `COOP_SYNC_TEST` 保护（`1b47839`）。
- 23:45 **VAHICE / VAHWATER2 / STASISCLAIM / STASISPRIO**（§65）：`runes.inc::ice_frame` 的 `together` 从 CDungeon-only 改为任意非 overworld 同区（修复神兽内 Cryonis 完全不发送/副本被拆 → 队友冰封喷水口后本机仍喷水/水车仍转）；`obj_name` 跳过前缀 `DgnObj_IbutsuWater` 收窄为 Plane/Body/Lump/Leg/Head/Nose（保留 PulleyLift 共享 + 加入 `obj_is_shrine_hazard`）；跳过 `DgnObj_RemainsTerminalBody`、`DgnObj_DungeonEntrance`；发送排序 stasis/carried 永远优先；接收端接受对方活跃 STASIS/CARRIED 认领（平手/略旧 gen 也接受，保留较大 gen）。构建 exit 0、17 模式 PASS、crate PASS；exe `5be788a0…`，未实机。
- 注：以上 22:08–23:45 的构建都要**退出游戏重开**才生效；用户 21:54 启动的进程一直跑 11:29 的旧 exe（`6d0156ab…`）。

## 2026-12-18 · 回归审查与后续修复（fffec9d..cbfdc43）
- EVANIMCAP（§51）evanim actor 列表容量 COOP_MAX_PLAYERS*24。
- ENEMYRESERVE2（§52）敌包预留槽按实际未加载条目精确计算。
- REVIEWFIX（§53）修复 drop_hold_q flush 栈越界、drop_far 重试/满队列落入 spawn_now、主接管分支漏调 enemy_takeover_clean、STORYRETRY 成功后重复发送。
- TBOXKEEP（§54）guest 破坏 TBox 且 host 未加载时保留本地掉落。
- 最新 exe 66a70b97401f768886d096dbabac5fab4d77a17d1e4e3638bb3f13d2d3982a83；17 模式 + crate 单测复跑通过；未实机验证。

## 2026-12-18 · 过场/四人同步/掉落收尾（commit 7d8bce0 起）
- STORYRETRY/STORYBURST/STORYACK：story 开场队列满 2s 重试、inbox 队列 4→8 满时淘汰最旧、ACK 1s 重试（§45/§46/§48）。
- OBJ4P：host 对象包为其他 guest 预留 4 槽并轮转本地对象（§47）；ENEMY4P/FRAG：敌包预留 4 槽、COOP_FRAG_SLOTS 8→32、同区远距掉落进 far 队列（§44）。
- WILDLIFE4P：wildlife 事件接受任意 world guest，临时切 origin 视图（单 roster/token 限制仍存，§49）。
- TBOXONE：TBox 掉落共享权收归 host，guest 只做 share=false 去重（§50）。
- exe 9d3ecfa4…，17 模式 + crate 单测全通过，已装本机；均未实机验证。

## 2026-12-18 · TBOXDROP / 单测 / 守卫者知识迁移
- 箱子破坏（TBox_*）纳入 EV_OBJ_GONE + loot_watch/drop 管线，Rupee 掉落用钱包差额判定拾取；新增 tests/test_coop_crate.c（通过）；exe aa0e6523…（未实机验证），§33。
- 关联既有 Guardian 锁定修复与官方 v0.6.8 #133，归纳“单一权威锁贯穿所有交接分支”的知识迁移方向（§34）；RUPEE_SHARE 钱包捷径默认关闭 opt-in（§32）。

## 2026-12-18 · RUPEE_SHARE
- 新增 COOP_EV_RUPEE_SHARE 58，独立卢比钱包增益在 2s 无 acq 确认后共享（破箱/敌人掉落/地上卢比），接收端加钱包；17 模式 ALL_OK，exe 36f0d990…，已热替换。未实机验证，见 contact-decisions §30。
## 2026-12-18 · 崩溃点反汇编与官方方法学习
- 用 capstone 反汇编共同崩溃点 swgame.dll+c276336：`mov rax,[rcx]; mov [rax],rdx`（rcx 对象首指针为 0 时写 0 崩溃），Linkle 卓拉服与 Lynel ewloose 日志同落此点；尚未定位 rcx 来源（§28）。
- 学习官方 v0.6.8 #133：单一 stal_lock 覆盖全部 owner 交接分支（NOTICE/AGGRO/ALERTSWAP/FIGHTSWAP/LOSTFIGHT/LOOKOUT/CAMPMATES）；guardlock_active 纯函数 + tests/test_coop_guardian.c 合成单测；CHANGELOG 标明协议/未测边界；配置可回滚（§29）。合并后的本地 enemies.inc 已确认这些 `!stal_lock` 检查齐全。
- 当前磁盘 exe 65dcb503…（0.6.8+KILLS-REJOIN）；旧进程 22:59 仍占用，实机验证待重启。

## 2026-12-18 · v0.6.8 合并 / KILLS-REJOIN / Guardian 单测差异
- 合并上游 v0.6.8（2a406ab）：macOS #132、Guardian/Stal 交接 #133，protocol 127；保留本地 owner 投票/GuardLock 与 beam replica hook；构建 0.6.8 成功，17 模式 PASS。
- KILLS-REJOIN（gate.inc::sk_frame）：跟踪其他玩家 IN_WORLD 0→1 重发 SESSIONKILLS，并 15s 周期兜底；修复同 id 重进/读档/重连后仍看到已杀怪。exe 65dcb503…。
- Guardian 上游单测 tests/test_coop_guardian.c 临时适配后编译通过，但 `!beam_guardian_aiming` 断言因本地 beam_recovery 发射后锁定语义而失败；文件恢复上游，见 contact-decisions §26。
- 最新提交 b4a9d83 已推送 origin/main、origin/codex/coop-contact；交付包 `SavageWind-Coop-0.6.8-合并版.zip`。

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

## 2026-12-17 · DOORAI（原生门 AI，2026-12-17）：`doors.inc` 改为通过 `A_AI_CHANGE_CHILD(DoorRoot AI, "Open")` 触发游戏自己的门 AI（动画/碰撞/自动关闭都由原 AI 驱动）；在 Kakariko `TwnObj_Village_SheikerDoor_A_01` 真机验证 Wait→Open、`DOORAI TEST result=OPENED`；旧 `play_anim` 假同步仅 `SAVAGEWIND_COOP_DOORS=1` 回退。构建 exe `41b803ae…` / zip `7b8cc0c4…`，17 模式 PASS；已装本机。详见 [contact-decisions §11](docs/contact-decisions.md)。

## 2026-12-17 · MAPTPBOMB（3721213）：地图传送到 stale 队友导致 avatar 暂时 despawn，队友遥控炸弹占 spawn gap 使 avatar 重建返回 0；`pup_need` 无空检查读 `avatar.actor+ACTOR_MTX` → host `0xC0000005 @0x3a4`（朋友日志 backtrace `pup_need ← bombsnd_frame`）。已在 `pup_need` 加 `avatar.actor && avatar_alive()` 守卫、`bombsnd_frame` 的 want 加同样检查。构建 exe `b7db6bac…` / zip `96333dff…`，17 模式 PASS，已装本机（保留 play/local）；朋友需更新同一构建。详见 [contact-decisions §10](docs/contact-decisions.md)。

## 2026-12-17 · CUCCOVIEW / DOORSTATE（459784c，基于 c1f20a6）
- CUCCOVIEW：`animal_name()` 恢复 `Kokko`，咕咕鸡/反击鸡群重新按动物同步（可见）；`Demo013_0` 仍由 `local_reaction()` 保持本机，不恢复阻塞等待。
- DOORSTATE：`doors.inc` 仅动画同步存在两端门碰撞/AI 不一致导致被关；改为默认关闭，`SAVAGEWIND_COOP_DOORS=1` 才启用旧行为。
- 构建：exe SHA-256 `40a883cc8df4b0085d0a5e4387addacdb9feb6b3c0be063d244c1f7c61ccf301`，zip SHA-256 `e37fded8803b5fe69b6a246df37d30d4f1aefc2f7de89385f79dcaad8a61a228`（0.6.7/127）；17 模式全 PASS；已装本机 Co-op（保留 play/local）。详见 [contact-decisions §09](docs/contact-decisions.md)。未双端实测；朋友闪退待其日志。

## 2026-12-17 · NPCMULTI（codex/coop-contact，c1f20a6）

3 人及以上房间的 NPC/道路同步不再只看世界伙伴：host 遍历所有 guest 选 owner（`npc_owner_choice`，sync_policy.h 纯函数）；NPC 条目带本地 OWNER 位，由 `build_enemies_for` 转为目标 guest 的 GUEST_RUNS 并向其他人 relay owner 位姿；host 跟随用 `coop_net_enemy_pose(hash, owner_pid)` 读对应 guest link；npc_scan 距离遍历所有世界玩家；roadnpc 按 origin guest 复制/保留 traveller，talk 锁按 link 查 LOOK。测试：`tests/test_coop_net.c` 17 模式全 PASS（contact 新增 `npc_owner_choice` 断言）；完整 `Co-op/build_coop.sh` exit 0；`build/coop-dist/Co-op/savagewind.exe` SHA-256 `9f8d8888440a3836801b5b678549010fd3f03ff8f98f81825c7fd535aac494c3`；`build/coop-dist/SavageWind-Coop.zip` SHA-256 `29a0a0a558c93b526e19eb3b95475161a5b166926dca8291eeb5e5a62e99ef9f`（0.6.7，protocol 127）。未安装到游戏目录、未做启动器冒烟、未三机实测。详见 [技术决策 §08](docs/contact-decisions.md)。

## 2026-12-17 · codex/coop-contact

交接补录见 [技术决策与待验证假设](docs/contact-decisions.md)。本次仅更新文档，未改变 f615e83 程序或重跑实机测试。

| 代码提交 | 工作 |
|---|---|
| 221cf6c、3693b49、0bd47c8 | 按连接缓冲奖励，延迟物理补偿，碰撞保护，木箱破坏与掉落分离 |
| 7064bbe、bb35e47、f49a86b | 迟加入敌人存档核对、守护者卡弹、骷髅散架和重组 |
| 421c9a7、26e4d07 | 漏发滑翔伞补偿与旅行失败链保护 |
| 48bc95a、e227730 | 汇总战斗、物理、剧情修复并清理重启残留。细节见 [回顾](docs/COOP-CONTACT-REVIEW.md) |
| 2eddbb8 | 合并 v0.6.7，整合奖励队列与重放 |
| f615e83 | 攻击窗口、接触保护、射弹标记和激光目标稳定。已核实远端分支 |

最终验证环境为 Windows MSYS2 UCRT64，仓库根目录执行以下命令。构建有警告，退出码为零。两个独立测试及 17 个模式通过。flow 包含换主、重复死亡、射弹去重、队列边界及 99999 卢比重放。contact 包含激光目标阈值。未进行三机实战或完整通关。

~~~bash
set -e
make -j4 -W runtime/coop.c -W runtime/coop_net.c -W runtime/ui/coop_menu.mm build/savagewind.exe
for t in plateau kill_probe; do
  clang -O1 -Iruntime tests/test_$t.c -o build/audit-$t.exe
  build/audit-$t.exe
done
clang -O1 -Iruntime tests/test_coop_net.c -lws2_32 -liphlpapi -o build/audit.exe
for m in contact multi-target multi-target-guest multi-handover flow multi-objects multi-world sync events sim rejoin multi-objects-guest multi-world-guest multi-dish multi-dish-guest multi multi-guest; do
  timeout 30 build/audit.exe $m
done
~~~

本地交付 SavageWind-Coop-0.6.7-Contact-Battle-战斗统一测试版.zip，25460957 字节，SHA-256 为 eb0e49c4cc9b601d663933ed7a4caa2b3459c32a6439cd13c6b9261e30ecf719。以官方 v0.6.7 ZIP 为底包，替换 Co-op/savagewind.exe，更新 manifest.json 中相应 SHA-256，添加中文安装与验证说明。已检查 DLL 依赖、两个游戏库标识、ZIP CRC、清单 15 项及其余官方文件一致性。未安装此版，未发布 GitHub Release。后续复测见 [三人验收清单](docs/contact-battle-067.md)。

## 历史台账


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

### 第 2 批子代理结论（2026-12-16 00:41 发出；历史记录，后续 build 3–16 已落实或由新方案替代，见 VERIFICATION.md 与 TAKEOVER.md）
- **network-resilience**：guest 无 host 失联超时（`have_peer/peer_session/views[0].at_ns` 从不清零；`coop_net_players(5.0)` mask 掉但 status 仍显示 connected；host 若同 session 再发状态包会自动恢复，**不要清 have_peer/peer_session**）。Steam result 25 = 队列满；helper 模式下 `coop_steam_send` 把 loopback 递达当成功，失败只有日志；事件每 link 最多 128 条、每 50ms 重发最旧 ≤8 条，持续灌满；建议退避/降频/重建会话。`take_events` 先推进 `w->in_last` 再入队，目标队列满仍 ack → 第 3 人永久漏事件；应入队成功才 ack。host 对静默 >30s 的非 partner guest 调用 `retire(session)`，同 session 回来被永久拒收（:3035,:3849）→ 应记录 left_session/地址允许返回，必要时才 retire。状态日志把 me 算进 connected（multi.inc:211）。建议 P0-1 guest 失联超时（`COOP_GUEST_LOST_NS` ~10s，1Hz 探针，停发非必要流量，保留变量自动恢复）；P0-2 Steam result 25 退避与反馈；P1-3 relay ack 顺序；P1-4 host 静默 guest 返回。
- **state-reconcile / multi-audit / physics-quality**：均已返回并整合（结论见 VERIFICATION.md / TAKEOVER.md）。

## 待办与路线图

旧的 build 1–8 期逐项勾选清单已过期（绝大部分已在这些构建及后续 build 9–16 中完成或被新方案取代），为避免混淆已删除；**当前有效的待办、风险、WIP 与接手路线统一以 `TAKEOVER.md §7–§9` 为准**。

## 交付位置
- 桌面文件夹：`C:\Users\63526\Desktop\旷野之息联机修复版-20261216\`（含 01-先看这里.txt、修复说明.md、savagewind.exe、SavageWind-Coop-0.6.4-修复版.zip、退出游戏后双击更新本机.bat、给队友的更新步骤.txt）
- 同名 zip：`C:\Users\63526\Desktop\旷野之息联机修复版-20261216.zip`
- 工作目录：`E:\肥鱼不乐园\botw-coop-research\deliver-20261216\`（deliver.py 的输入）
