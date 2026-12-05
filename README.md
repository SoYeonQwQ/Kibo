<div align="center">

<img src="./assets/kibo-logo.png" alt="Kibo" width="192" height="192" />

# Kibo 奇波

**《蓝色星原：旅谣》综合游戏内辅助 · 日服适配与双加载维护版**

由 [2572769996](https://github.com/2572769996) 维护，基于 [CabbirdAP/Kibo](https://github.com/CabbirdAP/Kibo) 持续合并功能、修复与日服适配

<p align="center">
  <a href="#-快速上手">快速上手</a> ·
  <a href="#-功能介绍">功能介绍</a> ·
  <a href="#-配置与数据">配置与数据</a> ·
  <a href="#-从源码构建">从源码构建</a> ·
  <a href="https://github.com/2572769996/Kibo/releases">下载运行包</a> ·
  <a href="https://github.com/2572769996/Cabbird">配套 Cabbird</a> ·
  <a href="https://github.com/2572769996/Kibo">GitHub</a>
</p>

<p align="center">
  <a href="https://github.com/2572769996/Kibo/releases"><img src="https://img.shields.io/github/v/release/2572769996/Kibo?color=ff9f43" alt="Kibo Release" /></a>
  <img src="https://img.shields.io/badge/platform-Windows%20x64-0078D6?logo=windows" alt="Windows x64" />
  <img src="https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus" alt="C++20" />
  <img src="https://img.shields.io/badge/runtime-IL2CPP%20%2B%20Lua-000000?logo=unity" alt="IL2CPP and Lua" />
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-AGPL--3.0--only-blue" alt="License" /></a>
</p>

</div>

---

## 🔗 本仓库与配套项目

这是由 **2572769996 独立维护的 Kibo 分支**，主要围绕日服客户端、上游功能移植、双加载兼容与性能优化进行维护。上游项目与原作者的贡献在文末保留鸣谢。

本账号同时维护两套可独立使用、也可配合加载的辅助：

| 项目 | 定位 | 主要用途 |
| --- | --- | --- |
| **本仓库 Kibo** | 一体化游戏内辅助 | 在统一菜单中使用战斗、移动、探索、外观、剧情和家园工具 |
| **[Cabbird](https://github.com/2572769996/Cabbird)** | 插件平台与辅助工具 | 按需启用插件，使用姿态与相机工具、状态条、地图标记、试用奇波和家园资料工具等 |

Kibo 启动器提供 **同时加载 Cabbird** 入口，将两套 Core 加载到同一个游戏进程。两边的运行包、配置和功能开关分别管理，搭配步骤见下文。

本分支包含日服客户端识别及配套兼容资料，也保留现有的国服、国际服入口。具体功能仍受游戏版本、场景与 Profile 校验结果影响；源码适配与构建通过不代表所有功能均已完成日服实机验证。

## ✨ 功能介绍

Kibo 提供中文游戏内菜单，将战斗、移动、探索、外观和家园工具集中在分组页面中，支持功能热键、界面缩放、全局总开关与配置保存。

| 分类 | 主要功能 |
| --- | --- |
| **战斗** | 无敌、多段攻击、技能冷却、能量、暴击和怪物行为设置 |
| **移动与画面** | 移速、自由飞行、冲刺、游戏速度、FOV、帧率、反虚化及自定义 UID |
| **传送与探索** | 坐标传送、地图光标传送、贴地、自定义传送点、采集目标筛选与自动探索 |
| **捕捉与定点任务** | 附近、全图、图鉴、名单与定点捕捉，定点杀怪、特殊个体筛选与记录、群体击杀、满仓放生、低卡制作和等待期挖矿 |
| **ESP 与雷达** | 实体方框、名称、距离和血量显示，目标分类、距离筛选及雷达列表 |
| **本地外观** | 主角衣柜、角色皮肤、奇波皮肤和宿舍外观，支持保存、恢复与清空记录 |
| **本地角色试用** | 本地角色试用，以及等级、突破、星级和品阶设置 |
| **剧情** | 跳过、连续跳过、自动播放、倍速、选项处理、教学与引导处理及剧情脱困 |
| **拾取与解密** | 分类拾取、范围与频率设置、附近谜题列表、单项解密和奖励领取 |
| **家园** | 浇水、收获、补种、牧场收取与生产奖励领取 |
| **实用工具** | 自动钓鱼、时间与天气设置、常用界面快捷入口 |

外观与角色试用作用于本地客户端，相关记录保存在本地文件中。

### 捕捉与定点任务

捕捉页可分别设置定点捕捉与定点杀怪参数。默认按 `F7` 记录当前点，按 `F6` 记录名单模式的待机点；可保存路线、设置每轮刷新等待时间，并在等待期执行挖矿和返回。已有的特殊个体记录、群体击杀与目标筛选继续可用。

定点捕捉与定点杀怪共用记录点，两个模式页均可记录、清空、导入、导出和删除点位。切换模式会取消上一模式的等待与任务；同模式关闭后重开是否延续倒计时，由“保留倒计时”开关控制。

自动放生按仓库数量阈值触发，默认放生资质为 `t1,t2`；自动制作按星结卡数量阈值触发。命令框留空即可使用完整运行包附带的程序，使用者无需安装 Python。操作前确认筛选条件，并保持游戏窗口可见且处于前台；关闭捕捉或按 `End` 会取消正在运行的自动化任务。详细流程见[自动放生说明](tools/release_bot/README.md)与[自动制作说明](tools/craft_bot/README.md)。

自动化按游戏进程选择窗口，支持日服窗口标题；界面模板匹配仍需结合日服实际画面确认，建议使用 16:9 和默认 UI 缩放。

> [!NOTE]
> 功能可用性取决于游戏版本与当前场景。部分操作需要进入大世界、家园或宿舍等对应场景；菜单会显示当前可用状态和无法启用的原因。游戏更新后，请使用配套版本的 Core 与兼容资料。

## 🚀 快速上手

> [!TIP]
> 从[本仓库 Releases](https://github.com/2572769996/Kibo/releases) 下载 `Kibo-<版本>-runtime.zip` 完整运行包，解压后运行 `KiboLauncher.exe`。系统需已安装 Visual C++ x64 运行库。

1. 打开启动器的 **启动** 页，选择对应客户端（日服选择日服），确认 **启动器目录** 指向对应官方启动器所在目录（日服为 `AZUPRO_JP_Gamelauncher.exe`，其他客户端为 `launcher.exe`），**游戏目录** 直接包含所选客户端的游戏 EXE（日服为 `AzurPromiliaJP.exe`）。
2. 确认游戏已退出，点击 **启动并附加**，通过官方启动器正常进入游戏。
3. Kibo 菜单加载后默认显示。游戏窗口处于前台时，默认按 `PageUp` 显示或隐藏菜单，按 `End` 可关闭菜单。已保存的自定义菜单键继续有效。
4. 在对应页面按需开启功能、调整参数；菜单热键可在 **设置 → 热键 → 呼出菜单** 中修改。
5. 更新运行包前退出游戏和启动器，并备份自己的配置、皮肤记录与传送点。

### 同时使用 Kibo 与 Cabbird

1. 分别下载本账号维护的 [Kibo 运行包](https://github.com/2572769996/Kibo/releases)和 [Cabbird 运行包](https://github.com/2572769996/Cabbird/releases)，各自完整解压。
2. 确认游戏已退出，在 Kibo 启动器 **启动** 页勾选 **同时加载 Cabbird**，选择含 `CabbirdLauncher.exe` 与 `Cabbird/` 子目录的 Cabbird 运行包根目录。
3. 点击 **启动并双注入**，通过官方启动器进入游戏。此流程已加载两套 Core，无需再用 Cabbird 启动器重复附加。
4. Kibo 默认使用 `PageUp` 呼出菜单，Cabbird 默认使用 `Insert`。已保存的自定义键优先；若两边改成了同一按键，请先在各自启动器的 **设置 → 启动设置** 中分开绑定。
5. Kibo 功能在自身菜单中管理；Cabbird 插件在 **插件 > 已安装** 中启用。两边有重叠能力时，同类功能优先只启用一边，例如飞行、移速、全局速度、帧率和自动交互，避免重复修改相同游戏状态。

## 💾 配置与数据

Kibo 将数据保存在启动器指定的运行目录，标准运行包中为 `Kibo/`：

| 文件或目录 | 内容 |
| --- | --- |
| `kibo-settings.json` | 功能开关、参数、热键与界面设置 |
| `skins.cfg` | 本地角色、奇波、宿舍与主角衣柜记录 |
| `tp/` | 在菜单中保存的自定义传送点 |
| `catch-spots.json` | 各地图的捕捉待机点 |
| `catch-points.json` | 定点捕捉与定点杀怪使用的记录点 |
| `profile/` | 与 Core 配套的游戏兼容资料 |

日志写入启动器提供的日志目录，未指定时使用 `Kibo/logs/`。`kibo.log` 记录关键状态及告警、错误，重复消息去重限频，由后台写入；单文件最多 256 KiB，保留一份 `kibo.log.1` 备份。

设置会自动保存，也可在 **设置 → 配置** 中手动保存。备份或迁移个人数据时，复制根目录的 `KiboLauncher.json`，以及 `Kibo/` 内的 `kibo-settings.json`、`skins.cfg`、`tp/`、`catch-spots.json` 与 `catch-points.json`；更新 `profile/` 时使用新版本提供的完整文件。

匿名使用统计默认向 `https://telemetry-kibo.cabbird.com/v1/collect` 每日去重上报随机匿名 UUID、版本、语言、游戏区服、双注入状态及已启用的功能项（不采集游戏账号、UID、路径或日志）。可在根目录 `KiboLauncher.json` 中将 `telemetry.enabled` 设为 `false` 关闭。

## 🛠️ 从源码构建

需要以下环境：

- Windows x64。
- Visual Studio 2022，安装 **使用 C++ 的桌面开发** 工作负载与 Windows SDK。
- CMake **3.25+**，打包使用 PowerShell **7+**。
- Python **3.12+ x64**，用于构建随包自动化程序；远程构建使用 Python 3.14。
- 首次配置时可访问构建依赖的下载地址。

在仓库根目录执行：

```powershell
cmake --preset windows-vs2022
cmake --build --preset windows-relwithdebinfo
cmake --install .build/windows-vs2022 --config RelWithDebInfo --prefix dist --component GameRuntime
```

构建产物为 `.build/windows-vs2022/RelWithDebInfo/Kibo.Core.dll`，配套兼容资料位于同级 `profile/`。安装命令将完整运行包整理到 `dist/`，其中包含 `KiboLauncher.exe` 和配套的 `Kibo/` 目录。

启动器由 `launcher/` 中的源码一起编译，手工映射实现沿用 Cabbird 原始源码。安装时一并复制默认配置、中文语言包和字体。

构建会自动创建独立 Python 环境、安装 `tools/automation_requirements.txt` 的依赖，并将放生与制作脚本打包到 `Kibo/tools/automation/`。若 CMake 未找到 Python，可在配置时追加 `-DPython3_EXECUTABLE="C:/你的Python目录/python.exe"`。

### 独立菜单预览

在仓库根目录运行：

```powershell
.\tools\preview_ui.ps1
```

脚本只增量构建并打开 `KiboUiPreview.exe`，预览「传送 → 大世界收集」页面。窗口可切换地图配置汇总、等待同步和读取失败三种状态。传送按钮只更新预览窗口内的标记。

在 `src/menu_collection.cpp` 调整布局，关闭预览窗口后重新运行脚本。参数 `-BuildOnly` 只构建，`-BuildDirectory` 可选择已有的 Visual Studio x64 构建目录。

## ⚙️ 自动构建与发布

[本仓库 GitHub Actions](https://github.com/2572769996/Kibo/actions) 使用 Windows 构建流程。推送代码或提交 PR 后，工作流会编译并上传运行文件；推送 `vX.Y.Z` 格式的版本标签后，自动生成更新日志、打包并发布到[本仓库 Releases](https://github.com/2572769996/Kibo/releases)，调试符号单独保存在 Actions 产物中。仅修改 Markdown 文档时跳过构建。

Actions 产物与 Release 中的 `Kibo-<版本>-runtime.zip` 均为**完整运行包**。解压后运行根目录的 `KiboLauncher.exe`，首次使用时选择游戏与官方启动器路径。包内附带中文默认配置，不包含个人游戏路径、功能配置、皮肤记录、测试夹具或调试符号。

本地打包使用：

```powershell
./tools/package_release.ps1
```

## ❓ 常见问题

- **按菜单快捷键没反应？** 先让游戏窗口处于前台，确认 Core 已加载；若修改过菜单热键，使用自己设置的按键。菜单初始为显示状态。
- **某个功能是灰色或暂时无法开启？** 查看菜单给出的原因，确认已进入对应场景，并检查 `profile/` 是否与当前 Core 配套。
- **替换 DLL 后仍是旧版本？** 退出游戏后更新，再重新启动。磁盘文件替换不会更新已加载进程中的 Core。
- **中文显示异常？** 保留完整运行包中的 `locales/host/`、`assets/fonts/` 与字体许可证，重新打开启动器。
- **源码构建后找不到启动器？** 执行上面的 `cmake --install` 命令，完整运行包位于 `dist/`，启动器在其根目录。

## 💻 源码导览

| 目录或文件 | 内容 |
| --- | --- |
| [`src/features/`](src/features/) | 原生功能、菜单功能目录与兼容资料 |
| [`src/lua/`](src/lua/) | Lua 功能模块与任务调度脚本 |
| [`src/application.cpp`](src/application.cpp) | 功能状态、动作调度与数据持久化 |
| [`src/render.cpp`](src/render.cpp)、[`src/menu_draw.inl`](src/menu_draw.inl) | 游戏内渲染、输入与菜单 |
| [`src/compat/`](src/compat/) | Cabbird 加载 ABI 与兼容入口 |
| [`launcher/`](launcher/) | 启动器源码、原始手工映射实现、默认配置及语言和字体资源 |
| [`cmake/`](cmake/) | Lua、功能配置和图标的编译资源嵌入 |
| [`tools/`](tools/) | 发布打包脚本 |

## 🧾 许可与鸣谢

采用 [AGPL-3.0-only](LICENSE)，第三方声明见 [NOTICE](NOTICE)。感谢以下开源项目：

- [CabbirdAP/Kibo](https://github.com/CabbirdAP/Kibo) 与 Cabbird 开发团队 — Kibo 上游项目与基础功能
- [Cabbird](https://github.com/CabbirdAP/Cabbird) — 启动器、手工映射与兼容接口
- [Dear ImGui](https://github.com/ocornut/imgui) — 图形界面
- [MinHook](https://github.com/TsudaKageyu/minhook) — 函数 Hook
- [nlohmann/json](https://github.com/nlohmann/json) — JSON 解析
- [miniz](https://github.com/richgel999/miniz) — ZIP 解压
- [Noto Sans CJK](https://github.com/notofonts/noto-cjk) — 中文字体
