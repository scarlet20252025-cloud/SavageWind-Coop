# 交接与审查说明（给外部审查者 / 下一代维护者）

## 2026-12-23 11:30 · 当前最新状态（先读本节）

- **版本**：已合入 upstream **v0.7.2**（`550c359`，tag v0.7.2），应用 **0.7.2 / protocol 129**（与 0.7.1 互通，但本轮修复需全员更新才生效；要求 Savage Wind 0.7.2-beta.1）。分支 `codex/coop-contact`。
- **当前构建**：`build/coop-dist/Co-op/savagewind.exe` SHA-256 **`97f6ffc6d8e52b8311c29c1e785331cb1d5f856d656b0eb65244101bdc3706d6`**（0.7.2/129；含官方 v0.7.2 全部修复 + AUDIT-V072 GDTQ 重启清理 + fork 既有功能）。
- **本轮内容（§100）**：#126 GDTQ/SAVEREC 卡死存档自动恢复；PR #169 HOSTAUTH 神龛对象默认所有权、SOCKSEAT 移动插座球、SEESAWLOCAL 跷跷板、燃烧覆盖物/木板；JUMPWAKE 旧模型残留；Mac 分屏。冲突 2 文件（objects.inc 4 块、share_idempotency 测试 stub）；AUDIT-V072 修复 GDTQ 队列跨 reboot 未清。
- **已验证（离线）**：构建 exit 0；18 网络模式 `NET_ALL_OK=1`；crate 0；13 独立测试全 EXIT=0（含上游 objects 新测试）。**未实机**：卡死存档恢复、保存期间排队刷新、移动插座球、HOSTAUTH 神龛、JUMPWAKE。
- **待实机/观察**：磁力与雷咒盖侬官方 v0.7.1 修复（MAGKEEP/BOSSHOLD）需确认在用户新局中生效；RIVERFLOAT 采用官方方案（旧 TBox/metal 名字排除被 `mag_there` 取代），如遇金属箱被固定先试 `SAVAGEWIND_COOP_RIVERFLOAT=0`；存档恢复异常可 `SAVAGEWIND_COOP_SAVEREC=0` 关闭；JUMPWAKE `SAVAGEWIND_COOP_JUMPWAKE=0` 关闭。

## 2026-12-23 00:00 · 上一状态快照（已过期，以最新一节为准）

- **版本**：0.7.1 / protocol 129（合入 upstream v0.7.1 `a9ba56f`），要求 Savage Wind 0.7.2-beta.1；**不兼容 0.7.0 及更旧**，全员需 0.7.1。当前分支 `codex/coop-contact`，merge commit + 文档提交已推 `origin/main` 与 `origin/codex/coop-contact`。
- **本机当时已安装 0.7.1**（2026-12-23 00:54 用户确认后热替换 6 文件，备份 *.prev-v701）；当前磁盘已更新到 0.7.2（见最新节）。
- **构建 exe**：`build/coop-dist/Co-op/savagewind.exe` SHA-256 `1fa13bfb525d961f027e68f963cf6a8864f9d0b4e9ae9d3297f11f3c375f7cac`（0.7.1 / 129）。
- **验证（离线）**：构建 exit 0；18 网络模式 `NET_ALL_OK=1`；crate 0；13 独立测试全 EXIT=0（AUDIT-V071 删除 GANDAMAGE 的 Damage_Last 后重测通过）。未实机。
- **本轮内容（§97）**：上游官方修复采用——地图/小地图箭头（0.7.2 stamp batch 3000，旧 1024 上限导致星星图章；我此前 MAPARROW-072 诊断证实同一根因，本地临时补丁丢弃）；Magnesis 立即接管 `+0x318/+0x320`（MAGKEEP）与释放后新 claim 接管；BOSSHOLD（Ganon/神兽 Boss 不因换手冻结）；FACEAXES、BEASTWP、城堡战；PR #161–#165。fork 保留 per-origin reward_route/RECON/STORYGUARD/NPCMULTI/NETSAVE2/HELD2/OBJBODYRELINK/PLAYERROD/HLE_REBOOT/LYNELDORMANT2/MAGPROX-REVERT 等；事件 64/65 重编号。文档 §97。
- **经验**：池/批次数上限必须绑定游戏侧常量（0.7.2 扩容使旧 1024 静默禁用功能）；Magnesis 持有时不要因远端更大代抬代，否则释放后不交还；类同问题优先采用官方 v0.7.1 方案（BOSSHOLD、FACEAXES、MAGKEEP）。
- **仍开放/未实机**：地图箭头与 Magnesis 官方修复、BOSSHOLD、FACEAXES、BEASTWP、城堡战、PR #161–#165；fork 既有 PLAYERROD/OBJBODYRELINK/HLE_REBOOT/LYNELDORMANT2/MAGPROX-REVERT 等实机；LEAD-24 手持材料、LEAD-26 磁力日志后续、LEAD-27 Guardian Mini 抽搐、Kohga boss、minipos/helppos 诊断。异常先保全日志 `tools/collect_coop_logs.ps1`，全员同 0.7.1 SHA。
- **交付**：`E:/作业/交付/SavageWind-Coop-0.7.1-合并版/` 与同名 zip（含 exe、manifest、`SavageWind-Coop-0.7.1.zip`、文档、`01-先看这里.txt`）。


# 交接与审查说明（给外部审查者 / 下一代维护者）

## 2026-12-21 23:21 · 当前未解决难题统计（先读本节）

- **当前 exe**：`303f2655dbffffff3e0e0d689aa6b738332decc427a5d349e247bf482d30671e`（0.6.9.6 / protocol 128；含 PLAYERROD、OBJBODYRELINK 等，不含已回退的 MINIFLOOR 猜测；含 MINIFLOORLOG 只读诊断）。
- **未解决 / 待实证（详见 OPEN-LEADS LEAD-23–29、docs/contact-decisions.md §82–§85）**：
  1. LEAD-26 磁力持有识别失效：用户 6 次抓取全为“not in the shared table”，`held by our Magnesis` 0 次；MAGHOLD2/MAGSEND 从未实际触发；需确认 `mgr+0x318` 指针类型或抓取时对象未入表。用户报告“各端各自控制各自的东西（偶发）”。
  2. LEAD-27 力之试炼 Guardian Mini 卡地底/抽搐：发生在电梯/折叠出场阶段，退出神龛重进正常；MINIFLOOR 猜测已回退；仅加 `minipos` 只读日志。需房主+guest 双端日志后再改。
  3. LEAD-28 神龛 StoneBall/IronBall 反复 claim 1 与对象表清空重填：旧日志实证；OBJBODYRELINK（0c8b905）已入最新构建，待日志确认 `relinked` 是否消除。
  4. LEAD-24 手持食材材料走远后原地残留（两侧都出现）：HELD2/HELDMATCH 已加固但仍未解，需现场判定能否捡起+两侧 LOOK_LOG。
  5. LEAD-23 法杖火球/冰/雷弹同步：PLAYERROD 已实现（OVERLAY_VERSION=`2026-12-21-rodview`，首次启动重建 overlay），未实机，元素效果未同步。
  6. 其它已实现未实机：TPSWIMGUARD、COOKPOTGUARD、AVPUPDROP、LYNELDORMANT、ACQRETRY、STORYMATRIX、OBJBODYRELINK、NETSAVE2 等；LEAD-18/19/20/21/22 残余。
- **纪律（用户 2026-12-21 22:51 批评后）**：禁止主观推断修复；先取证/只读诊断，能证伪再改行为；猜测补丁必须回退并记录；日志由助手直接读 `Co-op/play/savagewind.log` 与 `savagewind.prev.log`，不反复要求用户重启/发日志。

## 2026-12-21 11:04 · 上一状态快照（已过期，以最新一节为准）

