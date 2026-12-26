# DualMic · 双机麦克风

[![Build](https://github.com/meystack/DualMic/actions/workflows/build.yml/badge.svg)](https://github.com/meystack/DualMic/actions/workflows/build.yml)

Share one microphone with another computer on a trusted LAN. DualMic is a single-peer desktop client for Windows and macOS. One side sends, the other listens. Switch between English and Simplified Chinese without reconnecting. No account, chat, group or rendezvous server.

一支麦克风，两台电脑。右上角「EN / 中文」可直接切换语言。两端使用同一套 C++ 源码，各自选择「发送」或「接收」。关闭窗口时继续在 Windows 托盘或 macOS 菜单栏运行，选择菜单中的「退出 DualMic」才会停止。

[使用说明 / Quick start](docs/Quickstart.md) · [Mac 编译与实测](docs/Mac.md) · [交互原型 HTML](docs/preview.html) · [自动构建 / Actions](https://github.com/meystack/DualMic/actions/workflows/build.yml)

## 来源 / Upstream

DualMic 是基于 Jesse Chappell 等人开发的 **[SonoBus 1.7.2](https://github.com/sonosaurus/sonobus/tree/35f1062dab196b9838a4bb529c4bf6592b7f5987)** 修改的独立项目。上游提交固定为 `35f1062dab196b9838a4bb529c4bf6592b7f5987`，以 Git 子模块保留在 `vendor/sonobus`。这份源码树包含两套 JUCE 目录，本项目和上游的 CMake 构建都用 `deps/juce`。保留 AOO、Opus、音频处理器和直连能力，独立维护桌面界面、托盘、连接管理及系统集成。原版编辑器、聊天室和群组窗口不参与构建。

DualMic is an independent GPLv3 derivative of SonoBus 1.7.2, not an official SonoBus release. See [NOTICE](NOTICE.md), [GPLv3](LICENSE), and the original [Section 7 exception](LICENSE_EXCEPTION). Keep the corresponding source with redistributed binaries.

## 下载 / Downloads

打开 [Actions](https://github.com/meystack/DualMic/actions/workflows/build.yml)，选择与需要的提交对应的运行记录，在 Artifacts 中下载 Windows x64 或 macOS 通用包（Apple Silicon 和 Intel）。解压 GitHub 的外层包后核对 SHA-256，再解压应用包。需要登录 GitHub。每次推送 main、提交 PR、推送 v 开头的标签或手动运行都会触发编译和测试。构建产物保留 30 天。

Download the artifact for your commit from Actions, extract the outer archive, verify the checksum and unzip the app. Windows builds are unsigned. macOS builds are ad hoc signed for local testing, without Apple notarization. A green build validates compilation and policy tests. It does not verify audio between physical devices.

## 构建 / Build

```sh
git clone --recurse-submodules git@github.com:meystack/DualMic.git
cd DualMic
git submodule update --init --depth 1
```

也可使用 HTTPS 克隆。GitHub 网页的 Download ZIP 不包含子模块内容。使用完整离线源码包时可跳过 Git 步骤。

| 平台 / Host | 环境 / Prerequisites | 构建 / Command |
|---|---|---|
| Windows x64 | VS 2022 Desktop C++、Windows SDK、PowerShell 7、CMake ≥ 3.22、Python 3.9+ | `pwsh -File tools/build-windows.ps1` |
| macOS 13+ / Apple Silicon or Intel | Xcode Command Line Tools、CMake ≥ 3.22、Python 3.9+ | `bash tools/build-macos.sh` |

安装依赖后，脚本会编译、运行 CTest 并在 `dist/` 生成 ZIP 和 SHA-256。若 Windows 脚本策略由组织管理，可在允许的 PowerShell 中逐条执行脚本内的 CMake、CTest 和打包命令。不同平台使用独立构建目录。Mac 本地默认编译当前架构。运行 `ARCH="x86_64;arm64" bash tools/build-macos.sh` 可生成与 CI 一样的通用包。

## 连接与隐私 / Privacy

- 音频默认使用 UDP 12000，发现服务为 `_dualmic._udp.local.`。若网络禁止组播，手动填写另一台电脑的局域网 IPv4 和监听端口。首次配对在两端核对设备并确认。
- 设备发现会在本地公布简短设备名称、角色、随机标识和端口，在设置中可关闭。网卡地址核对只用于减少误连。**音频未加密，限定在可信局域网使用。** 不要设置公网端口映射。
- The peer address check is not authentication. Audio is unencrypted. Do not use on untrusted networks. Discovery is optional and only advertises on private IPv4 interfaces.
- 配置和当前运行状态只保存在本机。不要提交 Config、Logs、真实设备地址或录音。Mac 虚拟麦克风驱动须单独安装。

## 结构

| 路径 | 用途 |
|---|---|
| src | 共享音频处理器、连接策略、DNS-SD、角色和界面 |
| platform | Windows 与 macOS 的系统集成 |
| vendor/sonobus | 固定版本的上游源码与依赖 |
| third_party/mdns | mDNS 库及原始许可 |
| tests、tools | 策略测试、发现测试数据、构建打包 |
| docs | 使用手册、Mac 实机测试清单和 HTML 原型 |

