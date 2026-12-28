# DualMic 快速上手 / Quick start

右上角「EN / 中文」随时切换，关闭后保留当前语言。硬件设备名沿用操作系统的名称。

1. 两台电脑接入同一个可信局域网，启动 DualMic，保持各一份实例。两端都默认监听 UDP 12000。如果端口被占用，先退出旧版 SonoBus，或在设置中另选端口。
2. 插着麦克风的电脑选「发送」，选择物理麦克风。另一台选「接收」，选择音频输出。要给 Mac 上的 ChatGPT 听写，先用 DualMic-macOS.pkg 一次安装应用和驱动。把 DualMic 输出和 ChatGPT 输入都选为 DualMic Microphone。旧 BlackHole 2ch 可留作回退。系统扬声器保持原样。
3. 接收端点击「可信设备」，选择发送端并核对地址。发送端点击「切换设备」，选择接收端。双方各确认一次。自动发现只列出对端的 DualMic。手动方式填写对方的局域网 IPv4 和对方的监听端口，确认后自动记住。
4. 与原版 SonoBus 互通时，在原版固定 UDP 端口，保持不入群、发送静音、接收不静音。DualMic 发送端手动填写地址。原版不会发布 DualMic 的设备公告。
5. 关闭窗口后继续运行。双击 Windows 托盘图标或单击 Mac 菜单栏的麦克风图标打开主界面。右键点击图标打开菜单，Mac 也可按住 Control 单击。菜单可暂停、恢复、重新连接、设置和退出。暂停会持久保存，重新打开后要明确恢复。登录自启可在设置中按需打开。

Windows 默认开启「设置 → 关闭窗口时收至托盘」。点击「×」后，任务栏上的窗口按钮会消失，双击托盘图标即可恢复窗口。关闭这个选项后，「×」和「－」都会将窗口最小化到任务栏。两种操作都不会停止音频。要停止运行，请右键托盘图标，选择「退出 DualMic」。

**验收**　发送速率应持续大于零。对着麦克风说话，查看两端电平，再用目标应用听写。网络往返时间不等于录音总延迟。仅看到已发送的包也不能证明接收应用能听清。

**故障排查**　换网卡后若出现设备不符，先核实身份，在设置中忘记旧设备，再重新配对。若没有发现设备，先手动填写 IP 和端口。Windows 版需解压至可写文件夹，所有设置和状态都在同级的 Config 和 Logs。Mac 版在 `~/Library/Application Support/DualMic/` 保存。配置包含本地设备信息，请勿公开上传。

## English

Select EN or 中文 at the top to change languages. The setting persists across restarts. Hardware names come from the OS.

Use only on a trusted private LAN. Audio is not encrypted. Run one instance per computer. Choose Send on the computer with the microphone, Receive on the other. Select the local audio device, choose the opposite endpoint from the device list or enter its private IPv4 address and UDP port (default 12000). Confirm the trusted peer on each computer. On macOS, install DualMic-macOS.pkg once. Select DualMic Microphone as the receiver output and the input in the consuming application. Keep any existing BlackHole 2ch for rollback until verified. Leave the system speaker unchanged.

On Windows, **Settings → Close to system tray** is on by default. Closing the window removes its taskbar button. Double-click the tray icon to reopen it. Turn this option off to make Close minimize to the taskbar instead. Minimize always keeps the taskbar button. Audio continues in either case.

On Mac, click the microphone icon in the menu bar to reopen DualMic. On either platform, right-click the icon (or Control-click on Mac) and select **Quit DualMic** to exit. Pause persists until resumed. Enable login startup in Settings. Verify both meters and actual dictation. If the adapter changes, verify the device before forgetting and pairing again. Keep private settings and status logs out of shared archives.