- **分支/版本**：`codex/coop-contact`；已合入 upstream v0.6.9.6（`d78be19`，tag v0.6.9.6），应用 **0.6.9.6 / protocol 128**；fork 修复包含 WOODFIX/HELD2/HELDMATCH/WILDORIGIN/STORYOLDEST/SAVEGUARD-2/FARARROW-HEAD/GUARDBUSY。
- **当前可运行构建**：`build/coop-dist/Co-op/savagewind.exe` SHA-256 **`82fda26692c0bf494bad278871643dfdd6562864d6c8fae2b0e730b7cfa12198`**（0.6.9.6 / protocol 128）。已安装到本机 Co-op 目录（旧文件备份 `.prev-v696`）；**运行中的进程 33124 仍为 22:09 启动的旧构建，需完整退出重开才生效。**
- **本轮（§79/§80）**：GUARDBUSY — `beam_guardian_aiming` 收窄为 pre-shot 瞄准/grace，`beam_guardian_busy` 包含 550 ms recovery 供 owner/target/GUARDLOCK 使用；`test_coop_guardian` 全 PASS（LEAD-13 关闭）。`beams_frame` 无条件调用 `beam_copies_quiet`，修复伙伴离开（rav_n==0）后冻结 GuardianBeamCannon 不解冻。上游 v0.6.9.6 — #146 仅换甲外观（无 Pack）RSTB/加载崩溃修复（build_overlay.py）与伙伴端装甲 puppets（`partner_look()`）；OVERLAY_VERSION `2026-12-21-lookrstb`。
- **21:41 追加（§83）**：OBJBODYRELINK — 神龛石球表被清空重填导致反复 claim 1/抖动：`objects.inc` 新增 `obj_body_relink`，活 actor 换刚体时保留 Obj 条目的 owner/gen/opid。未实机。
- **21:27 追加（§82）**：PLAYERROD — 玩家法杖火球/冰/雷弹队友端同步（`shots.inc` 跟踪+`CoopShotView` 新 kind+`build_overlay.py` 三个球体 puppet；`OVERLAY_VERSION` → `2026-12-21-rodview`，下次启动重建一次 overlay）。未实机。
- **20:27 追加（§81.7）**：ACQRETRY（客人 grant 失败 500ms 重试队列，防满队列丢奖励）与 STORYMATRIX（`story_ev` 先校验长度再取相机矩阵）。未实机。
- **20:21 追加（§81.6）**：LYNELDORMANT：客人存档把某地图敌人记为已死，但对方 fresh 且 `COOP_ENEMY_LOADED` 时，不再广播该死亡（避免杀掉房主活 Lynel），并清掉本机过期死亡 flag；无对方加载时原逻辑。未实机。
- **20:11 追加（§81.5）**：AVPUPDROP：`avatar_frame` 删除 avatar 的各分支调用 `avatar_puppets_release`，同帧清掉 armor/gear/held/quiver/nock/glidefx/pouch puppets（队友传送离开后残留抽搐躯体）。未实机。
- **19:55 追加（§81）**：TPSWIMGUARD（游泳/攀爬/下落/滑翔时拒绝传送队友，防遁地卡游泳）与 COOKPOTGUARD（hash=0 木柴事件不匹配 Item_CookSet；烹饪锅不被远端 out 熄灭）。未实机；LEAD-23/24 仍开放。
- **已验证（自动化）**：完整构建 exit 0；18 网络模式（含 `multi-farhost`）`NET_ALL_OK=1`；crate 0；9 个独立测试 downed/downed_die/multi/beast/yiga_reload/shrine_korok/share_idempotency/orbcatch/guardian 全部 EXIT=0。
- **未实机（高优先）**：仅换甲外观装备不崩与伙伴装甲 puppet（上游注明未在真实会话看到渲染）；Guardian 炮塔解冻与 aim/busy 拆分；WOODFIX 木柴/营火；LEAD-24 食材材料手持走远（需用户补充哪侧屏幕/能否移动）；对象 >120 m；WILDORIGIN 3–4 人交替捕捉；SAVEGUARD-2 保存延迟；FARARROW-HEAD；LEAD-23 法杖火球（未修，需游戏内验证）。全员需同一 fork 0.6.9.6 SHA。
- **交付包**：`E:\作业\交付\SavageWind-Coop-0.6.9.6-合并版\` 与同名 zip（含当前 exe、manifest、`SavageWind-Coop-0.6.9.6.zip`、文档、`01-先看这里.txt`）。


## 2026-12-21 02:41 · 上一状态快照（已过期，以最新一节为准）

- **分支/版本**：`codex/coop-contact`；v0.6.9.5（merge `495ba57`）+ WOODFIX/HELD2/HELDMATCH + WILDORIGIN/STORYOLDEST + SAVEGUARD-2 + FARARROW-HEAD；提交见 `git log -1`。
- **当前可运行构建**：`build/coop-dist/Co-op/savagewind.exe` SHA-256 **`41cef75e3fb8492f17df48196b8ed19b7598dd82f5c1277d20e0abed3d5e45e8`**（0.6.9.5 / protocol 128）。已安装到本机 Co-op 目录（旧文件备份 `.prev-fh`）；**运行中的进程 33124 仍为 22:09 启动的 `67bc3c08…`，需完整重启才生效。**
- **本轮（§78）**：FARARROW-HEAD — 头顶箭头视锥判定去掉 actor 要求，修 `ARROWONSCREEN=0` + `coop_arrow_head=1` 时屏幕内无 actor 远距队友无箭头；新增 contact 断言。
- **已验证（自动化）**：完整构建 exit 0；18 网络模式（含 `multi-farhost`）`NET_ALL_OK=1`；crate 0；独立测试 downed/downed_die/multi/beast/yiga_reload/shrine_korok/share_idempotency/orbcatch EXIT=0；**`test_coop_guardian` 仍失败于 line 304**（LEAD-13，未改断言/行为）。
- **未实机（高优先）**：WOODFIX 木柴/营火两端可见；LEAD-24 食材材料手持走远（需用户补充哪侧屏幕/能否移动）；对象 >120 m 同步；3–4 人 WILDORIGIN 交替捕捉；SAVEGUARD-2 保存期间延迟；FARARROW-HEAD 箭头显示；LEAD-23 法杖火球（未修，ELink 球 set 无触发键，需游戏内验证 puppet 或原生 Bullet）。全员需同一 fork 0.6.9.5 SHA。
- **交付包**：`E:\作业\交付\SavageWind-Coop-0.6.9.5-合并版\` 与同名 zip（含当前 exe、manifest、`SavageWind-Coop-0.6.9.5.zip`、文档、`01-先看这里.txt`）。


## 2026-12-21 02:32 · 上一状态快照（已过期，以最新一节为准）

- **分支/版本**：`codex/coop-contact`；v0.6.9.5（merge `495ba57`）+ WOODFIX/HELD2/HELDMATCH + WILDORIGIN/STORYOLDEST + SAVEGUARD-2；提交见 `git log -1`。
- **当前可运行构建**：`build/coop-dist/Co-op/savagewind.exe` SHA-256 **`9c5a45d0ae59a56b4d23d2f6912a5698205efbd70e7614852b8bd20498e481cd`**（0.6.9.5 / protocol 128）。已安装到本机 Co-op 目录（旧文件备份 `.prev-sg2`）；**运行中的进程 33124 仍为 22:09 启动的 `67bc3c08…`，需完整重启才生效。**
- **本轮（§77）**：SAVEGUARD-2 — `ownplayed_frame`/`tower_late_frame`/`towerterm_frame`/`questbusy_frame`/`shrine_door_check_frame`/`plateau_frame` 在 `coop_save_busy()` 时等待，保存期间不再直接写 GDT（保留待写状态）；测试新增 `test_a7_save_busy_defers_gate_writes`。
- **已验证（自动化）**：完整构建 exit 0；18 网络模式（含 `multi-farhost`）`NET_ALL_OK=1`；crate 0；独立测试 downed/downed_die/multi/beast/yiga_reload/shrine_korok/share_idempotency/orbcatch EXIT=0；**`test_coop_guardian` 仍失败于 line 304**（LEAD-13，未改断言/行为）。
- **未实机（高优先）**：WOODFIX 木柴/营火两端可见；LEAD-24 食材材料手持走远（需用户补充哪侧屏幕/能否移动）；对象 >120 m 同步；3–4 人 WILDORIGIN 交替捕捉；SAVEGUARD-2 保存期间延迟；LEAD-23 法杖火球（未修，ELink 球 set 无触发键，需游戏内验证 puppet 或原生 Bullet）。全员需同一 fork 0.6.9.5 SHA。
- **交付包**：`E:\作业\交付\SavageWind-Coop-0.6.9.5-合并版\` 与同名 zip（含当前 exe、manifest、`SavageWind-Coop-0.6.9.5.zip`、文档、`01-先看这里.txt`）。


## 2026-12-21 02:19 · 上一状态快照（已过期，以最新一节为准）

- **分支/版本**：`codex/coop-contact`；v0.6.9.5（merge `495ba57`）+ 本轮 WILDORIGIN/STORYOLDEST；提交见 `git log -1`。
- **当前可运行构建**：`build/coop-dist/Co-op/savagewind.exe` SHA-256 **`cb26c5c4ba6450c8a0dc36e9ca08484e48842b42c454f7e18c15bda6692f756a`**（0.6.9.5 / protocol 128；含 AUDIT-695/MENUDROP2/WOODFIX/HELDMATCH/HELD2 + WILDORIGIN/STORYOLDEST）。已安装到本机 Co-op 目录（旧文件备份 `.prev-wild`）；**运行中的进程 33124 仍为 22:09 启动的 `67bc3c08…`，需完整重启才生效。**
- **本轮（§76）**：WILDORIGIN — host 为每个 guest origin 单独保存上一轮 wildlife roster/时间，修复 3–4 人交替 poll 导致 caught 删除与 CATCHONE 竞速失效；`wild_prev_ok` 统一 token+4 s 校验。STORYOLDEST — story pending/ACK 满队淘汰最旧而非固定 slot 0。
- **已验证（自动化）**：完整构建 exit 0；18 网络模式（含 `multi-farhost`）`NET_ALL_OK=1`；crate 0；独立测试 downed/downed_die/multi/beast/yiga_reload/shrine_korok/share_idempotency/orbcatch EXIT=0；**`test_coop_guardian` 仍失败于 line 304**（LEAD-13，未改断言/行为）；新增 contact PASS wildlife/story。
- **未实机（高优先）**：木柴/营火两端可见（WOODFIX）；食材材料手持走远（LEAD-24，尚需用户说明哪侧屏幕/能否移动）；对象 >120 m 同步；3–4 人 wildlife 交替捕捉；story 满队淘汰；LEAD-23 法杖火球（未修，ELink 球 set 无触发键，需游戏内验证 puppet 或原生 Bullet）。全员需同一 fork 0.6.9.5 SHA。
- **交付包**：`E:\作业\交付\SavageWind-Coop-0.6.9.5-合并版\` 与同名 zip（含当前 exe、manifest、`SavageWind-Coop-0.6.9.5.zip`、文档、`01-先看这里.txt`）。


## 2026-12-21 02:05 · 上一状态快照（已过期，以最新一节为准）

- **分支/版本**：`codex/coop-contact`；v0.6.9.5（merge `495ba57`）+ WOODFIX/HELD2/HELDMATCH；当前构建见下方 hash；后续文档提交见 `git log -1`。
- **当前可运行构建**：`build/coop-dist/Co-op/savagewind.exe` SHA-256 **`d087406892708838ae4b63ab341748531e62400553598550de76c9e29e523805`**（0.6.9.5 / protocol 128；= v0.6.9.5 + AUDIT-695 + MENUDROP2 + 本轮 WOODFIX/HELD2/HELDMATCH）。已安装到本机 Co-op 目录（旧文件备份 `.prev-woodfix`）；**正在运行的进程 33124（22:09 启动的 `67bc3c08…`）仍加载旧代码，需完整退出重开才生效。**
- **本轮修复（§75）**：WOODFIX — 木柴包/营火：`fire_seen` 刷新移动后坐标；hash=0 事件仅同状态 <0.2 m 合并；`fire_match` 排除已占用并优先未点燃 `Obj_FireWoodBundle`；`FireWoodFromBundle` 首次发现不设 5 s 入区门槛；0.5 s 无匹配时 `spawn_now("FireWoodFromBundle")` + 化学点燃（≤4 次重试，失败清理）；`drops_frame` 离世重置背包基线（消同区读档假丢包）。HELDMATCH — `held_items_frame` 按物品名复用 puppet、不再按 slot 下标；取不到 avatar 骨骼时删除 puppet 不留旧矩阵。HELD2 — `obj_near_players` 移除 MainField 120 m 过滤，持物者走远后同区玩家继续同步，避免 `together=false` 冻结副本；`obj_player_pos` 回退 `me`。
- **未解（LEAD-24 / §75.3）**：用户 01:45 澄清“手持食材等材料后走远，材料留在原地浮空、人物保持手持动作（炸弹/装备正常）”——材料 Hold 直接机制尚未在对端复现证实；本段只加固了 puppet 槽序与 >120 m 对象门控。需要实机时说明哪一侧屏幕、持有者能否移动，并开启 `SAVAGEWIND_COOP_LOOKLOG=1` 抓 `look: holding`。
- **已验证（自动化）**：完整构建 exit 0（1 条既有 warning `objects.inc:1511 unused 'near_margin'`）；18 网络模式（含 `multi-farhost`）`NET_ALL_OK=1`；crate 0；独立测试 downed/downed_die/multi/beast/yiga_reload/shrine_korok/share_idempotency/orbcatch EXIT=0；**`test_coop_guardian` 仍失败于 line 304**（LEAD-13，未改断言/行为）。
- **尚未验证（必须实机）**：木柴包/营火两端可见（>120 m、相邻多包 <1 m、点燃后生成火堆）、食材材料手持走远、对象 >120 m 跟随；以及 LEAD-20/21/22 历史项。全员需同一 fork 0.6.9.5 SHA，重启新 exe。
- **交付包**：`E:\作业\交付\SavageWind-Coop-0.6.9.5-合并版\` 与同名 zip（同步 exe、manifest、`SavageWind-Coop-0.6.9.5.zip`、文档、`01-先看这里.txt`）。
- **排查与提交规范**：每项改动构建、18 网络模式 + crate、安装、更新文档、双分支提交推送、同步交付包；未验证项保持“待实机”。异常先 `tools\collect_coop_logs.ps1`。


## 2026-12-21 00:26 · 上一状态快照（已过期，以最新一节为准）

- **分支/版本**：`codex/coop-contact`；在 v0.6.9.5（merge `495ba57`，应用 0.6.9.5 / protocol 128）基础上追加 MENUDROP2；后续文档提交见 `git log -1`。
- **当前可运行构建**：`build/coop-dist/Co-op/savagewind.exe` SHA-256 **`92c6b526ab3a12ea44726d00f9fca1614f91a631c3e7e83ee0dfafda857f686c`**（0.6.9.5 / protocol 128；= v0.6.9.5 + 武器轮盘假掉落修复 MENUDROP2）。已热替换到本机 Co-op 目录（旧 exe 备份 `.prev-menudrop2`）；**正在运行的进程 33124（22:09 启动的 `67bc3c08…`）仍加载旧代码，需完整退出重开才生效。**
- **本轮修复（§74）**：MENUDROP2 — 打开武器轮盘时游戏把手持武器 actor 摆到离 Link 0.7 m / 离骨骼 0.61 m，旧 `menu_seen` 门限（0.7 m / 0.6 m）把它误判为菜单掉落并广播（活日志 `:21753`、`:22936`，随后 `:21808 never left the pouch: not a drop`、`:21809`/`:23166 vanished here`），队友屏幕出现被丢出的假武器再消失。修复：`drops_menu_watch` 在武器轮盘位 `pause_state & 0x04` 时不扫描；新增 `drop_menu_shape_ok`（水平 >=1.2 m、骨骼 >=1.0 m/0.8 m）替代旧门限，真实菜单掉落 1.6–3.5 m 保留。详见 §74.2。
- **未修（LEAD-23 / §74.3）**：陨石杖火球在队友端看不到。原因已定位：玩家法杖弹丸 `FireRodLv2Fire` 等为无模型 Bullet（elink `FlameBallLv2`），`shots.inc` 只跟敌方弹丸且 fire/ice/shock 的 `shot_view_kind` 为 `COOP_SHOTV_NONE`，`arrows.inc` 只管弓箭；无发送/显示路径。为避免未验证的 bullet 生成带来重复伤害/崩溃，先隔离验证原生 spawn 与 AI-off 显示，再做同步事件。
- **已验证（自动化）**：完整构建 exit 0（无 error）；18 网络模式（含 `multi-farhost`）`NET_ALL_OK=1`；`test_coop_crate` `CRATE=0`；contact 新增 `PASS drops: weapon-wheel pose and real menu-drop shapes separated`；**`test_coop_guardian` 仍失败于 line 304**（LEAD-13，既有 550ms recovery 契约，未改断言/行为）。
- **尚未验证（必须实机）**：重启到新构建后在武器轮盘/切武器时队友端不再出现假武器；火球仍未修；以及 LEAD-20/21/22 的历史实机项。全员需同一 0.6.9.5 fork SHA（protocol 128 本身与上游相同，但本 fork 使用上游忽略的事件 56–64 等）。
- **排查与提交规范**：每项改动构建、跑网络模式 + crate、安装、更新文档、提交推送、同步交付包；未验证项保持“待实机”。异常先 `tools\collect_coop_logs.ps1` 保全各端日志。交付目录 `E:\作业\交付\SavageWind-Coop-0.6.9.5-合并版\` / `SavageWind-Coop-0.6.9.5-合并版.zip`。


## 2026-12-20 22:02 · 上一状态快照（已过期，以最新一节为准）

- **分支/版本**：`codex/coop-contact`；已合入 `upstream/main` `7f31bd9..64458a9`（**v0.6.9.5**，`f3823dd`，protocol **128**），merge commit **`495ba57`**；本轮后续文档提交见 `git log -1`。保留上游作者血缘与 fork 的 NPCMULTI/per-origin reward/WORLDPEND/物理/流量优化。
- **当前可运行构建**：`build/coop-dist/Co-op/savagewind.exe` SHA-256 **`67bc3c0848547d7737322df9078bcfc1a074f66ed352b8d3510e669b041ab396`**（0.6.9.5，protocol 128；= v0.6.9.4/AUDIT-694 + v0.6.9.5 FARSHARE/FARARROW + AUDIT-695），已安装到本机 Co-op 目录（备份 `.prev-v695`）。旧版本 `91abc0f2…`（0.6.9.4/AUDIT-694）已被取代。已推送到 origin/main 与 origin/codex/coop-contact（以实际 push 回执为准）。
- **本轮修复摘要**：上游 #145 FARSHARE/FARARROW 合并；AUDIT-695 修复 P0 `stage_limit` 截断 g 已加载条目、P1 guest run-time spawn 被 host-local fresh 挤出、P2 `relay_owner` 无 ready view 无 owner、FARARROW stale rav 去重。详见 `docs/contact-decisions.md §73`；残余风险 LEAD-22。
- **已验证（自动化）**：完整构建 exit 0（无 error）；网络测试 18 模式（新增 `multi-farhost`，含 13/16 foes、local-known 16/16、spawn 优先、not-ready 回退）`NET_ALL_OK=1`；`test_coop_crate` PASS；独立测试 downed/downed_die/multi/beast/yiga_reload/shrine_korok/share_idempotency/orbcatch PASS；**`test_coop_guardian` 仍失败于 line 304**（LEAD-13，既有 550ms recovery 契约差异，未改断言/行为）。
- **尚未验证（必须实机）**：3–4 人远距同打敌人（host 在村庄/营地、13+ 敌人、host 曾打后离开、分处不同神兽、guest 多敌人）；FARARROW 远距箭头（`SAVAGEWIND_COOP_FARARROW=0` 回退）；FARSHARE=0 回退；NETSAVE2 流量对照；GUARDIANPICK/ORBCATCH/SAVEGUARD 等旧 LEAD 项。需所有玩家同一 0.6.9.5 fork 构建（SHA 一致）并完整退出重开。
- **排查与提交规范**：每项改动构建、跑网络模式 + crate、安装、更新文档、提交推送、同步交付包；未验证项保持“待实机”。异常先 `tools\collect_coop_logs.ps1` 保全各端日志；`test_coop_guardian` 已知失败不得说成全绿。交付目录/外包已改名为 `E:\作业\交付\SavageWind-Coop-0.6.9.5-合并版\` 与 `SavageWind-Coop-0.6.9.5-合并版.zip`（与版本一致）。


## 2026-12-20 13:45 · 上一状态快照（已过期，以最新一节为准）

- **分支/HEAD**：`codex/coop-contact`；在上游 v0.6.9.3/v0.6.9.4 合并（merge `7c19bd8`、docs `3de5307`）之上，本轮为合并后深度审计修复（AUDIT-694，§72）；已推送 origin/main 与 origin/codex/coop-contact。
- **当前可运行构建**：`build/coop-dist/Co-op/savagewind.exe` SHA-256 `91abc0f203221a1ca63a41a8695407791bd0605bd1762aa8c7a447c3bcb742c1`（**0.6.9.4 / protocol 128**；= v0.6.9.4 合并 + 本轮审计修复）。已安装本机 Co-op 目录；旧进程需完全退出重开才生效；全员同 SHA。
- **本轮审计修复（§72）**：①`acq_send` 卢比双发（grant 钱包碎片 + 上游 EV_ITEM 循环）→ 删循环（共享卢比不再翻倍）；②GUARDIANPICK 默认 ON 与上游“NOT WORKING YET”注释矛盾 → 改 opt-in（`SAVAGEWIND_COOP_GUARDIANPICK=1`），默认 GUARDIANAIM；③multi 休眠重置漏存 `gearsnd_h/actsnd_h` → 补保存恢复；④`progress_room_reset` 补 `orbcatch_reset()`/`session_beast_loc`/`menu_share_q`；⑤BEASTLATE 支持多神兽同时 catch-up + `Location_Remains<Beast>`；⑥`world_pend_frame`/`orb_wait`/`korok_hold_frame` 加 `coop_save_busy()` 等待；⑦事件 63 编译期断言、RUPEE pad 校验。
- **已验证（离线）**：build exit 0；17 网络模式 PASS；crate PASS；`test_coop_downed/downed_die/multi/beast/yiga_reload/shrine_korok/share_idempotency/orbcatch` PASS（新增 A5、A6、test_beast_late_two_beasts）。`test_coop_guardian.c:304` 仍因既有 LEAD-13 失败（未改契约）。
- **未改/已知边界**：bmod 节点池默认关（park/重建仍会丢节点，残余 HLE 泄漏，LEAD-21）；multi worker TOCTOU；protocol 128 与上游相同但 fork 事件 56–63 上游不识别（全员同 fork SHA）；同房间读档/换存档不触发 progress_room_reset；ORBNAME=0 时 ORBCATCH 双发的上游同源边缘；Appear_PGanon RECON 无效重试（日志噪声）。以上均未实机。
- **交付包**：`E:\作业\交付\SavageWind-Coop-0.6.9.1-合并版\` 与同名 zip（本轮同步；内含 0.6.9.4 exe/manifest/全包/文档/`01-先看这里.txt`）。
- **排查与提交规范**：先读 `docs/contact-decisions.md`（最新 §72）、`docs/USER-FEEDBACK.md`、`FIXES-PROGRESS.md`、`WORK-SUMMARY.md`、`OPEN-LEADS.md`（LEAD-18/19/20/21）；异常先 `tools\collect_coop_logs.ps1`；不清楚的根因保持“假设/待验证”。

## 2026-12-20 12:45 · 上一状态快照（已过期，以最新一节为准）

- **分支/HEAD**：`codex/coop-contact`；本轮将上游 **v0.6.9.3 / v0.6.9.4**（`7f31bd9..64458a9`，tag v0.6.9.4，protocol 128）以 `merge --no-ff` 合入，合并提交 **7c19bd8**（保留 Jaumjvrs/6576576/kdsirius 提交血缘）；已推送 origin/main 与 origin/codex/coop-contact。
- **当前可运行构建**：`build/coop-dist/Co-op/savagewind.exe` SHA-256 `2c8f4bec9f1d000eefa3a3bdf61c79b61e3a4986a04c041ad194c26980e8c9e2`（**0.6.9.4**，protocol 128；= 上游 v0.6.9.4 + 本 fork 的 VAHICE/VAHWATER2、GANDAMAGE/SHCEND、NPC/Magnesis 加固、NETSAVE/NETSAVE2、per-origin reward_route/STORYGUARD/BEASTLATE/NPCMULTI/RECON 等）。已安装到本机 Co-op 目录并同步启动器；**运行中的旧进程必须完全退出重开才生效**；所有玩家需同版本同 SHA。
- **交付包**：`E:\作业\交付\SavageWind-Coop-0.6.9.1-合并版\` 与同名 zip（目录名沿用；内含 0.6.9.4 的 exe/manifest/全包/文档/`01-先看这里.txt`）。
- **本轮修复摘要**（详见 `docs/contact-decisions.md §71` 与 `FIXES-PROGRESS.md`）：
  - 上游 #125（3+ 玩家每帧 HLE 泄漏/worker/relay 竞态）、#114（神兽地图点/旅行点对队友公布，不依赖 Shared progression；死亡 reload 恢复）、#124（3 人/shared cutscenes off/被拒重试的 Blight Boss 缺失与黑屏）、#126（SAVEGUARD 保存中延后 co-op GDT 写入）、#72（神社计数仅本体 120 个、出神龛立即修复，solo 也修）、#144/#31（奖励幂等、CompleteTreasure/Clear 宝珠归属、CHESTOWNFLAG、菜单事件去重、ORBCATCH 补发漏宝珠）、Yiga reveal 删除保护。
  - 冲突适配保留 fork：per-origin `reward_route()`（新增 `clear_done`；不引入全局 peer_clear/peer_ev）、STORYGUARD（+上游 solo 检查 oe）、BEASTLATE（host 在 MainField 也能向神兽内晚到队友发 11 类进度，与上游 #114/#124 合并）、NPCMULTI、动态 PROTOCOL 检测与启动器文件；multi.inc MULTI_SWAP 取并集，休眠重置采用上游 bmod_release+保留 HLE 句柄。
  - 额外修复：fork 事件号 58 冲突（KILL_QUERY=58 vs RUPEE_SHARE=58）→ `COOP_EV_RUPEE_SHARE=63`（60=PLATEAU、61=STRIKE、62=FLIGHT；RUPEE_SHARE 默认关）。
  - 上游新测试适配 fork 桩：beast/shrine_korok 去掉重复 `EvWorld` typedef；share_idempotency 补 fork gate 依赖 stub 且 grant stub 记录 EV_WORLD/EV_ITEM。
- **已验证（自动化，仅离线）**：`Co-op/build_coop.sh` exit 0（0.6.9.4 / protocol 128，无 error）；17 网络模式全 PASS、`test_coop_crate` PASS；上游新增 `test_coop_downed`、`test_coop_downed_die`、`test_coop_multi`、`test_coop_beast`、`test_coop_yiga_reload`、`test_coop_shrine_korok`、`test_coop_share_idempotency`、`test_coop_orbcatch` 全 PASS。
- **已知失败（既有问题，未掩盖）**：`tests/test_coop_guardian.c` 第 304 行 `assert(!beam_guardian_aiming(1001u))` 失败——本 fork `beam_shot_send` 设 `foe->beam_launch_ns=now` 保留 550ms beam recovery 锁，上游测试期望发射后立即释放（LEAD-13）；本轮未改行为、未改断言。
- **尚未验证（必须实机）**：3+ 玩家长时间稳定性（#125 HLE 泄漏/relay 锁）、神兽地图点/加入/Boss 重现（#114/#124）、Yiga、保存保护（#126）、神社计数/修复（#72）、奖励幂等/宝珠补发及 ORBCATCH（#144/#31）；本轮全部仅离线验证，无多人回归无 FRP 实测（LEAD-20，以及历史 LEAD-13/15/16/17/18/19）。
- **排查与提交规范**：先读 `docs/contact-decisions.md`（最新 §71）、`docs/USER-FEEDBACK.md`、`FIXES-PROGRESS.md`、`WORK-SUMMARY.md`、`OPEN-LEADS.md`；每项改动构建、跑 17 模式 + crate + 上游 CI 测试、安装、更新文档、提交推送、同步交付包；不清楚的根因保持“假设/待验证”；异常先 `tools\collect_coop_logs.ps1` 收集双端日志。

## 2026-12-19 12:55 · 上一状态快照（已过期，以最新一节为准）

- **分支/HEAD**：`codex/coop-contact`；本轮把上游 **v0.6.9.2**（`7f31bd9`，tag v0.6.9.2，protocol 128）以 `merge --no-ff` 合入（保留上游作者/Jaumjvrs 血缘），并叠加本 fork 的 NPCMULTI、per-origin 奖励路由、NETSAVE/NETSAVE2；已推送 origin/main 与 origin/codex/coop-contact（合并提交 **a6223fd**）。
- **当前可运行构建**：`build/coop-dist/Co-op/savagewind.exe` SHA-256 `2a20c89087f6e97373a73d3af64ffd8f39cba429b404507ecdbd0a4dc47b2660`（**0.6.9.2**，protocol 128；= 上游 v0.6.9.2 + 00:03 GANDAMAGE/SHCEND + 00:45 NPC TTL/发送/迟滞/平滑/每帧写位姿 + 磁力 MAGPROX/obj_active_keep/MAGSEND + 23:45 VAHICE/VAHWATER2 + 04:03 NETSAVE 首版 + 本轮 **NETSAVE2 整树比较/NETSAVE=0 回退**）。已安装到本机 Co-op 目录并同步启动器；**运行中的旧进程需完全退出重开才生效**；朋友也需换 0.6.9.2 同 SHA 构建。
- **交付包**：`E:\作业\交付\SavageWind-Coop-0.6.9.1-合并版\` 与同名 zip（名称沿用旧目录，内含 0.6.9.2 的 exe/manifest/全包/文档；已同步 `01-先看这里.txt`）。
- **本轮内容**：
  1. 上游 v0.6.9.2 经验与修复：AVAIMPOS（avatar `+0x430` 感知位置）、GUARDIANPICK（Guardian_A 改瞄更近玩家，**注释自述未完全工作但默认 on，LEAD-19 待实机**）、ORBNAME（CompleteTreasure 先于 Clear 时灵魂球归属）、ANIMALNEAR（运行时动物复制 45m）、ROADNEAR/road_retry/ROADRIDER（商旅保活、5s 重试、无马骑手不发）、HORSEMINE（只认本 session 实骑过的马）。冲突适配见 `docs/contact-decisions.md §70.1`；经验见 §70.2。
  2. NETSAVE2（回应 `尽量不破坏联机体验`）：AS 树改为整 `CoopAsTree` memcmp，任何字段（输入/fx/eat/charge/champ 等）变化仍 20Hz 发，仅 as/seq 触发 ASFLUSH urgent；发送后按整 payload 相等清 dirty；修 extra guest tree 误依赖主 session；新增 `SAVAGEWIND_COOP_NETSAVE=0` 恢复旧 pace。流量预期收窄：整树不变 ~34KB/s，移动/战斗 ~58KB/s（旧 ~82KB/s，不含对象）；未实测。
- **已验证（自动化）**：`Co-op/build_coop.sh` exit 0（0.6.9.2, protocol 128）；`tests/test_coop_net.c` 17 模式全 PASS（含 `PASS net budget` 与上游 beam/combat 合成断言）；`tests/test_coop_crate.c` PASS。
- **尚未验证（必须实机）**：GuardianPick 是否真的瞄准并射中 avatar（上游函数注释与 changelog 冲突，LEAD-19）；AVAIMPOS 感知位置；神庙 simultaneous 的灵魂球恰好一份；商旅/动物复制半径、5s 重试与骑手成对；玩家马归属；NETSAVE/NETSAVE2 真实流量下降与体验（树在移动时维持 20Hz）；以及既有 LEAD-16/17/18 等。需三端同 SHA 日志对比。
- **排查与提交规范**：先读 `docs/contact-decisions.md`（最新 §70）、`docs/USER-FEEDBACK.md`、`FIXES-PROGRESS.md`、`WORK-SUMMARY.md`；每项改动构建、跑 17 模式 + crate 单测、安装、更新文档、提交推送、同步交付包；不清楚的根因必须保留为“假设/待验证”；**公开记录不写服务器地址、端口、房间码、代理名等私有信息**。日志用 `python tools/analyze_coop_log.py "<play>/savagewind.log"` 汇总；异常后先 `collect_coop_logs.ps1`（多端）。

## 2026-12-18 08:42 · 上一状态快照（已过期，以最新一节为准）

- **分支**：`codex/coop-contact`，当前 HEAD 合并提交 `42acfb9`（已合入上游 v0.6.9.1 / protocol 128），`origin/main` 与 `origin/codex/coop-contact` 均已同步。
- **当前可运行构建**：`build/coop-dist/Co-op/savagewind.exe` SHA-256 `28b95feb3527c61d7acbc8c0db4008eab4c80338ed134c8d78cd15da1b551c2d`（0.6.9.1，protocol 128）。已安装到本机 `E:\Games\The Legend of Zelda Breath of the Wild v0.7.0\Co-op`（保留 `play`/`local`/根目录 `mods`，旧文件备份在 `Co-op.bak-files-20261218`）。
- **交付包**：`E:\作业\交付\SavageWind-Coop-0.6.9.1-合并版.zip`（含 `savagewind.exe`、`SavageWind-Coop-0.6.9.zip`、`manifest.json`、`01-先看这里.txt`、`OPEN-LEADS.md`、`LOCAL-COOP-TEST.md`、`analyze_coop_log.py`、`collect_coop_logs.ps1`、`USER-FEEDBACK.md`、`contact-decisions.md`、`FIXES-PROGRESS.md`、`WORK-SUMMARY.md`）。朋友更新时必须用同一 0.6.9/protocol 128 构建，保留各自 `play`/`local`。
- **已验证（自动化）**：`Co-op/build_coop.sh` exit 0；`tests/test_coop_net.c` 17 模式（contact flow multi-handover multi-objects rejoin multi multi-guest multi-world multi-world-guest multi-target multi-target-guest multi-dish multi-dish-guest multi-objects-guest events sim sync）；`tests/test_coop_crate.c` 通过。命令见 `docs/LOCAL-COOP-TEST.md`。
- **尚未验证（必须实机）**：所有近期修复都只有代码审查/合成测试证据，**没有用当前构建完成真实 2–4 人联机回归**。优先按 `docs/USER-FEEDBACK.md` 的 #1–#5 实测：Lynel 过场/owner 抖动/原地跑步与崩溃；4 人 Magnesis/对象可见性；怪物/动物（fauna/wildlife/horse）；TBox 打爆→卢比落地→对方拾取；换房/重读后的 SESSIONKILLS/RECON；Linkle 卓拉服崩溃（capstone 指向 HLE `operator new(0x18)` 未判空，LOOKSCRASH2 仅收窄纹理绑定未验证）；读档 0xC0000409 崩溃仍缺新日志。
- **待解线索清单**：统一维护在 [`OPEN-LEADS.md`](OPEN-LEADS.md)（每条 `LEAD-XX` 记录状态、证据/假设、影响、下一步验证/修复、代码入口、相关提交）。接手前先看该文件，修复/验证完成后更新状态并提交；已解决项必须写证据，不能只删条目。
- **排查与提交规范**：先读 `docs/contact-decisions.md`（§50–§56 为最近修复），改前看 `docs/USER-FEEDBACK.md`、`FIXES-PROGRESS.md`、`WORK-SUMMARY.md`；每项改动构建、跑 17 模式 + crate 单测、安装、更新文档、提交推送、同步交付包；不清楚的根因必须保留为“假设/待验证”，不要凭直觉宣称修复。日志用 `python tools/analyze_coop_log.py "E:\Games\...\Co-op\play\savagewind.log"` 汇总。


## 2026-12-17 · Contact Battle 接手入口

当前工作线为 origin/codex/coop-contact，已推送的程序基线为 f615e83；本地另含 NPCMULTI 修复提交 c1f20a6（2026-12-17，未推送，见 [技术决策 §08](docs/contact-decisions.md)），构建 exe SHA-256 `9f8d8888…`。先执行 git status -sb 和 git log --first-parent -12 --oneline 检查后续变化。下方 build 16 和旧分支状态仅供追溯。

优先阅读 [技术决策与待验证假设](docs/contact-decisions.md)，其中列出各项判断的证据、适用边界和验证办法。

1. 先看 [当前摘要](WORK-SUMMARY.md) 和 [构建台账](FIXES-PROGRESS.md)。[旧问题逐项回顾](docs/COOP-CONTACT-REVIEW.md) 涵盖动物、NPC、做饭、木筏、剧情、存档与旅行。[战斗验收](docs/contact-battle-067.md) 给出参数、限制和实机步骤。
2. 优先处理卡死、死亡循环和战斗物理。用户报告打鸡后原地走、房主退出后恢复，高空收伞在传送后恢复。这些是复现线索，尚无因果证明。取同一时段三端日志，检查过场退出、角色控制恢复、重载及房主离开。直连排查按用户要求暂缓。
3. 战斗排查按 runtime/coop 下 enemies_frame.inc → strike_runtime.inc / strike.inc → pvp.inc 或 shots.inc / arrows.inc → coop_net.c（位于 runtime）→ gate.inc 追踪。守护者另看 beams.inc 和 beam_watch.inc。交接时按区域、敌人哈希、来源、攻击序号、受击者和射弹 ID 对齐，禁止直接比较两台机器的本地时钟。
4. 下一轮重点测旧控制端延迟发包、同名连续攻击、队列满载和跨区重连。记录丢弃原因及原生扣血与补偿扣血的先后顺序。先复现再调整保护时间。未经实机确认的项目保持待验。

## 历史交接记录


> 面向：外部 AI/人工审查者（例如“丢给 GPT 检查”）。目标：让审查者在**不重做一遍摸索**的前提下，准确判断本次工作做了什么、为什么这么做、哪些已验证、哪些没验证、哪些需要重点挑刺。
> 仓库：`E:\肥鱼不乐园\SavageWind-Coop`（用户 fork，`origin` = `https://github.com/scarlet20252025-cloud/SavageWind-Coop`，`upstream` = `https://github.com/Jaumjvrs/SavageWind-Coop`）。
> 时间：2026-12-16；基于上游 **v0.6.6**（`e8d7cc6`）；当前分支 **`fix/coop-sync-0.6.6`**（HEAD `5b011ee`；2026-12-16 21:39 已推送到 origin 的 `fix/coop-sync-0.6.6` 与 `main`）。**接手继续优化请看 `TAKEOVER.md`**（完整接手包，含架构细节清单、WIP 快照、待办路线与操作命令）。
> **最新更新（21:30）**：已合入 GPT/Codex 审查后的 Motion 优化（`ef7d917` → cherry-pick `06bf1aa`：RECON 按请求者发送/`recon_transfer.inc`、远端 avatar 预测/`avatar_motion.inc`、`pending_routes.inc`、构建协议号修正、`tests/test_coop_sync.inc`）与中文 README（`02ca5ed`）；build 16 已部署（`savagewind.exe` SHA-256 `2da5c8fb…`）。**§4 中关于 RECON“全房广播、每个 guest 一份队列”的描述是 build 15 的旧实现；以 `git diff v0.6.6..HEAD` 与 `审查与验证.md` 为准。** 外部审查报告原文在 `E:\作业\交付\SavageWind-0.6.6-Motion\审查与验证.md`。

