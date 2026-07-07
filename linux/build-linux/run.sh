#!/bin/bash
# kanchuan 启动脚本
# 设置环境变量确保绿色运行，.so 从同目录 lib/ 加载
# 用法：./run.sh

# 切换到脚本所在目录（支持软链接调用）
SCRIPT_DIR="$(dirname "$(readlink -f "$0")")"
cd "${SCRIPT_DIR}"

# 设置 .so 搜索路径为同目录的 lib/（绿色部署，不依赖系统路径）
# libcimbar_dll.so 位于 lib/ 子目录，通过 RPATH $ORIGIN/lib 或此处兜底
export LD_LIBRARY_PATH="${SCRIPT_DIR}/lib:${LD_LIBRARY_PATH}"

# DISPLAY 环境变量兜底
# WSLg 下 CentOS 6 不会自动继承 DISPLAY，需显式设置为 :0
# 目标麒麟机器若有桌面环境，DISPLAY 通常已由登录会话设置，此 if 不生效
if [ -z "${DISPLAY:-}" ]; then
    export DISPLAY=:0
fi

# WSLg 就绪检查：等待 X server 可连接（最多 5 秒）
# WSL 刚启动时 WSLg 的 Xwayland 可能尚未就绪，过早启动会触发 COPY MODE
if command -v xdpyinfo >/dev/null 2>&1; then
    for i in 1 2 3 4 5; do
        xdpyinfo -display "${DISPLAY}" >/dev/null 2>&1 && break
        sleep 1
    done
else
    # 无 xdpyinfo 时简单等待 1 秒（WSLg 冷启动缓冲）
    sleep 1
fi

# XKB 配置路径（xcb 平台插件需要，部分精简系统未默认设置）
# 仅当系统存在 xkb 配置目录时设置
if [ -d "/usr/share/X11/xkb" ]; then
    export QT_XKB_CONFIG_ROOT=/usr/share/X11/xkb
    export XKB_CONFIG_ROOT=/usr/share/X11/xkb
fi

# WSLg 兼容性：强制软件渲染，避免 OpenGL 初始化失败导致窗口不可见
# WSLg 的 Xwayland glamor 在某些环境下不可用，Qt 尝试 GL 集成失败后窗口可能不显示
export QT_XCB_FORCE_SOFTWARE_OPENGL=1
export LIBGL_ALWAYS_SOFTWARE=1

# 创建配置目录（首次运行）
mkdir -p config

# 启动
exec ./kanchuan "$@"
