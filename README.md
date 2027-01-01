# FreeBuds SE 3 Desktop

在 Windows 上查看华为 FreeBuds SE 3 左耳、右耳和充电盒的电量。耳机连接后，点一下系统托盘里的耳机图标就能看到三项读数。

**[下载 Windows x64 版](https://github.com/xishitang1-jpg/FreeBuds-SE3-Desktop/releases/latest)** · [使用说明](docs/使用说明.txt) · [反馈问题](https://github.com/xishitang1-jpg/FreeBuds-SE3-Desktop/issues) · [MIT 许可](LICENSE)

## 🔍 界面预览 · Preview

| 浅色主题 · Light theme | 深色主题 · Dark theme |
| :---: | :---: |
| ![浅色主题下，耳机和充电盒旋转，电量面板滑出后重新滑入](docs/preview-light.webp) | ![深色主题下，耳机和充电盒旋转，电量面板滑出后重新滑入](docs/preview-dark.webp) |

动图使用演示电量，以 30 帧/秒循环播放。[查看静态对比图](docs/preview.png)

## 开始使用

1. 在 Windows 10 或 11 的蓝牙设置里配对并连接 **HUAWEI FreeBuds SE 3**。
2. 在发布页下载文件名以 `Windows-x64.zip` 结尾的压缩包。解压后双击 `FreeBudsSE3.exe`，无需安装或管理员权限。程序未签名，Windows 可能会提示发布者未知。
3. 保持充电盒开盖，至少留一只耳机在盒内，点击卡片中央刷新。卡片收起后，单击托盘里的蓝色耳机图标即可再次查看。

**充电盒电量由耳机转报**，可能保留上一次开盖或入盒时的读数。将鼠标悬停在充电盒上可查看读数来源。短横线表示暂时没有可靠读数。

## 日常操作

| 想要做什么 | 操作 |
| --- | --- |
| 查看电量 | 单击托盘图标打开面板，悬停查看文字读数 |
| 手动刷新 | 点击卡片上的耳机或充电盒 |
| 切换外观 | 右键托盘图标，选择跟随系统、浅色或深色 |
| 查看动画表现 | 右键选择“试播进出动画”，等面板收起后选择“动画诊断” |
| 关闭滑动和旋转 | 右键勾选“减少动态效果” |
| 完全关闭程序 | 右键选择“退出” |

程序首次收到电量或收到开盖信号时会尝试弹出卡片。开盖不会强制电脑连接耳机。若能播放音乐却读不到电量，请先断开手机、退出其他耳机管理工具，再开盖重连电脑。仍有问题时，右键查看“连接诊断”。提交反馈时请附上 Windows 版本、耳机固件和错误码，并遮挡设备地址等个人信息。

## 动画与连接

- 面板滑入约 360 毫秒，滑出约 250 毫秒。程序按 Windows 主屏刷新率安排动画更新。诊断数据反映程序的调度间隔，实际显示帧率还受系统和显卡负载影响。
- 面板停稳后播放预渲染的三维模型，目标为每秒 60 帧，每 5 秒旋转一圈。面板收起后停止播放。
- 程序通过 Windows 蓝牙 RFCOMM 在本机读取电量，接收主动上报并每 30 秒补查一次。程序不上传数据，不保存蓝牙地址或通信日志，也不修改耳机设置。
- 当前适配 FreeBuds SE 3。不同固件、蓝牙驱动和设备名称可能影响识别。高刷新率调度已通过模拟测试，欢迎反馈 Windows 真机表现。

## 从源码构建

在 x86-64 Linux 上使用 GCC、支持 `i386pep` 的 GNU ld 和提供 `convert` 的 ImageMagick。以 Debian 13 为例，在仓库根目录运行以下命令。

```sh
sudo apt-get install build-essential binutils imagemagick
cd source
sh build.sh
sh test.sh
```

构建结果位于仓库根目录的 `FreeBudsSE3.exe`。测试依赖构建时生成的文件，覆盖电量报文、模拟连接和动画时序、不同显示缩放比例下的绘制结果。测试无需耳机。

仓库已包含构建所需的 PNG。若要修改界面素材，可安装 Node.js、Inkscape、Inter 和 Noto Sans CJK SC 字体，在 `source` 下运行 `sh art.sh` 后重新构建。安装 FFmpeg 后，运行 `sh preview.sh demo.mp4` 可生成双主题演示视频。

## 参考与许可

- 蓝牙协议和报文样本来自 [ncr/omarchy-headphones 的协议文档](https://github.com/ncr/omarchy-headphones/blob/main/PROTOCOL.md)。感谢 @defkode 记录 FreeBuds SE 3 固件 1.0.1.210 的行为。
- 界面设计参考 [SpriteOvO/AirPodsDesktop v0.6.0](https://github.com/SpriteOvO/AirPodsDesktop/tree/v0.6.0)。本项目独立实现了程序、模型和动画，未使用该项目的代码、视频或图标。
- 相关资料包括 [华为配对说明](https://consumer.huawei.com/cn/support/content/zh-cn16028732/) 和 [Microsoft 蓝牙连接文档](https://learn.microsoft.com/en-us/windows/win32/bluetooth/bluetooth-and-connect)。

本项目免费开源，采用 [MIT 许可证](LICENSE)。这是独立社区项目，与华为无隶属或授权关系。产品名和商标归各自权利人所有。

## English

A free, portable Windows 10/11 x64 battery popup for HUAWEI FreeBuds SE 3. The interface is in Chinese. Pair your earbuds in Windows, extract the **Windows-x64.zip** package from the [latest release](https://github.com/xishitang1-jpg/FreeBuds-SE3-Desktop/releases/latest) and run `FreeBudsSE3.exe`. Click the tray icon to see both earbuds and the last case reading reported by the earbuds. The executable is unsigned. This independent project is available under the MIT license.
