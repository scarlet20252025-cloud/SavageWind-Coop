<div align="center">

# Savage Wind Co-op

**一起探索海拉鲁。** 适用于 [Savage Wind](https://github.com/Revivedx/SavageWindRecomp)（《塞尔达传说：旷野之息》的 PC 原生重编译版）的在线与分屏联机 mod。

[![下载](https://img.shields.io/badge/download-latest%20release-2EA44F?style=for-the-badge)](https://github.com/Jaumjvrs/SavageWind-Coop/releases/latest)
&nbsp;
![平台](https://img.shields.io/badge/platform-Windows%20%7C%20Linux%20(exp)-0078D6?style=for-the-badge)
&nbsp;
![人数](https://img.shields.io/badge/players-2%E2%80%938-5DA130?style=for-the-badge)
&nbsp;
![状态](https://img.shields.io/badge/status-experimental-orange?style=for-the-badge)

![两名玩家一起在大高原，分屏画面](docs/images/split-side-by-side.jpg)

</div>

> [!IMPORTANT]
> 这是一个非官方的粉丝项目。**不包含任何游戏文件，也不会下载任何游戏文件。** 你需要已经用自己合法取得的游戏副本把 Savage Wind 准备好并能正常运行。每个玩家的联机文件都是在自己电脑上用自己的游戏文件生成的。

> [!NOTE]
> **由 AI 辅助编写（Vibe-coded with AI）。** 几乎所有代码、对游戏运作方式的研究、测试和这些文档都是在我的指导下由 AI 编程助手（主要是 Anthropic 的 Claude，以及 OpenAI 的 Codex 和 Google 的 Gemini 的协助）编写的，并由我和我的朋友在线实际游玩测试。我是一名程序员，但我自己只粗略审阅了代码：大部分检查由那些 AI 工具和实际游玩完成。如果你不想使用 AI 制作的软件，现在你知道了。

> [!NOTE]
> **中文说明**：本文件是 [README.md](README.md) 的中文翻译。本仓库（`scarlet20252025-cloud/SavageWind-Coop`）是上游 SavageWind-Coop 的 fork，当前已合入上游 v0.7.0（commit 1306fb2，基于 Savage Wind 0.7.2-beta.1），并额外包含一批联机同步/稳定性修复与 RECON 状态纠错机制；相关记录见 [HANDOVER.md](HANDOVER.md)、[WORK-SUMMARY.md](WORK-SUMMARY.md)、[COOP-UNDERSTANDING.md](COOP-UNDERSTANDING.md)、[VERIFICATION.md](VERIFICATION.md)、[FIXES-PROGRESS.md](FIXES-PROGRESS.md)。

## 功能特性

|   |   |
|---|---|
| 🌍 **在线联机** | 通过互联网最多 8 人。一人开房（Host），其他人用主机的地址和私人房间码加入。 |
| 🎮 **分屏** | 一台 PC 最多 4 人，在同一个窗口内（两人各占一半；三/四人各占四分之一，三人时第四块显示实时地图），每人用手柄。2 号玩家可以戴耳机听自己那局的声音。 |
| 🎙️ **附近语音聊天** | 可选，默认关闭。声音会随游戏内距离变远而变小（按键说话或自由麦），关闭时不会打开麦克风。 |
| 🧝 **看到彼此与 mod** | 对方的林克会出现在你的世界里，带着装备、防具颜色、动作、瞄准、弓、滑翔伞、马和大师摩托，还有名牌和地图上的标记。支持 mod（Mods 标签页和 SWMM）以及每个玩家各自的外观（例如 Linkle）。 |
| ⚔️ **一起战斗** | 敌人在所有人那里位置一致，共享一条血条（可选每个玩家增加额外生命值），并会追向更近的那个人。Boss 同理。 |
| 🏹 **受击与复活** | 敌人射向、扔向伙伴的箭、石头、火球和守护者激光会伤到对方，带火、冰、电效果。主机决定玩家死亡时怎么处理：Game Over、30 秒**复活窗口**（在伙伴旁边按住 A），或**同生共死**。 |
| 🧩 **一起解谜** | 物理对象、开关、水晶、水车、水位、计时器、轨道升降台、体感平台、门和电梯在神庙、神兽和开放世界中保持同步。 |
| 🪄 **符文与能力** | 伙伴的吸铁石光束、静止器锁链、制冰器冰柱和英杰能力会在你游戏里显示；对方移动或定住的东西，对你也会移动或定住。 |
| 🌦️ **同一世界** | 时间、天气、彼此靠近时拾取的箱子和物品、砍倒的树和割的草、火、地图图钉、回忆、剧情、神庙和神兽进度都会同步。随机敌人和动物也共享。 |
| 🎬 **一起看剧情** | 神庙门、神庙尽头的僧侣和许多过场动画会为两人同时播放。 |
| 🍲 **互相帮助** | 把做好的料理递给站在身边的伙伴，或用对方的火把点燃自己的火把。 |
| 🔌 **开房很简单** | 游戏会自动在你的路由器上打开联机端口（UPnP），并显示要发给朋友的地址。 |
| 💾 **你的存档是安全的** | 联机使用你存档的单独副本；你的正常存档永远不会被改动。 |

<div align="center">

![联机菜单](docs/images/coop-menu.jpg)

</div>

## 快速开始

**你需要：** 一台 Windows PC，装有 [Savage Wind](https://github.com/Revivedx/SavageWindRecomp) **0.7.2-beta.1**（Co-op 0.7.0 要求；0.7.1-beta.1 只适用于旧的 0.6.9.x），并且已经能正常启动和游玩。

1. 从[最新发布](https://github.com/Jaumjvrs/SavageWind-Coop/releases/latest)下载 **`SavageWind-Coop.zip`**。一起玩的所有人需要使用相同版本。
2. 解压后把里面的 **`Co-op`** 文件夹放进你的 Savage Wind 目录，与 `savagewind.exe` 同级。
3. 启动 **`Co-op\Savage Wind Co-op.exe`**。第一次启动时它会用你的游戏文件准备联机文件（约一分钟）。在标题画面选择 **Co-op**：
   - **分屏：** 选择布局和 2 号玩家的手柄，然后点 **Add player 2**（添加 2 号玩家）。
   - **在线开房：** 模式选 **Host**，填名字，点 **Start**。把显示的地址和房间码发给朋友。
   - **在线加入：** 模式选 **Join**，填主机的地址和房间码，点 **Start**。
4. 选择 **Continue**（继续）或 **New Game**（新游戏）开始玩。两人都进入世界几秒后，对方就会出现。

> [!TIP]
> **第一次运行时你可能看到两个 Windows 弹窗：**
> - *“Windows 已保护你的电脑”*：该程序没有代码签名，大多数免费 mod 都是这样。点 **更多信息**，再点 **仍要运行**。
> - *“是否允许此应用在网络上通信？”*（开房时）：点 **允许**，否则朋友无法连接。

完整玩家指南（含开房帮助和常见问题解决）见 **[COOP-HOWTO.md](Co-op/COOP-HOWTO.md)**。
**Linux x86-64**（实验性）见 **[docs/coop-linux.md](docs/coop-linux.md)**。

### 在线开房

主机的 PC 必须能从互联网通过 **UDP 47000 端口**访问。开房时游戏会请求路由器打开该端口（UPnP），并在你停止时关闭它。Co-op 菜单会显示是否成功，并帮你复制地址。如果你的路由器不允许，请手动转发 UDP 47000，或让朋友开房，或使用 Tailscale 之类的 VPN。加入的玩家和分屏游玩不需要任何网络设置。

<div align="center">

![上下分屏](docs/images/split-top-bottom.jpg)

</div>

> 注：上图的图片文件保留英文原路径；若你本地缺少对应图片，请参考上游仓库。

## 联机备注（多人）

- 每个人都需要相同的联机版本（协议版本相同）。
- 房间码不要公开。
- 更多说明见 [COOP-HOWTO.md](Co-op/COOP-HOWTO.md)。

## 工作原理

每个玩家都运行自己完整的一份游戏。这个 mod 给 Savage Wind 的游戏程序添加代码，每秒多次通过一个小巧的、带版本号的 UDP 协议（点对点：中间没有我们的服务器）把重要的东西发给其他玩家（位置、动作、敌人、对象、进度），并让各份副本保持同步：

- **每个共享事物只有一个所有者。** 每只敌人由某个玩家的游戏运行（通常是离它更近的玩家），其他人复制它，因此只有一个血条和一个目标。物理对象属于最后移动它的那个人。
- **使用游戏自己的规则。** 能调用游戏自身函数的地方（伤害林克、开门、开始过场、转动水车），mod 就调用游戏自己的函数而不是写内存，因此效果、声音和反应看起来和正常游戏一样。
- **使用你自己的游戏文件。** 下载包不含游戏文件。第一次启动时会从你的游戏副本生成联机文件（其他玩家的人物及其携带的装备）。
- **房间码。** 每个数据包都带一个用房间码派生的密钥生成的标签；标签不对的包会被丢弃，收到的每个数值在使用前都会检查。

每个联机功能都可以单独关闭：环境变量 `SAVAGEWIND_COOP_<NAME>=0`。

## 自行构建

不想运行从网上下载的 `.exe` 文件？可以在自己电脑上用这份源码构建同样的 `Co-op` 文件夹：

```powershell
git clone -c core.autocrlf=false https://github.com/Jaumjvrs/SavageWind-Coop.git
cd SavageWind-Coop
powershell -ExecutionPolicy Bypass -File Co-op\build_coop.ps1 -Setup
```

第一次加 `-Setup` 会安装构建工具，不需要游戏文件；产物在 `build\coop-dist\Co-op`。细节及各步骤作用见 **[BUILDING.md](BUILDING.md)**。

## 常见问题

**我需要拥有游戏吗？** 需要。Savage Wind 和这个 mod 使用你自己的游戏文件；这里不包含游戏的任何内容。

**会改动我的存档吗？** 不会。联机使用你存档的单独副本，在第一次运行时生成。

**朋友连不上。** 请检查：双方使用相同的联机版本和相同的房间码；主机在 Windows 网络弹窗里点了**允许**；Co-op 菜单显示路由器端口已打开。有些网络运营商会让很多家庭共用一个公网地址（CGNAT），那样外部无法访问那台 PC：请让另一位玩家开房，或使用 Tailscale 之类的 VPN。

**Savage Wind 更新后 mod 无法启动。** 每个联机版本都是为某一个 Savage Wind 版本制作的。请等待与新 Savage Wind 匹配的联机版本。

**和陌生人一起玩安全吗？** 房间码可以挡住没有它的外人。房间里的玩家可以改动你游戏里的共享内容（物品、进度），所以请只和你信任的人一起玩。

## 已知限制

- 实验性质：会有 bug，请备份你在意的存档。
- 玩家只有在同一区域（开放世界，或同一个神庙/神兽）才能看到彼此。
- 默认每个玩家从敌人和破坏物身上获得自己的一份掉落（大家都有份），除非你尝试实验性的“一个世界”（每台 PC 都设 `SAVAGEWIND_COOP_ONEWORLD=1`，仅限两人，默认关闭）。在“一个世界”里，伙伴打破的木桶只有你在离它约 30 米以内时才会消失；你从未靠近的破坏物在你自己的存档里仍然还在；地图数据分散在不同地图文件中的营地，可能仍会重放箱子的场景。
- 敌人捡起的武器（从武器架、木桩或地上捡起）也会在伙伴游戏里给那只敌人，并移除伙伴的副本；如果伙伴游戏里的敌人已经拿了同一把武器，双方各保留一把。只同步手中的武器和盾牌。如果伙伴随后走远（约 100 米）再回来，其游戏会像原版一样重新加载营地，武器会回到那边的武器架上。
- 随机出现的鸟、鱼和昆虫属于每个玩家自己。
- 一些罕见的谜题、过场和 Boss 战还没有在联机中测试过。如果哪里坏了请告诉我们。
- 支持 Windows，以及实验性的 Linux x86-64 支持（[docs/coop-linux.md](docs/coop-linux.md)；只在容器中测试过，尚未在真实 Linux 硬件或 Steam Deck 上测试）。

## 给开发者

本仓库是完整的 Savage Wind 源码加上联机代码。像构建 Savage Wind 本身一样构建它（见 [docs/SAVAGE-WIND-README.md](docs/SAVAGE-WIND-README.md)）；联机代码属于正常构建的一部分。[BUILDING.md](BUILDING.md) 用来生成玩家用的文件夹（`Co-op/build_coop.sh`）。

| 路径 | 作用 |
|---|---|
| `runtime/coop.c`、`runtime/coop/*.inc` | 游戏侧：玩家、敌人、对象、世界状态。 |
| `runtime/coop_net.c`、`runtime/coop_net.h` | UDP 网络协议（带版本号；收到的每个值都会检查）。 |
| `runtime/coop_upnp.cpp`、`runtime/coop_upnp_logic.c` | 打开主机的路由器端口（UPnP）。 |
| `runtime/coop_split.cpp`、`runtime/ui/coop_menu.mm` | 分屏和游戏内 Co-op 菜单。 |
| `tests/test_coop_net.c` | 协议单元测试。 |
| `Co-op/` | 启动器程序源码（`launcher/`）、设置脚本（`build_overlay.py` 用玩家自己的游戏文件生成联机文件）、指南和打包。 |

每个联机功能都有一个关闭开关，环境变量 `SAVAGEWIND_COOP_<NAME>=0`。发布历史见 [CHANGELOG.md](Co-op/CHANGELOG.md)。

## 安全

发现了一种可以通过网络让联机玩家游戏崩溃或接管其游戏的方法？请私下报告（见 [SECURITY.md](SECURITY.md)），不要开公开 issue。

## 致谢与许可

感谢和我一起在线试玩联机的朋友们。

基于 Revivedx 及贡献者的 [Savage Wind](https://github.com/Revivedx/SavageWindRecomp)。MIT 许可证（见 [LICENSE](LICENSE)）。*The Legend of Zelda: Breath of the Wild* 为任天堂（© Nintendo）所有。本项目与任天堂无关，也未获任天堂认可。

---

*本中文文档翻译自上游英文 [README.md](README.md)，内容（功能、限制、许可）以上游原文为准；本 fork 额外修复/优化记录见 [HANDOVER.md](HANDOVER.md) 等文档。*
