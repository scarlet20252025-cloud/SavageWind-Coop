# 本机自测联机（无第二台电脑）

## 方法一：自带分屏（最接近真实联机，推荐）
Savage Wind Co-op 自带 split screen，第二玩家会作为 **localhost guest** 启动自己的游戏实例
（`SAVAGEWIND_COOP_PEER=127.0.0.1:<端口>`，见 `runtime/coop_split.cpp`），不需要朋友或第二台电脑。

1. 启动 `Co-op\Savage Wind Co-op.exe`，进入你平时的主机存档。
2. `Options > Co-op > Split screen`：选布局（上下/左右）、Player 2 的控制器，然后 **Add player 2**。
   - 文档要求每个玩家各有一个真实控制器（键鼠只属于当前聚焦的那一半；Ctrl+Tab 切换）。
   - 没有第二个手柄时，可尝试把 P2 控制器设为键盘/其它设备（菜单里有的选项为准）；或使用方法二。
3. 分屏开始后画面分为两半，两半是各自独立的游戏进程，通过 `127.0.0.1` 跑完整 co-op 网络协议。
   P2 的保存位置是 `Co-op\play\split-player2`（不会动你的主存档）。
4. 测试点与日志关键词：
   - 击杀/重进：`session kills:`、`world loaded`、`sending our ... kills`；
   - 箱子掉落：`break: ... TBox_`、`loot`、`drops: picked up`、`standalone rupees`；
   - Lynel：`Enemy_Lynel`、`this side runs it now`、`ewloose:`；
   - 崩溃：`access violation` / `exception` / `exit.log` 的新退出码。
5. 用 `python tools/analyze_coop_log.py "Co-op\play\savagewind.log"` 一键汇总。

## 方法二：两个独立游戏实例（无第二手柄时尝试）
较吃显存，且需要隔离两份配置/存档：
- 准备两份 `Co-op\play` 目录副本（或至少 `SAVAGEWIND_SAVE_DIR` / `SAVAGEWIND_SETTINGS` 指向不同副本），
  避免两个实例同时写同一存档。
- 主机正常启动后在 `Options > Co-op > Play` 建房，记下端口（默认 47000）；本机回环可直接用
  `127.0.0.1:47000`，或环境变量 `SAVAGEWIND_COOP_PEER=127.0.0.1:47000`、
  `SAVAGEWIND_COOP_PORT=47001`（不同实例不同端口）、`SAVAGEWIND_COOP_MODE=1`（主机）/`2`（加入）。
- 客户端用同一游戏目录的 `Co-op\savagewind.exe` 启动（需要设置 `SAVAGEWIND_DATA_ROOT` 等 launcher 环境，
  最稳妥是复制整个 `Co-op` 目录再改 play 路径），输入同一房间码。
- 两个窗口都用小分辨率/隐藏不用的那个；RTX 4050 Laptop 6GB 显存可能吃紧。
- 注意：这不是官方支持的测试方式，可能会遇到只能前台半屏输入、重叠存档等问题；优先用分屏方法。

## 方法三：不开游戏的自动化测试（改代码后首先跑）
```
tools\venv\Scripts\python.exe tools\test_game_sites.py  # 若存在；本分支主要跑网络测试
clang -O1 -Iruntime tests/test_coop_net.c -lws2_32 -liphlpapi -o build\test_net.exe
for mode in contact flow multi-handover multi-objects rejoin multi multi-guest multi-world multi-world-guest multi-target multi-target-guest multi-dish multi-dish-guest multi-objects-guest events sim sync; do build\test_net.exe %mode%; done
clang -O1 -Iruntime tests\test_coop_crate.c -o build\test_coop_crate.exe && build\test_coop_crate.exe
```
这些只验证协议/纯逻辑；游戏状态仍需分屏/双机实测。

