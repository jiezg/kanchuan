kanchuan 看穿 - 国产 Linux 离线版
=================================

【版本】
  基于 libcimbar 0.6.5，移植自 Windows aardio 桌面版。
  适配麒麟 Linux（内核 2.6.32-754.ky3.kb3.pg.x86_64，glibc 2.12）。

【运行要求】
  - 操作系统：Linux x86_64，glibc 2.12 及以上
  - 显示：X11 环境（无需 OpenGL/GPU 驱动，软件渲染）
  - 摄像头（可选）：V4L2 兼容设备（/dev/video0）
  - 依赖库（均为麒麟/CentOS 6 系统自带）：
      libc.so.6 (glibc 2.12)
      libX11.so.6
      libXext.so.6
      libv4l/v4l2（摄像头解码时需要）
      libpthread.so.0
      libdl.so.2
      libm.so.6
  无需安装任何额外软件包，解压即用。

【安装】
  tar xzf kanchuan-linux-x86_64-v1.2.0.tar.gz
  cd kanchuan-linux-x86_64-v1.2.0
  ./run.sh

【功能说明】
  1. 文件编码
     - 点击"打开文件"或拖放文件到窗口
     - 小文件（< chunk_size）单流编码
     - 大文件自动分块编码（最多 7 个数据块 + 1 个清单）
     - 画布实时显示 cimbar 编码帧序列
     - 模式可选：B（默认）/ Bu / Bm / 4C

  2. 划区截图编码
     - 点击"划区截图"，鼠标拖选屏幕区域
     - 截图自动编码为 cimbar 帧序列
     - ESC 取消选区

  3. 图像解码
     - 点击"图像解码"，选择 cimbar 编码的图像文件
     - 自动扫描、提取、喷泉码解码
     - 解码完成后弹出保存对话框

  4. 摄像头实时解码
     - 点击"摄像头"开启摄像头
     - 实时抓帧 + 解码，画布显示摄像头预览
     - 滚轮缩放预览（1.0x / 1.25x / 1.5x / 1.75x / 2.0x）
     - 双击画布切换镜像翻转（前置摄像头对齐锚点）
     - 锚点指示器颜色：绿色=成功 / 黄色=需锐化 / 白色=未检测

  5. 设置
     - 点击齿轮按钮打开设置对话框
     - 编码帧率：5-20 fps（默认 15）
     - 冗余倍数：1.2-8.1x（默认 2.0）
     - 单块大小：1-100 MB（默认 10）
     - 设置保存于 config/settings.json

【大文件分块说明】
  - 文件大小 ≥ 单块大小时自动启用分块模式
  - 生成 manifest（清单）+ 多个数据 chunk
  - wirehair 喷泉码 encode_id 7-bit 限制，最多 7 个数据块
  - 解码端自动接收 manifest 和各 chunk，拼接还原原文件
  - SHA-256 校验：逐块校验 + 整体校验

【已知限制】
  - 摄像头需要 V4L2 驱动支持，部分老设备可能不兼容
  - 软件渲染（无 OpenGL），高分辨率屏幕帧率略低
  - 离线环境无字体抗锯齿（依赖系统 fontconfig）

【交付物结构】
  kanchuan-linux-x86_64-v1.2.0/
  ├── kanchuan                # 可执行文件（静态链接 Qt5，动态链接 .so）
  ├── lib/
  │   └── libcimbar_dll.so    # cimbar 核心共享库（含 OpenCV + libcimbar 子库）
  ├── run.sh                  # 启动脚本（设置 LD_LIBRARY_PATH）
  └── README-linux.txt        # 使用说明

【故障排查】
  - 无法启动：检查 ldd ./kanchuan 输出，确认 libcimbar_dll.so 能找到
    ldd ./kanchuan | grep cimbar  # 应显示 => ./lib/libcimbar_dll.so
  - .so 找不到：检查 lib/ 目录是否存在 libcimbar_dll.so，或手动设置
    export LD_LIBRARY_PATH=/完整路径/kanchuan-linux-x86_64-v1.2.0/lib:$LD_LIBRARY_PATH
  - 摄像头打不开：检查 /dev/video0 权限，尝试 chmod 666 /dev/video0
  - 显示异常：export QT_QPA_PLATFORM=offscreen 测试无 X11 模式
  - 解码失败：调整摄像头对焦和距离，确保锚点清晰可见（绿色）

