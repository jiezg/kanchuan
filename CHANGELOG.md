# Changelog

本文件记录看穿 (KanChuan) 的版本变更历史。格式基于 [Keep a Changelog](https://keepachangelog.com/)。

## [Unreleased]

### Changed

- libcimbar 上游升级 v0.6.7 → v0.6.9：含小数据编码修复（#192）、zstd 解压炸弹 / tarbomb 防御（#194）、fountain 解码纵深防御（#185，chunkSize 下限钳制 + 帧/元数据校验）；API/ABI 无变化，DLL/SO 即插即用
- aardio 兼容性核查：确认未使用废弃 API（thread.waitOne）与受影响路径规则（单个 `~`），升级 aardio 无破坏性；建议用最新 aardio 重新发布 exe 以享受 win.timer 等运行时优化

## [1.2.0] - 2026-07-03

### Added

- Linux 跨平台支持：Qt 5.9.9 静态链接 GUI（MainWindow/CanvasWidget/SettingsDialog），产物 libcimbar_dll.so + kanchuan
- 跨平台 C ABI 层：cimbar_dll/ 目录统一 Windows/Linux DLL/SO 导出接口，CIMBAR_API 符号可见性标注
- WSL2 构建脚本：build-wsl.sh 支持 OpenCV/Qt5 静态编译 + /opt 持久化符号链接
- Windows MinGW 构建脚本：build-mingw.bat
- 原汁原味化迁移：libcimbar-0.6.5 保持上游 v0.6.5 原貌，通过 kanchuan_ext.cmake 扩展点接入移植代码
- ScreenShot_linux.png：Linux 版截图
- 双平台"关于"对话框：Windows 齿轮菜单 + Linux 关于按钮，显示动态库版本 + 界面功能版本
- cimbar_get_version() API：DLL/SO 版本号接口（返回 "1.0.0"），供界面读取
- 程序名统一：中文"看穿"，英文"kanchuan"，Linux GUI target 从 cimbar_gui 改名 kanchuan
- 构建物命名规范：kanchuan-windows-vX.X.X.zip / kanchuan-linux-x86_64-vX.X.X.tar.gz
- Windows build-mingw.bat 新增 zip 打包步骤（PowerShell Compress-Archive）
- aardio FileVersion/ProductVersion 升至 1.2.0

### Changed

- 目录结构调整：aardio 源码（main.aardio/default.aproj/dll/lib）从根目录移至 windows/ 下
- README.md 更新：新增 Linux 构建配置表、双平台用法说明
- DLL 日志精简：逐帧高频日志改为 DLL_LOG_VERBOSE 宏，默认不输出（-DCIMBAR_DLL_VERBOSE_LOG=ON 恢复）
- libcimbar 上游升级 v0.6.5 → v0.6.7：含 zstd 解压崩溃修复、wirehair LTO 官方修复、bitbuffer 性能优化

### Fixed

- C1: Linux Qt 截图功能死循环（ScreenRegionSelector 改用 QEventLoop* 指针直接退出）
- C2: Linux Qt 摄像头解码 R/B 通道错位（convertToFormat(Format_RGBA8888) 转换）
- C3: Linux Qt 接收端大文件分块未实现（新增 DecodeState 状态机 + manifest 检测）
- C6: cimbar_decode_get_filename 缺少 null 终止符（参数校验 + 显式写 \0）
- C7: Linux .so 符号可见性不一致（全部 32 个 extern "C" 函数补全 CIMBAR_API）
- build-mingw.bat 路径推导修复（%dp0 替代相对路径）
- build-wsl.sh 增量编译修复（make -B 避免 WSL2 时间戳精度问题）
- Linux SO 符号缺失：原项目全局 LTO 导致 cimbar_get_version 等新增导出函数被优化移除，cimbar_dll target 禁用 LTO
- build-wsl.sh find 路径：精确指定 build/cimbar_dll/ 和 build/gui_qt/，避免取到旧版残留 SO

## [1.1.0] - 2026-06-30

### Added

- 大文件分块传输：超过 10MB 的文件自动分块编码，兼容 cimbar-bigfile manifest 协议
- 设置对话框：可调帧率（5-20fps）、冗余倍数（1.2-8.1x）、chunk 大小等参数
- 调试日志（dlog）：编码/解码关键步骤记录

### Changed

- OpenCV 升级至 4.12.0，精简构建 7 模块（core/imgproc/calib3d/features2d/flann/imgcodecs/photo）+ LTO
- DLL 体积从 24.96 MB 减至 22.02 MB（-11.8%）

### Fixed

- 部分已知问题

## [1.0.0] - 2026-06-01

### Added

- 基于 libcimbar 的 Windows 移植版，aardio GUI
- 文件编码为 cimbar 动态图像序列
- 摄像头实时解码还原文件
- 支持 CFC 手机端扫描解码
