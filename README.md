# BeatMochi · 音乐桌宠

![BeatMochi 音乐桌宠](docs/cover.jpg)

一只跟着音乐节奏原地伸缩的桌宠。检测到鼓点时，角色先压低变宽，再拉高变细，最后回到原形。换一张透明 PNG，也能让自己的角色跟着音乐动起来。

**Windows x64 · Android**

- 14 个羊系角色，各有一套配色。支持本地图片和「Luma」「Echo」两种界面主题。
- 自由组合正在播放、频谱、波形、音量和主频音名五个透明组件。可更改排列、左右位置和颜色。
- 调整大小与伸缩幅度，拖动定位或锁定。设置自动保存在本地。

## 快速开始

| 平台 | 构建或运行 | 设置入口 |
| --- | --- | --- |
| [Windows](#windows) | 解压构建产物，双击 `BeatMochi.exe` | 右键桌宠或托盘图标 |
| [Android](#android) | 安装签名后的 `BeatMochi.apk`，授权悬浮窗 | 打开应用 |

在 [Releases](https://github.com/gminge/BeatMochi/releases/latest) 下载 Windows 便携包或 Android 安装包。

程序通过频谱变化识别打击声。持续的长音不会让桌宠一直拉长。升级后会保留原有设置，想体验更夸张的动作，可以把「伸缩幅度」调到 100%。

## 角色与界面

![音乐律动演示](docs/demo.gif)

桌面端右键打开「界面主题」，手机端使用设置页顶部的主题按钮，可切换「Luma」和「Echo」。主题会自动保存。选择预设时会同时应用该角色的音乐组件色和 Luma 主题色。之后可手动修改组件配色，重新选择该角色即可恢复推荐色。切换主题不会改动组件色。

presets.txt 每行按空格分隔，依次为图片标识、显示名、组件颜色、Luma 主题深色，两种颜色均为 #RRGGBB。

## Android

把构建得到的 BeatMochi.apk 复制到 Android 8.0 及以上手机安装。打开应用，点击开启桌宠，允许「显示在其他应用上层」，回到应用再次点击开启。个别系统会先显示应用列表，选择 BeatMochi。若厂商限制后台活动，需在应用管理中允许持续运行。打开设置页时悬浮窗暂时隐藏。可在应用内或运行通知关闭桌宠。

- 授予音频权限后，程序通过 Android Visualizer 的会话 0 读取系统输出的低精度波形与频谱，不启用麦克风采集、不保存音频、不联网。主频音名是估算值。
- 未授权或设备无法初始化可视化时，桌宠会保持原形，无法根据节拍伸缩或显示真实音量和音名。若设备一直返回静音或受保护的音频，图形可能保持静止。授权变更后再次点击开启桌宠。
- 「管理播放器识别」是可选功能。Android 将媒体会话访问和通知使用权关联，授权范围较广。程序只查询播放会话的应用名与歌曲名。未授权仍可使用桌宠。不同播放器提供的信息可能不同。
- 允许拖动时，悬浮区域会接收触摸。在应用内关闭拖动可锁定位置并让触摸穿透，Android 12 以上采用较低不透明度。系统可在敏感界面隐藏悬浮窗。
- 手机端的图片导入会在应用私有目录保存一份缩放副本。仅显示静态图片。支持角色推荐配色与手动选色。

### 构建 APK

准备 JDK 21、Bash、curl、sha256sum、zip 和 OpenSSL。在 Android SDK Manager 中安装 Android SDK Platform 35 和 Build-Tools 35.0.0，将 `ANDROID_HOME` 指向 SDK 根目录。也可以将 `sdkmanager` 加入 PATH，让准备脚本安装缺少的组件。

```sh
./android/setup.sh
./android/build.sh
```

脚本在项目根目录生成并验证 `BeatMochi.apk`。首次构建时生成签名密钥，默认保存在 `~/.local/share/beatpet/signing`。请单独备份密钥和密码，后续覆盖安装需要使用同一密钥。不要把签名文件提交到仓库。

## Windows

完整解压 BeatMochi-Windows-x64.zip，双击 BeatMochi.exe。适用于 Windows 10 2004（19041）及以上的 x64 系统和 Windows 11 x64。无需单独安装运行时。右键桌宠或系统托盘图标打开菜单。双击托盘图标恢复位置。Windows 版用 WASAPI 采集默认播放输出，通过系统媒体会话查询播放信息，具体使用见 windows/使用说明.txt。

### 构建 Windows 应用

安装 .NET 10 SDK，在仓库根目录执行以下命令。

```powershell
dotnet publish windows/BeatMochi.csproj -c Release -o build/win
```

运行 `build/win/BeatMochi.exe` 即可启动。运行 `BeatMochi.exe --test` 可以在当前可写目录生成测试结果和菜单预览。需要制作便携版压缩包时，可在装有 Bash、Python 3、zip 和 unzip 的环境中运行 `./windows/package.sh`。

## 兼容性

为保留升级前的设置，部分配置目录与 Android 包名仍沿用 BeatPet。不同播放器提供的曲目信息不同。未公开媒体会话的播放器可能只显示系统音频。
