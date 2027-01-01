# Alien Tools 中文汉化版

轻量级的外星人（Alienware）与戴尔 G 系列灯光、风扇、电源模式与系统监控工具集，无需安装臃肿的 AWCC（Alienware Command Center）即可轻松掌控硬件！

本项目基于开源项目 [T-Troll/alien-tools](https://github.com/T-Troll/alien-tools)（上游基线：`v10.2.1` / `972ae7f`）进行完整简体中文汉化，并内置 Windows UTF-8 运行时清单与 GitHub Actions 云端透明构建。

---

## 重要声明（使用前请阅读）

> [!IMPORTANT]
> **非官方汉化分支声明**：本项目为第三方社区简体中文汉化版，与原项目作者 **T-Troll** 以及 **Dell / Alienware 官方**无任何隶属关系。本项目仅做界面/文案汉化、UTF-8 中文显示兼容及自动化构建打包，不修改底层硬件通信逻辑。
>
> 如遇到**汉化错漏、文字截断、中文乱码或本仓库构建包问题**，请直接在本仓库 [Issues](https://github.com/yhxglsa2016/alien-tools-zh/issues) 反馈，**请勿将汉化版问题提交到上游英文仓库**。

> [!WARNING]
> **杀毒软件误报与透明构建说明**：
> - 由于工具集涉及 ACPI BIOS 硬件通信、全局键盘钩子（快捷键与无操作自动熄灯）以及停止 AWCC 服务，且个人构建**未购买商业代码签名证书**，Windows SmartScreen、Microsoft Defender、火绒、360 等安全软件可能会拦截或误报风险。
> - 本仓库所有发布文件均由 **GitHub Actions 直接基于公开源码云端编译生成**，无任何人工二次打包。您可随时查阅 [构建工作流](.github/workflows/build.yml) 与 [Actions 编译日志](https://github.com/yhxglsa2016/alien-tools-zh/actions)，并对照随包提供的 `SHA256SUMS.txt` 校验文件完整性：
>   ```powershell
>   Get-FileHash .\alien-tools-zh.msi, .\alien-tools-zh-x64.zip -Algorithm SHA256
>   ```
> - 如遇误报，请将解压后的程序目录添加至杀毒软件信任区/白名单。

> [!CAUTION]
> **硬件控制免责声明**：风扇温控曲线、强制风扇控制、TCC 温度墙、内存 XMP 与电源模式切换均属于底层硬件控制功能（通过官方 ACPI BIOS 接口实现）。请充分了解参数含义后再作调整；因不当配置、强制锁速或超频导致的过热降频、系统不稳定或硬件异常，风险由使用者自行承担。

---

## 包含工具

- **AlienRGB Control (`alienrgb-gui.exe`)** — 约 500KB 的 AWCC 轻量替代工具，支持硬件与软件灯效（静态颜色、系统事件监控、屏幕流光 Ambient、音频律动 Haptics、网格特效）、风扇曲线、温度监控、电源模式、配置文件自动切换等全部功能。
- **Alien Monitor (`alien-mon.exe`)** — 系统传感器监控工具，可将 CPU/GPU/风扇/温度/功耗等关键指标以数字图标显示在系统托盘中，并支持阈值高亮与报警。
- **AlienFan GUI (`alienfan-gui.exe`)** — 独立的风扇与电源控制工具，支持按任意温度传感器自定义风扇曲线、切换系统电源模式 / G-Mode、调整 TCC 与 XMP 等。
- **AlienRGB-CLI (`alienrgb-cli.exe`)** — 命令行灯光控制工具，便于脚本自动化控制灯光与查看状态。
- **AlienFan-CLI (`alienfan-cli.exe`)** — 命令行风扇与电源控制工具，支持查询转速/温度、解锁风扇、检测最大增益、设置电源模式/G-Mode/TCC/XMP 等。
- **LightFX (`LightFX\x64\LightFX.dll` & `LightFX\x86\LightFX.dll`)** — 戴尔 LightFX 灯光接口模拟器（提供 64 位与 32 位版本），基于底层 SDK 实现完整 API，可兼容支持 AlienFX/LightFX 的游戏。
- **Alien-Config (`alien-config.cmd`)** — 注册表配置备份、恢复与清理脚本，命令行无参数运行可查看用法。

## 工作原理

- **灯光控制**：直接通过 USB HID / ACPI 与硬件通信，无需安装额外驱动。响应更快（老款最高 20cps，新款最高 120cps），支持分区编组、按运行游戏/应用/电源状态/快捷键自动切换配置文件。
- **风扇与电源控制**：不直接读写危险的 EC 寄存器，而是调用与官方 AWCC 相同的 Alienware ACPI BIOS 接口。BIOS 仍保留底层安全保护，安全且通用（支持绝大多数 Alienware 及 Dell G 系列笔记本与台式机）。

## 系统要求与配置兼容性

- **操作系统**：**Windows 10 1903 及以上版本（64 位）**，完美支持 **Windows 11**（需 1903+ 以支持系统级 UTF-8 清单，彻底避免中英文系统乱码）。
- **硬件要求**：配备 Alienware 灯光设备或 Alienware ACPI BIOS（风扇控制）。
- **与英文原版共用注册表**：汉化版与上游原版使用完全相同的注册表路径（`HKCU\Software\Alienfx_SDK`、`Alienfan`、`Alienfxgui`、`Alienfxmon`）：
  - 从英文原版切换前，建议先运行 `alien-config.cmd backup` 备份原有配置；如之前通过原版 `.msi` 安装，建议先在系统「应用与功能」中卸载原版后再安装汉化版 `.msi`。
  - 若此前已保存过英文版配置，旧的配置文件名（如 `Default`）、电源模式名（如 `Manual`）及自定义传感器名会沿用已保存的名称，手动重命名或清空配置后即可显示默认中文名称。

## 安装与新手快速上手

1. **下载与安装**：前往本仓库 [Releases](https://github.com/yhxglsa2016/alien-tools-zh/releases) 或 [Actions](https://github.com/yhxglsa2016/alien-tools-zh/actions) 下载所需版本及 `SHA256SUMS.txt` 并校验哈希：
   - **安装版（推荐）**：运行 `alien-tools-zh.msi`，按中文向导选择安装目录（默认 `%LocalAppData%\Alien Tools`），自动创建开始菜单快捷方式并支持后续覆盖升级/一键卸载。
   - **绿色版**：解压 `alien-tools-zh-x64.zip` 到任意目录即可直接运行。
2. **首次配置灯光（必做）**：运行 `alienrgb-gui.exe`，进入「灯效设置 → 设备与网格」，点击「检测设备」选择与您完全一致的型号，或手动点亮并命名各灯光区域。
3. **校准风扇最大增益（强烈推荐）**：进入风扇控制界面，选中风扇后点击「检测最大增益」（或管理员命令行执行 `alienfan-cli setover`），等待自动测试完成，即可准确换算风扇百分比与超频上限。
4. **Intel 平台传感器增强（可选）**：将压缩包内 `DPTF` 目录的文件复制到 `C:\Windows\System32\drivers\DriverData\Intel\DPTF\dv\`。
5. **屏幕流光（Ambient）依赖（可选）**：仅屏幕流光功能依赖 DirectX 运行库（如提示缺少组件请安装 [DirectX End-User Runtime](https://www.microsoft.com/en-us/download/details.aspx?id=35)）。
6. **游戏 LightFX 联动（可选）**：64 位游戏将 `LightFX\x64\LightFX.dll`（32 位游戏用 `LightFX\x86\LightFX.dll`）复制到游戏目录或系统目录即可。
7. **更多温度传感器（可选）**：安装并后台运行 `Libre Hardware Monitor` 后再启动风扇控制程序，可识别更多硬件温度传感器。

## 常见问题排查

- **灯光系统偶发卡死/无响应**：彻底关机或休眠，拔掉包括电源适配器在内的所有外接连线，等待约 15 秒直至所有灯光熄灭后重新开机。
- **连接外星人显示器时启动卡顿超过 6 秒**：拔插显示器 USB 上行线或在显示器 OSD 菜单中恢复出厂设置（部分显示器固件 Bug）。
- **关于管理员权限**：
  - `alienfan-gui`、`alienfan-cli` 始终需要管理员权限（与 ACPI BIOS 通信）。
  - `alienrgb-gui` 在勾选「禁用 AWCC 服务」或「启用风扇控制」时需要管理员权限。
  - `alien-mon` 在勾选「启用 Intel 传感器」或「启用外星人传感器」时需要管理员权限。
  - `alienrgb-cli` 无需管理员权限即可运行。

## 从源码构建与发布

- **云端构建**：本项目已配置 [.github/workflows/build.yml](.github/workflows/build.yml)，推送至 `master` 分支自动编译并生成 `alien-tools-zh.msi` 与 `alien-tools-zh-x64.zip`；推送 `v*` 格式标签（如 `v10.2.1-zh.1`）将自动创建 GitHub Release 并附带安装包、压缩包与 `SHA256SUMS.txt`。
- **本地构建**：使用 Visual Studio 2022 / 2026 打开 [alien-tools.sln](alien-tools.sln)，选择 `Release | x64` 配置即可编译。
- **同步上游更新**：
  ```bash
  git remote add upstream https://github.com/T-Troll/alien-tools.git
  git fetch upstream
  ```

## 开源许可与致谢

本项目严格遵循上游 **MIT 许可证**（详见 [LICENSE](LICENSE)）。

- **原项目作者与核心开发**：[T-Troll/alien-tools](https://github.com/T-Troll/alien-tools)
- 原项目所有底层 SDK、算法及测试贡献者请参见上游仓库致谢列表，向所有开源贡献者致敬。
