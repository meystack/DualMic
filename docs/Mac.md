# Mac 端 AI 操作单 · DualMic 2.2

目标是在这台 Mac 上用一个 PKG 安装 DualMic.app 和 DualMic.driver。Windows 已能发送，保持该端不动。保留已调通的 BlackHole 2ch 和原接收程序，直到新路径通过实测。**本地已有代码或修复时先保存，不能覆盖未提交改动。**

## 1. 保护当前可用的设置

- 记录原版应用路径和版本、登录项、实际 IP、UDP 端口、当前系统输入和输出、ChatGPT 输入、BlackHole 2ch 安装方式及其他使用它的应用。记录本机即可，不要上传。
- 保存 `~/Library/Application Support/DualMic/` 和当前可用的应用副本。备份移出 /Applications。若之前有 DualMic.driver 也备份，只在本地保存。
- 不改 ShareMouse、Windows 或系统扬声器。不建群组。不重启或注销，不关闭 Gatekeeper、SIP 或防火墙。通话、录音及听写期间只构建，不切换设备。

## 2. 从同一份源码编译

检查 `sw_vers`、`uname -m`、`xcode-select -p`、`xcrun --find clang`、`cmake --version`、`python3 --version`、`pkgbuild`。需 macOS 13+、Xcode Command Line Tools、CMake 3.22+ 和 Python 3.9+。已取得源码时不要重复克隆。

```bash
git clone https://github.com/meystack/DualMic.git
cd DualMic
# 若交接指定了提交，先按交接记录执行 git checkout --detach <提交>
git submodule update --init --depth 1
git rev-parse HEAD
git submodule status
python3 tests/mac_sources.py -v
ARCH="$(uname -m)" bash tools/build-macos.sh
(cd dist && shasum -a 256 -c DualMic-macOS.sha256)
```

核对 README 所列的两个子模块。若现有 Mac 版本含本地修改，先比较差异，必要时在独立工作目录合并后测试。构建不需要管理员权限。内存不足可用 `JOBS=1`。确认 CTest、HAL 工厂、UID、通道方向和双声道回环自测、应用与驱动的临时签名、PKG 展开和架构检查均通过。

## 3. 安装和验证驱动

1. 通过校验后，确认可以短暂中断接收。从菜单正常退出正在运行的旧接收程序，避免争用 UDP 12000。先不要移除原有驱动或登录项。
2. 运行 `open dist/DualMic-macOS.pkg`，通过系统安装器安装，由本人完成管理员授权。此 PKG 为本地构建，应用和驱动为临时签名，安装包未经 Developer ID 签名和公证。安装到 /Applications/DualMic.app 和 /Library/Audio/Plug-Ins/HAL/DualMic.driver。不要单独启动 build-mac 里的 app 代替安装。
3. 执行 `bash tools/check-macos.sh`。若新设备尚未出现，先核对安装收据、路径、权限和签名。若必须重载 Core Audio，应先说明所有应用的声音会短暂中断，待本人同意且没有录音或通话时再处理。不要自动强杀音频服务或重启整机。
4. 检查工具需显示两行，分别为可见输入 `hidden=0 input=2 output=0` 和隐藏写入端 `hidden=1 input=0 output=2`，两者均为 48000 Hz 且名称匹配。系统输入列表有 **DualMic Microphone**，普通系统输出列表不应出现 DualMic Link。检查原扬声器仍为默认输出。此项只证明 HAL 枚举成功。

## 4. 在实际设备上逐项验收

- [ ] 用 `open /Applications/DualMic.app` 打开，检查单实例。选择「接收」与 UDP 12000，输出选「DualMic Microphone」。这是应用内显示的名称，对应隐藏写入端。允许必要的本地网络权限。
- [ ] 点击「可信设备」，核对 Windows 身份和地址。若已有配对，不要随意忘记。测试自动发现与手填对方的私有 IPv4 和端口。Mac 等待 Windows 主动连接。
- [ ] 连续观察 `~/Library/Application Support/DualMic/Logs/status.txt`，确认 `Role=RX`、`LocalUDP=12000`、`InputChannels=0`、`SendActive=0`、`ReceiveActive=1`、`Device=DualMic Microphone`、`Hz=48000`，音频包和字节数持续增加。仍显示 BlackHole 2ch 时只能算旧路线正常。
- [ ] 在 QuickTime 新建音频录制并选择 DualMic Microphone，调低监听音量。请本人从 Windows 麦克风说两句话，中间停两秒。比较接收端和 QuickTime 的电平，无需保存录音。
- [ ] 将 ChatGPT 的麦克风改为 DualMic Microphone，仅在应用跟随系统输入且确有必要时切换系统输入。本人完成实际听写，不发送消息。暂停再恢复接收，核对电平随之停止和恢复，排除其他物理麦克风或旧驱动代收。
- [ ] 验证中文与英文、关窗口留在菜单栏、菜单打开和退出、重复启动保持单实例。完全退出再打开，确认重新连接并恢复听写。核对只需一个接收程序的登录项，真实登录验证留到下次正常登录。

## 5. 通过后迁移，失败时回退

**只有上述新路径验证全部成功、确认其他应用无需旧驱动，且用户已授权卸载时，才单独卸载原来的 BlackHole 2ch。** 检查安装来源，使用对应的官方 2ch 卸载器或对应的 Homebrew cask。不要按通配符删除任何驱动。保留其他声道版本。卸载后重新检查两条 UID、接收、听写和默认扬声器。任一关键项未测时保留旧驱动并说明原因。新装 DualMic 无需另外安装 BlackHole。

若失败，在 DualMic 接收页切回 BlackHole 2ch，并恢复目标应用原输入。必要时退出新版，恢复备份的程序、配置和登录项，确认原路径恢复。不要使用清理脚本移除原版 BlackHole。

需要卸载本项目时，先在设置中关闭登录启动并退出 DualMic。用 `bash drivers/macos/uninstall.sh` 预览，确认移除的是本项目后才运行 `sudo bash drivers/macos/uninstall.sh --remove`。已安装的副本位于 `/Applications/DualMic.app/Contents/Resources/uninstall.sh`。脚本核对安装收据和两个标识，仅删除 DualMic.app 和 DualMic.driver 并清理收据，保留用户配置和其他驱动。

请按「已通过 / 未通过 / 未测试」汇报提交、架构、编译、驱动加载、实际设备、收包速率、真人听写、退出重连、登录项及旧驱动是否保留。若需修复，保留本地 diff，未经授权不推送。
