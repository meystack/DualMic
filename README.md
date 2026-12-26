# DualMic · 双机麦克风

[![Build](https://github.com/meystack/DualMic/actions/workflows/build.yml/badge.svg)](https://github.com/meystack/DualMic/actions/workflows/build.yml)

把一台电脑的麦克风交给另一台电脑使用。两端在同一个可信局域网内直连，支持自动发现、手填 IPv4、记住设备、断线重连、登录启动和中英文切换。关窗口后继续在 Windows 托盘或 Mac 菜单栏运行，从菜单退出才能完全停止。

DualMic streams one microphone to one paired computer on a trusted LAN. Windows stays portable. The macOS installer includes the app and the **DualMic Microphone** virtual input. No account, chat, group or rendezvous server. Audio is unencrypted.

[快速使用 / Quick start](docs/Quickstart.md) · [Mac 实机验收与回退](docs/Mac.md) · [HTML 交互预览](docs/preview.html) · [GitHub Actions](https://github.com/meystack/DualMic/actions/workflows/build.yml)

## 两台电脑怎么用

| 电脑 | 安装一次 | 日常使用 |
|---|---|---|
| Windows x64 发送端 | 解压 `DualMic-Windows-x64.zip` 到可写目录 | 打开 DualMic.exe，选「发送」和物理麦克风 |
| macOS 13+ 接收端 | 用一个 `DualMic-macOS.pkg` 安装应用与虚拟驱动 | 选「接收」及 DualMic Microphone，在 ChatGPT 等应用中选择同名输入 |

先在两端核对并信任对方，默认 UDP 12000。若组播被限制，在设备页手填对方的局域网 IPv4 和端口。双方都能切换角色，内置虚拟麦克风仅随 Mac 包提供。音频设备名称由系统提供，界面右上角可切换 EN / 中文。

全新安装 Mac 版无需再安装 BlackHole。升级时可保留已有的 BlackHole 2ch，先在新版上完成实机验收。旧的手动选择可在接收页重新选回。系统扬声器保持原样。安装需要管理员权限，首次加载可能需要在空闲时重新启动 Core Audio。安装包不会自行终止音频服务或移除第三方驱动。

## 直接发给 AI 的构建指令

把下面整段复制给有本机终端权限的 AI 即可。默认只构建和测试。需要在 Mac 上安装、切换和验收时，另附 [Mac 实机指令](docs/Mac.md)。

```text
请在本机从 https://github.com/meystack/DualMic.git 编译 DualMic。
先确认系统、CPU 和依赖。用一个新的目录克隆，保留已有工作区以及正在运行的版本。
git clone --recurse-submodules https://github.com/meystack/DualMic.git
cd DualMic
git submodule update --init --depth 1
git rev-parse HEAD
git submodule status
核对 README 的两个上游版本，阅读 NOTICE.md。
Windows x64 执行 pwsh -File tools/build-windows.ps1。
macOS 13+ 执行 bash tools/build-macos.sh，默认编译本机架构。
运行 tests/mac_sources.py 并确认 CTest 全通过。报告提交、架构、构建命令、产物位置和 SHA-256。
Mac 端还要确认驱动回环自测、应用和驱动签名、PKG 解包检查都通过。
若失败，报告首条实际错误及修复结果。没有实测时不要把构建成功写成听写成功。
不要更改系统音频、卸载驱动、覆盖现用程序或公开私人配置。
```

## 手动构建 / Build from source

```sh
git clone --recurse-submodules https://github.com/meystack/DualMic.git
cd DualMic
git submodule update --init --depth 1
git submodule status
```

维护者可以使用 SSH 地址 `git@github.com:meystack/DualMic.git`。GitHub 网页的 Download ZIP 缺少子模块内容。不要在子模块内直接拉取最新分支，使用当前提交记录的版本。

| 平台 | 依赖 | 命令与输出 |
|---|---|---|
| Windows x64 | VS 2022 Desktop C++、Windows SDK、PowerShell 7、CMake ≥ 3.22、Python ≥ 3.9 | `pwsh -File tools/build-windows.ps1` → `dist/DualMic-Windows-x64.zip` |
| macOS 13+，Intel 或 Apple Silicon | Xcode Command Line Tools、CMake ≥ 3.22、Python ≥ 3.9、pkgbuild | `bash tools/build-macos.sh` → `dist/DualMic-macOS.pkg` |

Mac 本机默认使用当前架构。通用包使用 `ARCH="x86_64;arm64" bash tools/build-macos.sh`。内存不足可加 `JOBS=1`。两端分别使用 build 和 build-mac 构建目录。各包旁有同名 `.sha256` 文件。

[自动工作流](.github/workflows/build.yml) 在推送 main、提交 PR、推送 v 开头的标签或手动触发时运行。在对应提交的 Actions 页面登录并下载 Artifacts，解压外层 ZIP，核对校验值。产物保留 30 天。Windows 绿色版没有厂商签名。Mac 的应用与驱动使用临时签名，PKG 没有 Developer ID 签名或 Apple 公证，适合本地开发验证。建议在自己的 Mac 上从源码构建，不要关闭 Gatekeeper 或 SIP。

Build with the commands above. The Mac script runs in-process HAL tests, signs both bundles ad hoc, creates one installer, then expands it and validates the payload, signatures and CPU slices. The PKG is unsigned and unnotarized. Run `bash tools/check-macos.sh` after installation to check the actual HAL devices. Physical audio and dictation require a separate live test.

## 技术和数据流 / Architecture

```text
物理麦克风 → JUCE 音频设备 → Opus / AOO → 局域网 UDP
                                          ↓
应用的麦克风输入 ← DualMic Microphone ← Core Audio HAL ← DualMic 接收端
```

- **音频**。共享 C++17、JUCE 7.0.8 和 SonoBus 音频处理器。使用 AOO 与 Opus 做点对点传输。Windows 使用 WASAPI 共享模式，Mac 使用 Core Audio。发送端主动连接，接收端不回传本地麦克风。
- **设备发现**。通过 [mdns](https://github.com/mjansson/mdns/tree/a569c4759bd47e0f2a7bfc4d4c19620445782806) 发布 `_dualmic._udp.local.` 服务，使用 UDP 5353。发现只提供候选项。确认后记住对端，检查局域网地址、端口和网卡。局域网会看到设备简称、角色、随机标识和端口，可在设置中关闭发现。
- **Mac 驱动**。在构建目录生成独立的 AudioServerPlugIn，双声道、48 kHz。系统看到输入 DualMic Microphone，接收端按 UID 访问隐藏的输出 DualMic Link。JUCE 仅在本项目的构建副本中增加识别逻辑。两端走独立设备标识，原版 BlackHole 可以并存。
- **验证**。CTest 覆盖地址过滤和输出选择，`tests/mac_sources.py` 检查源码生成。Mac 构建再测试工厂、设备 UID、通道方向和立体声回环。安装后的 HAL 检查、真人说话、电平与听写单独验收。

## 两个上游项目和授权 / Upstream and licensing

DualMic 是独立修改并按 [GNU GPL v3](LICENSE) 发布的项目，由以下两个上游项目派生。详细声明在 [NOTICE.md](NOTICE.md)。

| 上游及固定提交 | 使用内容 | 许可 |
|---|---|---|
| [SonoBus 1.7.2](https://github.com/sonosaurus/sonobus/tree/35f1062dab196b9838a4bb529c4bf6592b7f5987) · Jesse Chappell 等 | `vendor/sonobus`，音频处理器、AOO、Opus 与 deps/juce。保留直连，独立实现界面、托盘、配对和系统集成 | [GPLv3](https://github.com/sonosaurus/sonobus/blob/35f1062dab196b9838a4bb529c4bf6592b7f5987/LICENSE) 和上游 [第 7 条附加许可](LICENSE_EXCEPTION) |
| [BlackHole v0.7.3](https://github.com/ExistentialAudio/BlackHole/tree/fd80bb03a7e64de91f95698acff67168d28ab195) · Existential Audio Inc. | `vendor/blackhole`，仅基于源代码构建 Mac 虚拟音频驱动。使用 DualMic 名称、图标、工厂 UUID、设备 UID 和独立安装路径 | [源码 GPLv3 及品牌说明](https://github.com/ExistentialAudio/BlackHole/blob/fd80bb03a7e64de91f95698acff67168d28ab195/LICENSE) |

BlackHole 固定提交的 Git 标签为 v0.7.3，上游 VERSION 文件仍写作 0.7.1。复现构建请以子模块提交为准。

两个上游的许可范围各自独立。SonoBus 的附加许可不扩展到 BlackHole。保留版权与修改说明，分发时同时提供本版本对应的完整源码、两个固定子模块、构建脚本及许可。项目未使用 BlackHole 官方二进制、安装器、商标图标或包装素材。其他依赖分别遵循自身许可。

DualMic is an independent GPLv3 derivative of SonoBus and the BlackHole driver source. The SonoBus exception applies only to the upstream material it covers. Preserve all notices and supply matching source with both pinned dependencies and build scripts when redistributing binaries.

## 连接与隐私

**音频未加密，只在可信局域网内使用。** 网卡核对可以降低误连概率，无法替代身份认证。不要将端口映射到公网。Windows 配置和状态位于程序旁的 Config、Logs，Mac 位于 `~/Library/Application Support/DualMic/`。公开问题报告前移除私人地址、配置、日志和录音。
