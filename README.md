# BeatMochi · 音乐桌宠

![BeatMochi 音乐桌宠](docs/cover.jpg)

一只会跟着系统声音伸缩的桌宠。鼓点落下时拉高变细，回弹时压低变宽。换一张透明 PNG，也能让自己的角色跟着音乐动起来。

**Linux · Windows x64 · Android**

- 14 个羊系角色，各有一套配色。支持本地图片和「Luma」「Echo」两种界面主题。
- 自由组合正在播放、频谱、波形、音量和主频音名五个透明组件。可更改排列、左右位置和颜色。
- 调整大小与伸缩幅度，拖动定位或锁定。设置自动保存在本地。

## 快速开始

| 平台 | 构建或运行 | 设置入口 |
| --- | --- | --- |
| [Linux](#linux) | 安装依赖后执行 `./run.sh` | 右键桌宠 |
| [Windows](#windows) | 解压构建产物，双击 `BeatMochi.exe` | 右键桌宠或托盘图标 |
| [Android](#android) | 安装签名后的 `BeatMochi.apk`，授权悬浮窗 | 打开应用 |

仓库只包含源代码和资源。下方有各平台的构建说明。

## 角色与界面

![音乐律动演示](docs/demo.gif)

| Luma | Echo | 角色配色 |
|:---:|:---:|:---:|
| ![Luma 菜单](docs/meadow.png) | ![Echo 菜单](docs/frost.png) | ![角色菜单](docs/gallery.png) |

桌面端右键打开「界面主题」，手机端使用设置页顶部的主题按钮，可切换「Luma」和「Echo」。主题会自动保存。选择预设时会同时应用该角色的音乐组件色和 Luma 主题色。之后可手动修改组件配色，重新选择该角色即可恢复推荐色。切换主题不会改动组件色。

presets.txt 每行按空格分隔，依次为图片标识、显示名、组件颜色、Luma 主题深色，两种颜色均为 #RRGGBB。

## Linux

在项目目录运行 `./run.sh` 编译并启动。编译后也可以直接运行 `./build/beatmochi`。

Ubuntu / Debian 依赖

```sh
sudo apt install build-essential cmake qt6-base-dev qt6-image-formats-plugins qt6-svg-dev pulseaudio-utils playerctl
```

需要 PulseAudio 或 PipeWire 的 PulseAudio 兼容服务。有 DISPLAY 时默认使用 X11 / XWayland，适合 Hyprland 浮窗。纯 Wayland 可尝试 `QT_QPA_PLATFORM=wayland ./run.sh`，需安装 qt6-wayland，浮动、位置和置顶由合成器决定。

### 操作

- 右键打开设置。在“桌宠大小”里选择预设或自定义 80–500 像素。默认允许左键拖动，取消勾选“允许左键拖动”即可锁定位置，右键仍可解锁。
- 拖入本地图片或选择文件更换外观。支持 Qt 可读取的格式，推荐透明 PNG。动图只显示首帧。程序记住原图路径，请保留原文件。
- 右键分别勾选五个组件，可全部隐藏。用“将组件移到顶部”调整顺序，也可以切换左右、修改颜色、大小、伸缩幅度。
- 设置保存在 ~/.config/BeatPet/BeatPet.conf（遵循 XDG_CONFIG_HOME）。关闭程序后删除该文件可重置。

### 音频原理

parec 监听默认输出的 monitor，包含通知、网页和其他应用的混合声音。样本在内存中分析，不保存录音。切换耳机或扬声器后可右键重新连接默认音频输出。用 pactl get-default-sink 检查服务。

playerctl 每 1.5 秒查询 MPRIS 元数据，优先显示正在播放的播放器。可用 playerctl -l 查看播放器是否公开接口。未提供元数据时仍可随系统声音伸缩。

音量为 RMS 分贝值，频谱采用 2048 点加窗 FFT。主频音名按约 47 至 4200 Hz 内最强谱峰估算，和弦、谐波、鼓声均可能影响结果。

### 测试

编译后运行 `ctest --test-dir build --output-on-failure`，检查静音和 440 Hz 信号，并在 build/preview.png 生成全组件预览。

## Android

把构建得到的 BeatMochi.apk 复制到 Android 8.0 及以上手机安装。打开应用，点击开启桌宠，允许「显示在其他应用上层」，回到应用再次点击开启。个别系统会先显示应用列表，选择 BeatMochi。若厂商限制后台活动，需在应用管理中允许持续运行。打开设置页时悬浮窗暂时隐藏。可在应用内或运行通知关闭桌宠。

- 授予音频权限后，程序通过 Android Visualizer 的会话 0 读取系统输出的低精度波形与频谱，不启用麦克风采集、不保存音频、不联网。主频音名是估算值。
- 未授权或设备无法初始化可视化时，使用播放状态驱动示意律动，无法得出真实音量和音名。若设备一直返回静音或受保护的音频，图形可能保持静止。授权变更后再次点击开启桌宠。
- 「管理播放器识别」是可选功能。Android 将媒体会话访问和通知使用权关联，授权范围较广。程序只查询播放会话的应用名与歌曲名。未授权仍可使用桌宠。不同播放器提供的信息可能不同。
- 允许拖动时，悬浮区域会接收触摸。在应用内关闭拖动可锁定位置并让触摸穿透，Android 12 以上采用较低不透明度。系统可在敏感界面隐藏悬浮窗。
- 手机端的图片导入会在应用私有目录保存一份缩放副本。仅显示静态图片。支持角色推荐配色与手动选色。

### 在 Linux 重新打包

需要 Java 21、keytool、curl、zip、unzip 和 openssl。首次执行 ./android/setup.sh 获取 Android 35 平台、构建工具和 ECJ。之后执行 ./android/build.sh 生成并验证 BeatMochi.apk。签名文件和密码保存在 `$XDG_DATA_HOME/beatpet/signing`（默认 ~/.local/share/beatpet/signing），请私下备份，后续覆盖安装需要同一密钥。不要分发签名文件。

## Windows

完整解压 BeatMochi-Windows-x64.zip，双击 BeatMochi.exe。适用于 Windows 10 2004（19041）及以上的 x64 系统和 Windows 11 x64。无需单独安装运行时。右键桌宠或系统托盘图标打开菜单。双击托盘图标恢复位置。Windows 版用 WASAPI 采集默认播放输出，通过系统媒体会话查询播放信息，具体使用见 windows/使用说明.txt。

在 Linux 上重新打包可使用 .NET 10 SDK、Python 3 和 zip / unzip，执行 ./windows/package.sh。Windows 上也可以直接执行 dotnet publish windows/BeatMochi.csproj -c Release -o build/win。资源直接嵌入 EXE 中。运行 BeatMochi.exe --test 可在当前可写目录生成 check.txt、角色与菜单预览，验证图片和测试信号。

## 兼容性

为保留升级前的设置，部分配置目录与 Android 包名仍沿用 BeatPet。不同播放器提供的曲目信息不同。未公开媒体会话的播放器可能只显示系统音频。
