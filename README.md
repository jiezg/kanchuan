# 看穿 (KanChuan)

基于 [libcimbar](https://github.com/sz3/libcimbar) 的 Windows 移植版，使用 [aardio](https://www.aardio.com/) 开发 GUI 界面。

将文件编码为动态彩色二维码图像序列，通过摄像头实时解码还原文件，实现"看穿屏幕"的文件传输。

<img src="ScreenShot.png" width="480">

## 功能

- **文件编码**：将文件编码为 cimbar 动态图像序列，循环播放
- **分块传输**：超过chunk 大小（默认 10MB）的文件自动分块编码，兼容 [cimbar-bigfile](https://github.com/xPeiPeix/cimbar-bigfile) manifest 协议
- **划区截图**：截取屏幕区域图像进行编码（linux未实测）
- **图像解码**：调用系统摄像头实时捕获 cimbar 图像并解码还原文件（未实测）
- **拖放支持**：直接拖放文件到窗口开始编码
- **多种模式**：支持 B / Bu / Bm / 4C 四种编码模式

## 用法

1. **文件编码**：点击"打开文件"选择文件，或直接拖放文件到窗口。程序自动生成动态图像序列循环播放。
   - 大文件分块编码，按 chunk 循环播放 manifest +各数据块
2. **截图编码**：点击"划区截图"，框选屏幕区域进行编码。
3. **图像解码**：点击"图像解码"，启动摄像头。将摄像头对准另一台设备上播放的 cimbar 动态图像，四角锚点变绿表示对齐成功(双击画布切换左右镜像，方便前置摄像头用户)，解码完成后保存文件。
   - 大文件分块解码，自动识别 manifest，收到每个 chunk 即时保存，全部完成后合并
4. **手机解码**：android手机端使用 [CFC](https://github.com/sz3/cfc/releases) 扫描解码。将手机摄像头对准彩色图形矩阵条形码即可。ios手机端目前可使用libcimbar网页版本re.cimbar.org。
5. **参数设置**：点击"设置"按钮调整帧率、冗余倍数、chunk 大小等参数。

## 注意事项

- 大文件传输受单帧图像吞吐量限制，速率极限约 100kb/s
- 建议使用稳固无晃动的发送端（显示器）和接收端（支架、高拍仪）
- 受编码帧率、屏幕显示效果、摄像头清晰度、环境干扰等因素影响，通常情况下不建议传输较大文件

## 构建配置

| 项目 | Windows | Linux |
|------|---------|-------|
| 编译器 | MinGW32 (GCC) | devtoolset-8 (GCC 8.3.1) |
| GUI 框架 | aardio | Qt 5.9.9（静态链接） |
| OpenCV | 4.12.0（静态链接） | 4.5.5（静态链接） |
| 产物 | cimbar_dll.dll (32位) | libcimbar_dll.so + cimbar_gui |
| glibc 兼容 | N/A | 2.12 |
| 摄像头 | Windows Media Foundation | V4L2 |

## 协议

本项目（包括可视化实现）遵循原项目 [libcimbar](https://github.com/sz3/libcimbar) 的开源协议 **Mozilla Public License 2.0 (MPL-2.0)**。

## 致谢

- [sz3/libcimbar](https://github.com/sz3/libcimbar) — cimbar 编解码库
- [xPeiPeix/cimbar-bigfile](https://github.com/xPeiPeix/cimbar-bigfile) — 大文件分块传输协议
- [OpenCV](https://opencv.org/) — 计算机视觉库
- [aardio](https://www.aardio.com/) — Windows 开发工具
- [Qt](https://www.qt.io/) — 跨平台 GUI 框架