## 分屏测试能证明什么、不能证明什么（重要）
- 分屏第二玩家并不是共用玩家 1 的存档：文档写明 P2 在自己的半屏加载存档，保存位置是 `Co-op\play\split-player2`；
  但两个实例在**同一台电脑、同一份 Co-op/overlay 安装、同一游戏版本**下运行，且 localhost 延迟接近 0、几乎不丢包。
- 能较可靠验证：协议/状态同步逻辑是否触发（session kills 重发、TBox 破坏 → 掉落事件 → 拾取、enemy owner 交接/崩溃路径）、
  单人/双人存档状态是否被错误修改、本机日志里的事件序列。
- 不能等价替代真实联机：真实网络延迟/丢包/重排/分片、Steam 传输 result 25、NAT/FRP/EasyTier 路由、两台机器的
  独立存档/加载时序/显存与帧率差异、双方不同 overlay/模组版本、主机崩溃导致客机失联等，都必须等朋友上线（或双实例+网络故障注入）验证。
- 更接近真实双机的本机方案：两个独立游戏进程、各自独立的 `Co-op\play`（`SAVAGEWIND_DATA_ROOT` 指向不同副本）与不同
  UDP 端口，通过 `127.0.0.1` 连接；仍共享 GPU 与公网，只用于验证存档/进程隔离和协议，不验证真实网络质量。
- 网络层已有合成测试（`tests/test_coop_net.c` 的 `sim` 模式会注入 delay/loss/reordering）可覆盖部分丢包场景。

## 日志采集协议（保证崩溃/同步问题可继续排查）
仅“玩游戏”不会自动把资料交给我，很多证据在下次启动时会被轮换/覆盖（启动器会把当前 `savagewind.log` 移成 `savagewind.prev.log`，旧的再启动会丢）。每次出现异常或结束一次联机后，**立即**执行：
```
powershell -ExecutionPolicy Bypass -File tools\collect_coop_logs.ps1
```
默认复制到 `E:\肥鱼不乐园\botw-coop-research\collected-logs\<时间戳>\`（`savagewind.log`、`savagewind.prev.log`、`exit.log`、`direrr.log`、`stdout.log`、`manifest.json`、`gamelib.id`、`exe-sha256.txt`）。然后把该目录（或压缩包）发我。
- **主机和客机都要采集**：同一时间点的双方日志才能对照“谁看到什么”；只给一端通常无法证明跨端不同步。
- 当前构建已按固定文本打印多数事件（`[coop]` 开头）。如果日志里缺视角/动作细节，可让一端加环境变量做诊断 A/B（通过系统环境变量或先 cmd 里 set 再启动启动器）：
  - `SAVAGEWIND_COOP_OWNERHOLD=0`：关闭 owner 3s 新鲜度/handoff 冷却（对比 Lynel 抖动）；
  - `SAVAGEWIND_COOP_DIEWAKE=0`：关闭 DIEWAKE 接管保护；
  - `SAVAGEWIND_COOP_HAIRTEX=0`：关闭模组 look 头发/装甲纹理重绑定（Linkle 崩溃 A/B）；
  - `SAVAGEWIND_COOP_HAIR=0`：不创建头发 puppet（定位是否头发/布料）；
  - `SAVAGEWIND_COOP_BMODREUSE=1`：开启 bmod 节点池复用（HLE 堆压力 A/B）；
  - `SAVAGEWIND_COOP_RUPEE_SHARE=1`：仅诊断用的旧钱包捷径（正常应保持关闭）。
- 崩溃后**不要先重启**再采集：先跑采集脚本；`savagewind.log` 下一次启动会被移动/覆盖。若游戏已崩溃，`exit.log` 的最新退出码也在里面。
- 每次联机前确认双方 `Co-op\savagewind.exe` 的 SHA-256 一致（采集包会带 `exe-sha256.txt`），且 `manifest.json` 为 0.6.8 / protocol 127。
- 另可先运行 `python tools\analyze_coop_log.py "<采集目录>\savagewind.log"` 获得分类摘要；但原始日志仍请一起提供。
