# Alien Tools 中文汉化版

轻量级的外星人（Alienware）与戴尔 G 系列灯光、风扇、电源模式与系统监控工具集，无需安装臃肿的 AWCC（Alienware Command Center）即可轻松掌控硬件！

本项目基于开源项目 [T-Troll/alien-tools](https://github.com/T-Troll/alien-tools) 进行完整简体中文汉化，并内置 UTF-8 运行时支持与 GitHub Actions 自动化构建。

## 包含工具

- **AlienRGB Control (`alienrgb-gui.exe`)** — 约 500KB 的 AWCC 轻量替代工具，支持硬件与软件灯效（静态颜色、系统事件监控、屏幕流光 Ambient、音频律动 Haptics、网格特效）、风扇曲线、温度监控、电源模式、配置文件自动切换等全部功能。
- **Alien Monitor (`alien-mon.exe`)** — 系统传感器监控工具，可将 CPU/GPU/风扇/温度/功耗等关键指标以数字图标显示在系统托盘中，并支持阈值高亮与报警。
- **AlienFan GUI (`alienfan-gui.exe`)** — 独立的风扇与电源控制工具，支持按任意温度传感器自定义风扇曲线、切换系统电源模式 / G-Mode、调整 TCC 与 XMP 等。
- **AlienRGB-CLI (`alienrgb-cli.exe`)** — 命令行灯光控制工具，便于脚本自动化控制灯光与查看状态。
- **AlienFan-CLI (`alienfan-cli.exe`)** — 命令行风扇与电源控制工具，支持查询转速/温度、解锁风扇、检测最大增益、设置电源模式/G-Mode/TCC/XMP 等。
- **LightFX (`LightFX.dll`)** — 戴尔 LightFX 灯光接口模拟器，基于底层 SDK 实现完整 API，可兼容支持 AlienFX/LightFX 的游戏。
- **Alien-Config (`alien-config.cmd`)** — 配置备份、恢复与清理脚本，直接双击或在命令行运行可查看用法。

## 工作原理

- **灯光控制**：直接通过 USB HID / ACPI 与硬件通信，无需安装额外驱动。响应更快（老款最高 20cps，新款最高 120cps），支持分区编组、按运行游戏/应用/电源状态/快捷键自动切换配置文件。
- **风扇与电源控制**：不直接读写危险的 EC 寄存器，而是调用与官方 AWCC 相同的 Alienware ACPI BIOS 接口。BIOS 仍保留底层保护，安全且通用（支持绝大多数 Alienware 及 Dell G 系列笔记本与台式机）。

## 系统要求

- Windows 10 1903 及以上版本（64 位），完美支持 Windows 11。
- 配备 Alienware 灯光设备或 Alienware ACPI BIOS（风扇控制）。

## 安装与使用

1. 前往本仓库的 [Releases](https://github.com/yhxglsa2016/alien-tools-zh/releases) 或 [Actions](https://github.com/yhxglsa2016/alien-tools-zh/actions) 下载最新构建的压缩包 `alien-tools-zh-x64.zip`。
2. 解压到任意目录即可使用（如杀毒软件误报，请将程序目录加入白名单）。
3. **Intel 平台可选**：将 `DPTF` 目录中的文件复制到 `<Windows目录>\System32\drivers\DriverData\Intel\DPTF\dv\` 以启用更完整的传感器支持。
4. 首次使用灯光控制时，运行 `alienrgb-gui.exe`，在「灯效设置 -> 设备与网格」中点击「检测设备」或手动分配灯光名称。
5. **屏幕流光（Ambient）可选**：屏幕采集依赖 DirectX 运行库（如系统缺少请安装 DirectX End-User Runtime）。
6. **风扇最大增益校准（推荐）**：在风扇界面选中风扇后点击「检测最大增益」，或执行 `alienfan-cli setover`。

## 权限说明

- `alienfan-gui`、`alienfan-cli` 始终需要管理员权限（与 ACPI BIOS 硬件通信）。
- `alienrgb-gui` 在启用「禁用 AWCC 服务」或「启用风扇控制」时需要管理员权限。
- `alien-mon` 在启用「Intel 传感器」或「外星人传感器」时需要管理员权限。
- `alienrgb-cli` 无需管理员权限即可运行。

## 从源码构建

本项目已配置 GitHub Actions 自动构建（`.github/workflows/build.yml`），也可在本地使用 Visual Studio 2022 / 2026 打开 `alien-tools.sln` 构建 `Release | x64` 配置。

## 开源许可与致谢

本项目遵循 **MIT 许可证**。

- 原项目与核心开发：[T-Troll/alien-tools](https://github.com/T-Troll/alien-tools)
- 原项目致谢列表请参阅上游仓库，向所有贡献者致敬。
