# 给 Mac 端 AI 的编译与联调说明

目标是在 Mac mini 编译同一版本的 DualMic，先验证接收，再评估是否替代原版。保留原版程序，保留 BlackHole 2ch、系统扬声器、ChatGPT 和 ShareMouse 配置。不要重启、注销或关闭系统安全功能。

## 1. 核对来源与环境

使用 Windows 端给出的同一提交或完整离线源码包。检查 `uname -m`、`sw_vers`、`xcode-select -p`、`cmake --version`、`python3 --version`。支持 macOS 13 及以上，默认编译当前电脑的架构。GitHub Actions 同时构建 Apple Silicon 和 Intel 通用包。确认当前没有通话、录音任务后再切换接收端。

```bash
git clone --recurse-submodules https://github.com/meystack/DualMic.git
cd DualMic
git submodule update --init --depth 1
git rev-parse HEAD
git -C vendor/sonobus rev-parse HEAD
bash tools/build-macos.sh
```

子模块应为 `35f1062dab196b9838a4bb529c4bf6592b7f5987`。完整离线包可直接运行最后一行。构建包含 CTest、临时签名、签名检查与打包。若内存不足用 `JOBS=1 bash tools/build-macos.sh`。产物为 `dist/DualMic-macOS.zip`。开发构建未公证，优先在本机从源码编译，不要关闭 Gatekeeper。

## 2. 先做无损切换

- 记下原有登录项和 SonoBus 音频配置。正常退出原版，避免同一台电脑两个程序抢占 UDP 12000。暂不移除原版登录项。
- 将本机编译的 DualMic.app 放入「应用程序」。允许必要的本地网络权限。Mac 默认接收，保持监听 UDP 12000。输出选择 BlackHole 2ch。目标应用沿用 BlackHole 2ch 输入，系统输出保持原样。接收模式不应占用物理麦克风。
- 「可信设备」中核对 Windows 地址，选择并确认。如自动发现没列出，手动填 Windows 实际内网 IPv4 和对方的监听端口。Windows 是主动连接方，Mac 不必主动反连。不要加入群组。

## 3. 填写实测结果

- [ ] 记录源码提交、系统、Xcode 与 CMake 版本，确认构建、签名检查和 CTest。
- [ ] 核对双端网卡、当前 IPv4 和 UDP 端口。确认只运行一个接收端。检查 `~/Library/Application Support/DualMic/Logs/status.txt`，接收模式应为 RX，输入通道应为 0。
- [ ] 观察接收包计数持续增加。说两句话，中间停两秒。打开 QuickTime → 文件 → 新建音频录制，选 BlackHole 2ch，监听音量调低，只看电平即可。最后实测 ChatGPT 听写。
- [ ] 分别验收自动发现、手填 IP、切换语言、暂停与恢复、关闭隐藏、菜单栏打开、菜单退出、重新启动后恢复连接。
- [ ] 确认上述步骤通过后，只保留一个接收程序的登录项。真实登录自启留到下次正常登录验证。
- [ ] 若有失败，记录失败步骤和错误，不上传私人配置。退出 DualMic，恢复原版 SonoBus 监听即可回退。

请分别报告已经实测、仅编译通过和仍待验证的项目。若需改代码，先与 Windows 端同步源码提交，避免两份工程分叉。