---

## 0. 先读什么（按顺序）

1. `HANDOVER.md`（本文件）—— 任务、约束、改动来源、审查重点。
2. `WORK-SUMMARY.md` —— 工作摘要（做了什么、构建/部署/交付/验证结论、已知 backlog）。
3. `VERIFICATION.md` —— 逐项校验记录（28 项 + V1–V7 + 0.6.5/0.6.6 整合 + 第 6 轮 + RECON 的设计/校验/未测项）。
4. `COOP-UNDERSTANDING.md` —— 对联机 mod 的架构理解/代码地图（理解改动前提）。
5. `FIXES-PROGRESS.md` —— 逐次构建台账（build 1–15，每次改了什么、SHA、验证结果）。
6. 代码：`git diff v0.6.6..HEAD`（见 §2 命令）。

---

## 1. 任务来源与必须遵守的约束

- 用户与朋友用 **Steam 联机 3 人**玩 Savage Wind（BOTW 的 PC 重编译 Native 版）+ Savage Wind Co-op（原 0.6.4，协议 126）。用户把上游 fork 了，要求分析并修复：3 人定时闪退（0xC0000409）、怪物物理/位置不同步、存档/地图可交互物状态不同步、物理/物品拾取不同步、角色头发被拉成长条飞出。
- 后续追加要求：校验改动是否合理（不能只靠推测）；合入上游 0.6.5、0.6.6；再做一轮激进同步优化；实现更先进的状态纠错架构；**最后把工作整理、写摘要和对 mod 的理解，准备交接给 GPT 检查**（即本文件）。
- 本工作的执行约束（审查时请按此判断是否合规）：
  - 不改上游 `main`；改动在 `fix/coop-sync-*` 分支；不改游戏本体/存档（部署只覆盖 `Co-op` 目录内文件，保留 `play`/`local`/`mods`）。
  - 每次改动：MSYS2 构建 → 单元测试 → 启动器冒烟 → 部署 → 记录到 `FIXES-PROGRESS.md`/`VERIFICATION.md`。
  - **协议线格式（126）不升版**：新增 RECON 事件 56/57 对旧版是“未知事件，静默忽略”；既有包结构不扩；对 `CoopEnemyPosePacket.pad8` 的语义改动见 §4。
  - 交付物按用户新要求放到 `E:\作业\交付\<中文名>\`（不放桌面；此前桌面旧交付已归档到 `E:\作业\交付\旷野之息-桌面整理归档\`）。
  - 环境变量开关保留（A/B、可回退），中文注释与台账。

---

## 2. 仓库状态、分支、如何看 diff

- 上游标签：`v0.6.4`=`f4a4e06`，`v0.6.5`=`ab8b7c6`，`v0.6.6`=`e8d7cc6`。
- `main` 已同步到 `5b011ee` 并推送到 origin（fork 创建时原为 `f4a4e06`）。
- `fix/coop-sync-0.6.4`（`f435ba1`）、`fix/coop-sync-0.6.5`（`55fc5bf`）是历史分支，最终按上游 rebase 到 `fix/coop-sync-0.6.6`。
- `fix/coop-sync-0.6.6` 提交（在 `v0.6.6` 之上）：
  - `9939195` 0.6.6 integration + sync round 6（WPREJOIN / EXTRAP / OBJANG）
  - `c7b4637` STORYMULTI
  - `44186d2` RECON（`recon_journal.inc`、新事件 56/57、`tests/test_recon.c`）
  - `fa93a29` 交接文档（WORK-SUMMARY/COOP-UNDERSTANDING/HANDOVER）
  - `02ca5ed` 中文 README（README.zh-CN.md）
  - `06bf1aa` Motion：GPT 审查优化（cherry-pick 自 `codex/coop-motion-replay` 的 `ef7d917`；`recon_transfer.inc`/`avatar_motion.inc`/`pending_routes.inc`/`test_coop_sync.inc`/build 协议号修正）
  - `ab1c8e6` 文档：Motion 整合记录与 build 16 摘要
- 查看代码差异（只含源码，不含文档）：
  ```
  git diff --stat v0.6.6..HEAD
  git diff v0.6.6..HEAD -- runtime/coop runtime/coop_net.c runtime/coop_steam.c tests Co-op
  ```
  `git show <commit>` 可逐提交看。
- 确认工作区干净：`git status --short`（应为空或仅未跟踪的临时文件；本仓库不提交 build/ 产物）。

---

## 3. 改动清单（**区分“上游自带”与“我们改的”**）

**基线**：`git diff v0.6.6..HEAD` 涉及约 25 个文件（`+1322/−159` 左右，随文档提交略增）。
- 上游 0.6.5/0.6.6 自带的改动（不是我们写的，不要算在修复头上）：`.inc` 里的 `footik.inc`、`wbinds`、`pouch`/`pouch_frame`、`astree STANCENS`、`world.inc mod_quests_add`、`build_overlay.py`（+388 行）、`launcher_common.ps1`、中文 i18n、`Co-op/CHANGELOG.md` 等。
- 我们的提交（`fix/coop-sync-0.6.6` 相对 `v0.6.6`）：
  - `runtime/coop.c`：`reloadsync_due`（RELOADSYNC 延时到 `local_in_world()`）。
  - `runtime/coop/avatar.inc`：`HAIRNECK` 仅 look>0（V1 修正后同时跳过 `HEADFIX`）；`HAIRJUMP` 瞬移重建头 puppet；`avatar_inputs_reset` 保留并清零 3 个 HLE 句柄；倒地 pid 用 `multi_in_pid()`。
  - `runtime/coop/multi.inc`：`MULTI_SWAP` 补 `hn`/`chemfx` 等 8 项（与上游 `wbinds`/`fik`/`pouch` 合并）；休眠清理保留 `hn` 节点、`chemfx` 句柄、`avl.glide_h/mg_h/mg_move_h`、`boltfx.h`。
  - `runtime/coop/gate.inc`：`WORLDPEND`（512、force 条目、重放日志抑制、已置丢弃、`world_pend_drop` 索引维护、失败重试 8 次）；`RECON` 的 host 记录/请求/快照发送/接收强制应用/`world_force_apply`；`SWJOIN` 辅助（switches）；`SESSION_FLAGS_MAX` 2048；`world_event_from` 分派 56/57；`recon_reply` 等。
  - `runtime/coop/world.inc`：`COOP_EV_WORLD_REPLAY 56`、`COOP_EV_WORLD_REQ 57`。
  - `runtime/coop/recon_journal.inc`（新文件）：RECON 日志纯数据逻辑（`ReconEntry`/`recon_upsert`/`recon_note_world`/`recon_note_item_o`/`recon_note_local`/`recon_on`）。
  - `runtime/coop/enemies.inc`：`ENEMY_FOLLOW_MAX_AGE` 3s、`enemy_frame_dt` 帧率无关/ glide 上限同步缩放、`rot_step` 朝向 nlerp、`EXTRAP` 估速前推、`heard_long` 常量；`enemies_frame.inc`：`animal_max` 公式、更新 `enemy_frame_dt`。
  - `runtime/coop/enemyrag.inc`：阈值 0.5/0.30；`erag_world_any`（任意世界玩家距离）。
  - `runtime/coop/objects.inc`：发现半径 120m、`OBJ_MAX` 320、`REJOINRECON`、`o->put` 帧 dt 修正、`OBJANG`（`obj_angvel_from`/`obj_rot_lead`、`struct Obj` 新字段）。
  - `runtime/coop/drops.inc`：`drop_any_peer_near`（发送条件任意同区世界玩家、树同样）；`DROPSHOLD`（`!here` 保留表）；`DROPRESHARE`（新/回归玩家重发我方 resting drop）；`drops_throw_hit` 遍历 `rav[]`、额外 guest 用 `send_event_to`。
  - `runtime/coop/switches.inc`：`together` 任意同区世界玩家；`SWJOIN`（任意区域 host 回放 hit 开关 on/off；`sw_hits_in` 8→`SW_MAX`；区域切换重置 `sw_was_together`）。
  - `runtime/coop/runes.inc`：`together` 任意同区世界玩家。
  - `runtime/coop/beast.inc`、`sharedinv.inc`：个别 partner-only 判定改任意世界玩家（beast catch-up together；圣祠 twin `sinv_twin_partner_here`）。
  - `runtime/coop/story.inc`：`peer` 改任意在世界的玩家；`STORYMULTI`（`wait_mask`、`story_hold(..., wait_mask)` 按 origin 收集 ACK、逐玩家死亡/消失处理）。
  - `runtime/coop/water.inc`：`WPREJOIN`（重聚 6s 窗口 host 重新认领 owner==0 的轮子与限时/延时开关；重置窗口/状态）。
  - `runtime/coop_net.c`：`RELAYACK`（take_events 目标/广播队列容量检查、回滚 `w->in_last`）；`LEFTRETURN`（left_session/left_addr/left_return_ok + unretire 前向声明与调用）；`EPOSEORIGIN`（pad8 作为 relay origin，接收端按 origin 分槽 `epose_rx_ns`/`epose_seq_in`，host 转发客机 pose 给其他 world guest）；`LOSTLOG`（guest 状态日志 host 需 5s 内有包）；`GUESTLOST`（send_local：10s 无 host 状态包→world=false、1s 探针；保留 have_peer/peer_session 自动恢复）；`RELAY_POS_NS` 1s→2.5s。
  - `runtime/coop_steam.c`：`SEND25` 按 peer 槽退避（250ms→2s）。
  - `Co-op/build_coop.sh`：复制 `launcher_common.ps1`/`setup_coop.ps1`/`armor_dye.py`/`look_clips.py`（官方 release zip 有、原构建脚本漏掉的文件）。
  - `tests/test_coop_net.c`：pad8 断言改为 `COOP_MAX_PLAYERS` 非法（EPOSEORIGIN 语义）。
  - `tests/test_recon.c`（新）：RECON 日志纯数据单测。
  - 文档：`FIXES-PROGRESS.md`、`VERIFICATION.md`、`WORK-SUMMARY.md`、`COOP-UNDERSTANDING.md`、`HANDOVER.md`（本文件）。

> 每项的具体“为什么/验证/回退”，见 `VERIFICATION.md` 与 `FIXES-PROGRESS.md`；**不要只看 diff 猜意图**。

---

## 4. 最容易误解的点（审查前请对照，避免误判）

1. **“3 人闪退的根因”**：用户提供了一份分析（`multi.inc` 的多玩家状态切换表 `MULTI_SWAP` 漏了 `hn` 静态变量），我们核实后确认：`hn` 是 `ragdoll.inc` 的 hairneck 骨节点状态；3 人时每个额外 avatar 每帧交换 context，`hn.actor/id` 不匹配 → `bmod_new_named` 每帧分配 5 个 `0x140` 字节的 HLE 节点（`SAVAGEWIND_COOP_BMODREUSE` 默认关，`bmod_release` 只清指针不回收），约 15–20 分钟耗尽 HLE 堆 → `0xC0000409`。修复不止加了 `X(hn)`，还补了 `chemfx` 等 6 个、以及休眠 context 清理时的 HLE 句柄保留。**不要以为只是“加一个字段”。**
2. **HAIRNECK（原版 Link）**：我们的改法是 `look==0`（原版 Link）时 **`HAIRNECK` 与 `HEADFIX` 两者都跳过**，直接复制身体矩阵给头 puppet（V1 修正前曾落入 `HEADFIX`，已修）。`look>0`（如 Linkle/Zelda）仍走 `HAIRNECK`（失败才 `HEADFIX`）。`SAVAGEWIND_COOP_HAIRNECK_LINK=1` 可恢复“原版 Link 也走旧链”做 A/B。**今天实测日志里的 `hairneck: 5 of 5 ...` 是 Linkle look（overlay look=1）下的正常行为，不是原版 Link 路径。**
3. **协议/兼容**：**`COOP_VERSION` 仍为 126**。RECON 事件 56/57 是新增类型，旧版在 `world_event_from` 无分支即忽略。既有包结构未变；**唯一改变既有字段语义的是 `CoopEnemyPosePacket.pad8`**：旧校验要求它为 0（padding），现在 0..7 表示 host 中继的 origin。2 人时 host 不会填非 0（不中继），旧客户端不受影响；3 人混用旧客户端时，旧客户端会丢弃 host 中继的他人 pose 包（旧版 `pad8!=0` 校验），但旧的 0.6.6 客户端本身在 3 人下本来就收不到这种包；新客户端之间正常。**这是有意的、有边界的兼容取舍，请在审查时确认你是否接受。**
4. **RECON 的能力边界（勿高估）**：
   - 只是 **host 侧、会话内、内存中** 的日志（上限 512 条，按 crc+flag 去重）；**不持久化**、**不是独立服务器**、**不覆盖所有子系统**（主要覆盖 `EV_WORLD`/`EV_ITEM` 正常的共享世界 flag+物品；不覆盖 drops/objects/switch/water，那些另有机制）。
   - 仅在 **guest 检测到世界玩家位图新增（加入/重连）** 时发一次 `WORLD_REQ`，host 收到才发快照；**没有周期性反熵摘要**（设计上依赖可靠事件通道不丢 + 重连拉取）。
   - 接收端 **强制应用（`world_force_apply`）绕过了 live 事件的距离/区域规则**，这是“late join 补齐世界状态”的有意语义；但若某 flag 在接收端不存在（缺 mod），`gdt_set_bool` 可能无效而 `peer_world_taken` 仍为 true → 后续 EV_ITEM 仍可能被尝试发放（边界情况，未验证）。
   - 条目里的物品是 **重放 `EV_ITEM`**（和原事件相同，即双方各得一份的共享物品语义），**不是只让拾取者拥有**；flag 已置则整条跳过，避免重复。
   - `recon_note_world`/`recon_note_item` 只在 host 上记录（host 看到/自身产生）；**先到 host 的日志是权威**；若 host 从未收到某事件（极端丢包/未连接），该条目不在日志。
   - **单测只测 `recon_journal.inc` 数据结构**（`tests/test_recon.c` 使用本地 stub 的 `EvWorld/EvItem/crc_of`），**网络发送/中继/接收/强制应用/加载排队/3 人** 都没单测；冒烟只是单人启动。**真实联机未验证**（见 §6）。
5. **`WORLDPEND`**：原 16 条 → 512 条（struct 约 688B → 静态 ~350KB，正常）。`force` 条目只用于 RECON 重放（加载中暂存，回来即应用、不检查区域/距离），普通条目仍遵守区域/距离；已置 flag 直接丢弃；force 被处理函数拒绝最多重试 8 次后丢弃；`world_pend_drop` 维护 `world_pend_cur` 索引。**不要把 force 条目的行为当成普通 EV_WORLD 行为。**
6. **`EXTRAP` / `OBJANG`** 是启发式（两包估速/角速度、前推 ≤60ms、速度 0.5–15 m/s、角速度钳 30 rad/s），各带 env 开关（`SAVAGEWIND_COOP_EXTRAP=0`、`SAVAGEWIND_COOP_OBJANG=0`）；**没有真实手感验证**，可能过冲/抖动，请在审查时留意 `follow_step`/`rot_step`/`obj_rot_lead` 的数学与边界（例如 `lead` 在 age<0.06s 内前推，停止/转向时靠 follow 平滑收敛）。
7. **`STORYMULTI`**：等待条件从“只等 partner”变为“等同区、`story_range` 内、在世界的所有 `wait_mask` 玩家”；任一答 `not started` 立即结束、全员答 `started` 结束、玩家消失/死亡从 pending 移除、120s 超时。2 人时与旧逻辑等价（mask 仅 partner 一位）。但 **3 人下行为变了**，并且 `story_started` 里仍保留旧变量 `rs`（partner 状态）用于日志/距离输出（非决定逻辑）——别把它误读成还是只看 partner。
8. **`GUESTLOST`**：guest 10s 没收到 host 状态包 → `send=false`（除了 1s 探针）、`world=false`（停世界流量），但**不清 `have_peer/peer_session`**，host 同 session 下一包到达立即恢复（新 host session 走原 `adopt_session`）。`log_status` 的 host 在线判断用 5s（`LOSTLOG`）。这是设计取舍：不自动退出房间/不弹 UI 提示。
9. **`LEFTRETURN`**：30s 静默清理的非 partner guest 被 `retire(session)` 后，允许同 session+同地址+槽位空闲返回（`left_return_ok`），并在 `host_admit` 新客机分支 `unretire`。**partner 槽位不清理（原设计）**。房间是信任模型（同房玩家可改世界），没有额外鉴权变更。
10. **`RELAYACK`**：`take_events` 在目标队列满/广播前检查所有 world guest 队列是否满，满则回滚 `w->in_last = e->id - 1` 并 `break`（不 ack，等发送方重发）。请重点 review 此处的边界条件（单包多事件混合 target/broadcast、ev_pairwise、relay 循环、指针/序号类型、以及 `taken[o]` 静态数组在 `world_event_from` 的保存恢复）。
11. **`build_coop.sh` 的 4 个文件**：官方 0.6.5 起的 release zip 含 `launcher_common.ps1`/`setup_coop.ps1`/`armor_dye.py`/`look_clips.py`，而源码 `build_coop.sh` 缺这 4 个；我们补上，避免源码构建包缺 SWMM+ PACKFALLBACK 等脚本逻辑。我们从官方 0.6.5 zip 核对顶层文件清单确认过（`official-0.6.5.zip` 在 `E:\肥鱼不乐园\botw-coop-research\`）。
12. **上游合并**：0.6.4→0.6.5 有一次冲突（`multi.inc` `MULTI_SWAP` 行列合并）；0.6.5→0.6.6 rebase 无冲突（语义上 `MULTI_SWAP` 包含上游 `pouch`/`wbinds`/`fik` + 我们 8 项）。合并后逐 hunk 复核记录在 `VERIFICATION.md` 〇/〇·二/〇·三节。
13. **本机部署现状**（审查时不要以为仓库=已部署；以 SHA 对）：游戏目录 `E:\Games\The Legend of Zelda Breath of the Wild v0.7.0\Co-op\savagewind.exe` = build 15，SHA-256 `a7409e7a41b19fe0da224444981cdf87899b8bace3cde6c13e285eac31bd7a81`；官方备份 `savagewind.exe.official-0.6.4.bak` 等；本机 `mods.txt` 现为 `0 HDTextures / 1 Linkle`（Linkle 已装回并重建过 overlay——**用户朋友联机那次用的 build 14**）。

---

## 5. 验证证据（可复现）

| 项目 | 结果/证据 | 复现命令（MSYS2 bash） |
|---|---|---|
| 构建 build 15 | exit 0；日志 `E:\肥鱼不乐园\botw-coop-research\build-20261216r-recon.log`；只有 1 条上游原有 warning | `PY312=/e/Python312/python.exe bash Co-op/build_coop.sh` |
| RECON 单测 | PASS：`journal upsert, item attach by origin, local acq, filters, capacity (512 entries)` | `clang -O1 -I runtime tests/test_recon.c -o build/test_recon.exe && ./build/test_recon.exe` |
| 协议单测 | 5 模式（默认/guest/sim/events/upnp）全 PASS | `clang -O1 -Iruntime tests/test_coop_net.c -lws2_32 -liphlpapi -o build/test_coop_net.exe && for m in "" guest sim events upnp; do ./build/test_coop_net.exe $m || exit 1; done` |
| 冒烟 | 启动器 4s 起游戏；`application version 0.7.101`；无 `FATAL`；120fps；`[coop] multi: up to 7 extra avatars (20920 bytes of state each)` | 通过 `Co-op\Savage Wind Co-op.exe` 启动，等 20s 看 `Co-op\play\savagewind.log` |
| 真实联机日志（build 14，2 人，Linkle look） | 12-16 12:46–13:03（3371 条 `[coop]`，无 error/failed/FATAL；ping 27–42ms；sent 6830/recv 6683；wrong room 0；relay drops 0；exit code 0）；见 `WORK-SUMMARY.md` §5、`exit.log` | 复看 `Co-op/play/savagewind.log`（若仍存在）/ 备份 `botw-coop-research\log-backup-20261216\` |
| 校验修正 V1–V7 | `VERIFICATION.md` 二节（每条带文件/原因） | `git show e1a4e34` |
| 逐项 API/边界复核 | `VERIFICATION.md` 四节 28 项表（含证据/风险） | — |

**没有证据、审查时不要当作已验证的**：
- RECON 的 **REQ→快照→force apply→物品发放** 真实多人链路（以及加载中排队、3 人并发请求重发、队列满重试）。
- 3 人房一切行为（额外 guest、`EPOSEORIGIN` 中继、`STORYMULTI`、`WPREJOIN`、`REJOINRECON`、`EXTRAP`/`OBJANG` 的多人表现）。
- 0.6.5/0.6.6 新特性除 Linkle look 以外的实际使用（Second Wind、其它角色 mod、模组任务、中文菜单等）。
- 任何“手感”结论（EXTRAP/OBJANG 是否过冲、击杀 0.4s 兜底延迟、天气/载入停顿）。
- Linux 构建/运行。

---

## 6. 建议审查者重点检查的地方（挑刺清单）

1. **`runtime/coop/gate.inc` 的 RECON 代码**：`recon_replay_ev`、`recon_req_ev`、`recon_frame`、`world_pend_frame` 的 force 分支、`world_event_from` 新类型分派、`recon_upsert/recon_note_*`。
   - 正确性：`taken[o]` / `peer_world_taken` 保存恢复；`world_pend_cur` 与 `world_pend_drop` 索引一致性；`recon_req_again` 并发/重发逻辑；快照发送状态机（`recon_world_sent`、`recon_send_item`、队列满恢复）；`EV_ITEM` 是否可能发给未接受 EV_WORLD 的接收者（`taken[o]=true` 残留、已在 `recon_replay_ev`/`world_event_from` 的边界）；`gdt_get_bool` 与 `gdt_set_bool` 在加载/非世界的安全性（都在 `local_in_world()` 或 `world_pend_frame` 的 `inw` 条件下）；force 应用对 `sinv_travel_peer/beast/location` 等早期分支是否可能误触；`recon_note_world` 记录点是否漏掉/多记（如 host 自己 `world_flags` 的非 acq 路径、sharedinv/trees/beast 等模块直发 EV_WORLD 未入日志——这是已知边界，不是 bug 但请确认是否接受）。
   - 安全/稳健：日志容量 512 满后的行为（静默丢条目，不覆盖）；`recon_upsert` 过滤前缀；`snprintf` 截断；`world_pend` 512×~688B 静态内存；`recon_frame` 在 host 每帧调用开销；无新增锁/线程竞争（所有 recon 函数在游戏线程；`coop_net_send_event` 自己加锁）。
2. **`runtime/coop_net.c`**：`take_events` 的 RELAYACK 回滚/break；`host_admit`/`left_return_ok`/`unretire` 的 LEFTRETURN 路径（同地址、槽位复用、session 重用）；`EPOSEORIGIN`（`pad8` 语义与校验、slot 索引越界、3 人 relay）；`send_local` 的 GUESTLOST 状态机（`views[0].at_ns` 读取在锁内、`lost_said`/`probe_ns`、`world` 门控、所有发送是否都被覆盖）；`log_status` 5s；`RELAY_POS_NS 2.5s` 影响。
3. **`runtime/coop_steam.c`** SEND25 退避（`block_until_ns[PEERS+1]` 越界？`PEERS` 定义；`static` 在 helper/线程上下文；`fails` 溢出/右移 UB；所有非 1 结果按失败处理是否可接受）。
4. **`enemies.inc`**：`enemy_frame_dt` 在 enemies_frame 早期返回时未更新的影响；`follow_step` 的 `powf(1-k,f)` 与 glide 0.12 上限缩放；`rot_step` 四元数归一/点积/阈值（0.82=70°）；`EXTRAP` 新包判定（age 回落 2ms 或位置变化）、`ex_age`/`ex_ns` 更新、停止/传送/延迟包时的外推上限；`ENEMY_FOLLOW_MAX_AGE=3.0` 对 `heard`/`heard_long`/HOLDFOLLOW 的影响（HOLDFOLLOW 现在实际上是死代码，是否接受）。
5. **`objects.inc`**：`OBJANG` 四元数公式（`dq = b * conj(a)`、`w` 符号、轴角、夹紧）、新包判定、`ro_rot_age`；`REJOINRECON` 的 8s 窗口与 `together_was` 状态（`!together` 早退路径）；`OBJ_MAX 320` 静态内存与栈 `owned[320]`。
6. **`story.inc` STORYMULTI** 的 `wait_mask` 构造、`pending` 位运算、origin 校验、与 `story_ack` 广播/中继的配合、超时/玩家消失/另一个过场逻辑；3 人场景下 `story_ev`/`story_started` 对每个玩家是否都能 ACK。
7. **`drops.inc`** `drop_any_peer_near`（每帧多次锁/视图切换的正确性：`coop_net_view` 成对）、`DROPSHOLD` 的 `area_was`/`here==0` 处理、`DROPRESHARE` 的 `sent=false` 重发语义（已有副本收到非 UPDATE DROP 是否真的被忽略？去 drops_ev 确认）、`drops_throw_hit` 遍历 `rav[]` 对 `send_event_to` 的 target 与接收端 `drops_throw_ev` 的 `same_area` 使用（note：world_event_from 对 origin 已经切了 view，故 extra guest 的 same_area 用的是 origin 的 state——请确认）。
8. **`switches.inc` SWJOIN** 的 `sw_was_together` 重置时机（在 area change 早退分支中）、`sw_hits_in[SW_MAX]` 所有循环、`EvSwitch` on/off 语义；**`runes/beast/sharedinv`** 循环 view 的正确性（`coop_net_view(-1)` 恢复）；**`water.inc` WPREJOIN** 的 recon 窗口状态与 place/owner 规则（wheels/timers；waters 原本已有 host auto-claim）。
9. **`avatar.inc`**：`HAIRNECK` 条件（look>0 或 env）与 `HEADFIX` 关系、`HAIRJUMP` 中 `armor_pup[0]` 的上下文归属（multi 交换中调用 `pup_drop` 的安全性）、`avatar_inputs_reset` 句柄清零与 multi cleanup 保留的衔接。
10. **`build_coop.sh` / 部署/交付**：manifest 与 zip 内容（含 4 个脚本）；`Co-op/VERSION`=0.6.6；`Co-op` 目录覆盖保留 `play/local/mods`；备份与回滚说明；交付目录 `E:\作业\交付\旷野之息联机修复版-0.6.6-RECON\` 与 zip。

---

## 7. 环境、构建、部署、回滚、交付

- 工具链：MSYS2 UCRT64 在 `E:\msys64`（junction `C:\msys64`）；Python 3.12 在 `E:\Python312`；clang 23.1.7；`build_coop.sh` 需要 `PY312`。
- 构建命令见 §5；产物 `build/coop-dist/Co-op/`、`build/coop-dist/SavageWind-Coop.zip`。
- 部署：`cp -r build/coop-dist/Co-op/. "<游戏目录>/Co-op/"`（游戏目录 `E:\Games\The Legend of Zelda Breath of the Wild v0.7.0\`；保留 `play`、`local`、`mods`；不能只替换 `savagewind.exe`）。当前已部署 build 16（含 Motion），`savagewind.exe` SHA-256 `2da5c8fb…`；manifest `protocol: 126`。
- 回滚：`Co-op/savagewind.exe.official-0.6.4.bak`（官方 0.6.4，改回名覆盖）、`savagewind.exe.fix-0.6.4-build10.bak`、`savagewind.exe.fix-0.6.5-build11.bak`、`savagewind.exe.fix-0.6.6-build14.bak`、`savagewind.exe.fix-0.6.6-build15.bak`。
- 注意：启动器启动时若上游又发新版会弹“Update now?”——**不要点 Update**（会覆盖修复版）；当前 0.6.6 已是最新（updater.log：current 0.6.6, latest 0.6.6）。
- 交付物（最新）：`E:\作业\交付\旷野之息联机修复版-0.6.6-RECON\` 与同名 zip（`01-先看这里.txt`、`修复说明.md`、`VERIFICATION.md`、`FIXES-PROGRESS.md`、`savagewind.exe`、`SavageWind-Coop-0.6.6-修复版.zip`、`退出游戏后双击更新本机.bat`、`给队友的更新步骤.txt`）。旧桌面交付已移到 `E:\作业\交付\旷野之息-桌面整理归档\`。
- 朋友包（含 Linkle，Co-op build 14）：`E:\作业\交付\旷野之息-桌面整理归档\旷野之息联机包-0.6.6含Linkle\`（及同名 zip）；朋友要带 RECON 的话用新 `SavageWind-Coop-0.6.6-修复版.zip` 替换其 Co-op zip。
- 本机 `mods.txt` 现启用 Linkle；`.gitignore` 应忽略 build 产物（不在提交里）。

---

## 8. 对审查者的请求

- 若发现**确定性 bug**（尤其是 RECON/网络/应用路径），请按“文件:行号 + 触发条件 + 建议修正”列出；如果是设计取舍/未实测项，请归到风险而不是“错误”。
- 重点区分：
  - **上游原有问题**（`git diff v0.6.6..HEAD` 之外）——不作为本次改动责任。
  - **我们改动的逻辑/新功能**（见 §3）——欢迎挑刺。
  - **未实测**（见 §5、§6）——请作为风险记录，不要当作已证实。
- 对比基线建议用 `v0.6.6`（不是 0.6.4/0.6.5；历史分支仅用于审计过程）。「我们相对 0.6.6 的净 diff」= `git diff v0.6.6..fix/coop-sync-0.6.6`。

---

*整理时间：2026-12-16 21:00（Asia/Shanghai）；记录以本仓库 `git log`/`VERIFICATION.md`/`FIXES-PROGRESS.md` 为准。*


## 2026-12-17 晚 · 门同步最新状态

- `docs/coop-door-reverse-engineering.md` 记录了 DoorRoot AI/刚体/字段和真实开门探针；`docs/contact-decisions.md §12` 为决策与未测边界。
- 当前门实现为 DOORSLIDE（滑动门视觉 AS + 刚体 1.5m 平移，3.5s 恢复；推拉/双开门保持本地），默认开启滑动门；`SAVAGEWIND_COOP_DOORS=0` 关闭。`DOORAI` 仍默认关闭（experimental）。
- 最新构建 exe `11fa606ea49b03e1cb0d1e87...`（见构建日志/交付包）；17 模式 PASS；本机已安装。**双人实机走门未验证**，需要朋友更新到同一 exe 后测试。


## 2026-12-17 19:59 · DOORSLIDE 回滚

DOORSLIDE 实机出现本地门无法打开（contact-decisions §13）；`SAVAGEWIND_COOP_DOORS` 恢复为显式 `=1` 才启用，默认关闭所有门同步；DOORAI 仍默认关闭。最新 exe `96db668b…` 已安装，需重启游戏。