【构建方式：WSL2 + CentOS 6 rootfs】
  编译环境：WSL2 + CentOS 6 rootfs + devtoolset-8 (GCC 8.3)
  构建脚本：linux/build-linux/build-wsl.sh
  构建目录：WSL2 原生 $HOME/cimbar-build（cimbar 增量构建缓存，原生文件系统性能最佳）
  依赖持久化：OpenCV/Qt5 安装于 C:\WSL\CentOS6\opt\，WSL2 内 /opt/ 通过符号链接访问，重装不丢
  产物输出：linux/dist/（kanchuan + libcimbar_dll.so + tar.gz 打包）
  链接方式：libcimbar_dll.so（动态）+ kanchuan（静态链接 Qt5，动态链接 .so）
  glibc 兼容：2.12（objdump -T 验证最大 GLIBC_2.12）

  步骤一：启用 WSL2（Windows 端，一次性）
    # 管理员 PowerShell 执行
    wsl --install
    wsl --set-default-version 2

  步骤二：配置 vsyscall=emulate（CentOS 6 必需，否则进程崩溃退出码 139）
    # 创建 C:\Users\<用户名>\.wslconfig，内容如下：
    [wsl2]
    kernelCommandLine = vsyscall=emulate

    # 原因：CentOS 6 的 glibc 2.12 使用 vsyscall，WSL2 内核默认禁用
    # 参考：https://github.com/microsoft/WSL/issues/4694

    # 使配置生效（管理员 PowerShell）
    wsl --shutdown
    Restart-Service WSLService

  步骤三：下载并导入 CentOS 6 rootfs
    # 下载 CentOS 6.10 rootfs（234MB，GitHub mishamosher/CentOS-WSL）
    # 官方源：https://github.com/mishamosher/CentOS-WSL/releases/download/6.10-1907/CentOS6.zip
    # 国内镜像：https://kkgithub.com/mishamosher/CentOS-WSL/releases/download/6.10-1907/CentOS6.zip
    mkdir C:\WSL\CentOS6
    # 下载 CentOS6.zip 到该目录并解压，得到 rootfs.tar.gz
    Expand-Archive -Path CentOS6.zip -DestinationPath .

    # 导入 WSL2
    wsl --import CentOS6 C:\WSL\CentOS6\instance C:\WSL\CentOS6\rootfs.tar.gz --version 2

    # 验证
    wsl -l -v  # 应显示 CentOS6  Running  2

  步骤四：安装工具链（进入 CentOS 6 WSL2）
    wsl -d CentOS6

    # 切换 vault 源（CentOS 6 官方源已下线）
    sed -i 's|mirrorlist=|#mirrorlist=|g' /etc/yum.repos.d/CentOS-Base.repo
    sed -i 's|#baseurl=http://mirror.centos.org|baseurl=http://vault.centos.org|g' /etc/yum.repos.d/CentOS-Base.repo

    # 安装 SCL + devtoolset-8 + 依赖
    yum install -y centos-release-scl
    yum install -y devtoolset-8-gcc devtoolset-8-gcc-c++ make cmake3 python3 wget tar \
                   libX11-devel libXext-devel libXrender-devel libXcursor-devel \
                   libXinerama-devel libXi-devel libXrandr-devel libXfixes-devel \
                   libv4l-devel fontconfig-devel freetype-devel glibc-devel libstdc++-devel
    ln -sf /usr/bin/cmake3 /usr/bin/cmake

    # 启用 devtoolset-8（每次新 shell 需执行，或写入 ~/.bashrc）
    source /opt/rh/devtoolset-8/enable

    # 验证
    gcc --version   # 应显示 8.3.1
    ldd --version   # 应显示 2.12

  步骤五：执行构建
    source /opt/rh/devtoolset-8/enable
    bash /mnt/c/Projects/kanchuan/linux/build-linux/build-wsl.sh

  步骤五半：持久化 OpenCV/Qt5（首次构建后执行，一次性）
    # 首次构建会编译 OpenCV/Qt5 到 /opt/（耗时约 1 小时）
    # 构建完成后迁移到 Windows 侧持久化，避免 WSL2 重装后重新编译
    wsl -d CentOS6 -u root -- bash -c '
      mkdir -p /mnt/c/WSL/CentOS6/opt
      for pkg in opencv qt5; do
        if [ -d "/opt/${pkg}" ] && [ ! -L "/opt/${pkg}" ]; then
          cd /opt && tar cf - ${pkg} | (cd /mnt/c/WSL/CentOS6/opt && tar xf -)
          rm -rf /opt/${pkg}
          ln -s /mnt/c/WSL/CentOS6/opt/${pkg} /opt/${pkg}
          echo "已迁移: /opt/${pkg} -> /mnt/c/WSL/CentOS6/opt/${pkg}"
        fi
      done
    '
    # 后续构建时 build-wsl.sh 会自动检测并重建符号链接（见脚本内 PERSIST_OPT 逻辑）

  步骤六：取回产物
    # 构建完成后，产物直接输出到项目内 linux/dist/
    # Windows 侧可直接访问：
    #   C:\Projects\kanchuan\linux\dist\kanchuan-linux-x86_64-v1.2.0.tar.gz
    #   C:\Projects\kanchuan\linux\dist\kanchuan-linux-x86_64-v1.2.0\  (解压目录)

  GLIBC 兼容性验证（在目标麒麟机器上）：
    for f in kanchuan lib/libcimbar_dll.so; do
        echo "=== $f ==="
        objdump -T "$f" 2>/dev/null | grep -oE 'GLIBC_[0-9.]+' | sort -V -u | tail -n 3
    done
    # 所有输出的最大版本应为 GLIBC_2.12
