#!/bin/bash
# cimbar Linux .so 共享库构建脚本（WSL2 CentOS 6 环境，无需 Docker）
# 依次编译：OpenCV 4.12（静态）→ Qt 5.9（静态）→ libcimbar_dll.so + cimbar_gui → strip + 打包
#
# 用法（在 WSL2 CentOS 6 中执行）：
#   source /opt/rh/devtoolset-8/enable
#   bash /mnt/c/Projects/kanchuan/linux/build-linux/build-wsl.sh
#
# 前置条件：
#   1. 已启用 WSL2 并导入 CentOS 6 rootfs（见 README-linux.txt 的 WSL2 章节）
#   2. 已安装 devtoolset-8、cmake3 及依赖库（见 README-linux.txt）
#   3. 已 source /opt/rh/devtoolset-8/enable
set -e

# ===== 配置 =====
# kanchuan 项目根目录（WSL2 挂载的 Windows 路径）
KANCHUAN_ROOT=/mnt/c/Projects/kanchuan
# 源码目录（原项目 libcimbar）
SRC_DIR=${KANCHUAN_ROOT}/libcimbar-0.6.5
# 构建目录（OpenCV/Qt 源码缓存 + cimbar 构建）
# 使用 WSL2 原生文件系统（$HOME）以获得最佳 I/O 性能，/mnt/c 跨文件系统会慢 10 倍以上
BUILD_DIR=${HOME}/cimbar-build
# 产物输出目录（最终 tar.gz 和解压目录）
OUT_DIR=${KANCHUAN_ROOT}/linux/dist
OPENCV_VER=4.5.5
QT_VER=5.9.9
# 项目版本号（与 CHANGELOG.md 保持一致，用于打包命名）
KANCHUAN_VERSION=1.2.0
JOBS=$(nproc)

# 下载源：优先 ghfast 镜像（可用性最高），回退官方源
OPENCV_URL="https://github.com/opencv/opencv/archive/refs/tags/${OPENCV_VER}.tar.gz"
OPENCV_URL_CN="https://ghfast.top/https://github.com/opencv/opencv/archive/refs/tags/${OPENCV_VER}.tar.gz"
QT_URL="https://download.qt.io/archive/qt/${QT_VER%.*}/${QT_VER}/single/qt-everywhere-opensource-src-${QT_VER}.tar.xz"
QT_URL_CN="https://mirrors.tuna.tsinghua.edu.cn/qt/archive/qt/${QT_VER%.*}/${QT_VER}/single/qt-everywhere-opensource-src-${QT_VER}.tar.xz"

# 校验 devtoolset-8 是否已启用（GCC 版本应 >= 8）
if ! gcc --version 2>/dev/null | grep -qE 'gcc.*8\.'; then
    echo "ERROR: devtoolset-8 未启用！请先执行：source /opt/rh/devtoolset-8/enable"
    exit 1
fi

echo "===== 构建环境检查 ====="
echo "GCC: $(gcc -dumpversion) | glibc: $(ldd --version | head -n1)"
echo "源码: ${SRC_DIR}"
echo "构建: ${BUILD_DIR}"
echo "并行: ${JOBS} jobs"

# ===== /opt 持久化：符号链接自动重建 =====
# OpenCV/Qt5 已迁移到 Windows 侧 C:\WSL\CentOS6\opt\，WSL2 重装后通过符号链接恢复
# 避免重新编译 OpenCV/Qt5（耗时 1+ 小时），实现构建环境持久化
PERSIST_OPT=/mnt/c/WSL/CentOS6/opt
for pkg in opencv qt5; do
    if [ ! -L "/opt/${pkg}" ] && [ -d "${PERSIST_OPT}/${pkg}" ]; then
        echo "重建符号链接: /opt/${pkg} -> ${PERSIST_OPT}/${pkg}"
        rm -rf "/opt/${pkg}"
        ln -s "${PERSIST_OPT}/${pkg}" "/opt/${pkg}"
    fi
done

mkdir -p ${BUILD_DIR} ${OUT_DIR}
cd ${BUILD_DIR}

# ===== Step 1: OpenCV 4.5.5 静态编译 =====
echo "===== [1/4] Building OpenCV ${OPENCV_VER} (static) ====="
if [ ! -d "opencv-${OPENCV_VER}" ]; then
    echo "Downloading OpenCV..."
    wget -q --tries=3 --timeout=60 ${OPENCV_URL_CN} -O opencv.tar.gz || \
    wget -q --tries=3 --timeout=60 ${OPENCV_URL} -O opencv.tar.gz
    tar xzf opencv.tar.gz
fi

if [ ! -f "/opt/opencv/lib64/pkgconfig/opencv4.pc" ] && [ ! -f "/opt/opencv/lib/pkgconfig/opencv4.pc" ]; then
    mkdir -p opencv-build && cd opencv-build
    cmake ../opencv-${OPENCV_VER} \
        -DCMAKE_BUILD_TYPE=Release \
        -DBUILD_SHARED_LIBS=OFF \
        -DOPENCV_FORCE_3RDPARTY_BUILD=YES \
        -DOPENCV_GENERATE_PKGCONFIG=YES \
        -DBUILD_LIST=core,imgproc,calib3d,imgcodecs,photo,features2d,flann,videoio \
        -DWITH_V4L=ON -DWITH_GTK=OFF -DWITH_QT=OFF \
        -DWITH_JPEG=ON -DWITH_PNG=ON -DWITH_ZLIB=ON \
        -DWITH_TIFF=OFF -DWITH_WEBP=OFF -DWITH_OPENJPEG=OFF \
        -DWITH_OPENEXR=OFF -DWITH_PROTOBUF=OFF \
        -DCMAKE_INSTALL_PREFIX=/opt/opencv \
        -DCMAKE_POSITION_INDEPENDENT_CODE=ON
    make -j${JOBS} && make install
    cd ${BUILD_DIR}
    echo "OpenCV installed to /opt/opencv"
else
    echo "OpenCV already installed, skip."
fi

# ===== Step 2: Qt 5.9 静态编译 =====
echo "===== [2/4] Building Qt ${QT_VER} (static) ====="
if [ ! -d "qt-everywhere-opensource-src-${QT_VER}" ]; then
    # 优先从本地路径复制（人工下载的源码包），否则从网络下载
    LOCAL_QT="/mnt/c/WSL/CentOS6/qt-everywhere-opensource-src-${QT_VER}.tar.xz"
    if [ -f "${LOCAL_QT}" ]; then
        echo "Copying Qt source from local path: ${LOCAL_QT}"
        cp "${LOCAL_QT}" qt.tar.xz
    else
        echo "Downloading Qt..."
        wget -q --tries=3 --timeout=60 ${QT_URL_CN} -O qt.tar.xz || \
        wget -q --tries=3 --timeout=60 ${QT_URL} -O qt.tar.xz
    fi
    tar xf qt.tar.xz
fi

if [ ! -f "/opt/qt5/lib/libQt5Widgets.a" ]; then
    cd qt-everywhere-opensource-src-${QT_VER}
    # 静态构建配置：
    #   -no-opengl：避免离线环境 GPU 驱动问题，用软件渲染（QPainter 足够）
    #   -no-dbus -no-openssl：减少依赖
    #   -qt-zlib/png/jpeg/harfbuzz：内置第三方库，避免系统依赖
    #   -nomake examples/tests：跳过示例与测试，加速编译
    ./configure -static -opensource -confirm-license \
        -prefix /opt/qt5 \
        -nomake examples -nomake tests \
        -qt-zlib -qt-libpng -qt-libjpeg -qt-harfbuzz \
        -no-openssl -no-dbus -no-opengl -no-eglfs -no-linuxfb \
        -no-cups -system-freetype -fontconfig \
        -platform linux-g++ \
        -I/usr/include/freetype2
    make -j${JOBS}
    make install
    cd ${BUILD_DIR}
    echo "Qt5 installed to /opt/qt5"
else
    echo "Qt5 already installed, skip."
fi

# ===== Step 3: libcimbar_dll.so + cimbar_gui 编译 =====
echo "===== [3/4] Building libcimbar_dll.so + cimbar_gui ====="
mkdir -p ${BUILD_DIR}/cimbar-build && cd ${BUILD_DIR}/cimbar-build

# 设置环境：OpenCV pkg-config + Qt5
# OpenCV 安装到 lib64（CentOS 6 约定），需加入 PKG_CONFIG_PATH
export PKG_CONFIG_PATH=/opt/opencv/lib64/pkgconfig:/opt/opencv/lib/pkgconfig:${PKG_CONFIG_PATH}
export CMAKE_PREFIX_PATH=/opt/qt5

# 使用 BUILD_LINUX_SO 构建 .so 共享库 + 动态链接的 cimbar_gui
# KANCHUAN_EXT_FILE 指向 kanchuan_ext.cmake，由原项目 CMakeLists.txt 末尾扩展点 include
cmake ${SRC_DIR} \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DBUILD_LINUX_SO=ON \
    -DKANCHUAN_BUILD=ON \
    -DKANCHUAN_EXT_FILE=${KANCHUAN_ROOT}/kanchuan_ext.cmake \
    -DCMAKE_PREFIX_PATH=/opt/qt5 \
    -DOPENCV_DIR=/opt/opencv \
    -DGUI_QT_DIR=${KANCHUAN_ROOT}/linux/gui_qt

# 仅构建移植需要的 target：cimbar_dll（.so）+ cimbar_gui（Qt GUI）
# 跳过原项目的 exe 和 test（依赖 GLFW 等，移植环境无需）
# -B 强制重新编译：WSL2 访问 /mnt/c 时文件时间戳精度不足，make 增量编译可能漏判源码变更
make -B -j${JOBS} cimbar_dll kanchuan

# 找到产物
# 注意：构建目录中可能残留旧版 cimbar_dll target 的 SO（在 build/src/lib/cimbar_dll/ 下），
# 必须精确指定 build/cimbar_dll/ 路径，避免 find 取到旧版（缺少 cimbar_get_version 等新增符号）
GUI_BIN=$(find ./build/gui_qt -name "kanchuan" -type f | head -n 1)
SO_BIN=$(find ./build/cimbar_dll -name "libcimbar_dll.so" -type f | head -n 1)
if [ -z "${GUI_BIN}" ] || [ -z "${SO_BIN}" ]; then
    echo "ERROR: kanchuan or libcimbar_dll.so not found!"
    echo "  GUI: ${GUI_BIN:-<missing>}"
    echo "  SO:  ${SO_BIN:-<missing>}"
    exit 1
fi
echo "Built:"
echo "  GUI: ${GUI_BIN}"
echo "  SO:  ${SO_BIN}"

# ===== Step 4: strip + 验证 + 打包 =====
echo "===== [4/4] Strip + verify + package ====="

# 打包目录结构（含 lib/ 子目录存放 .so）
PKG_DIR=${OUT_DIR}/kanchuan-linux-x86_64-v${KANCHUAN_VERSION}
rm -rf ${PKG_DIR}
mkdir -p ${PKG_DIR}/lib

# strip 调试符号（减小体积）
cp ${GUI_BIN} ${PKG_DIR}/kanchuan
cp ${SO_BIN} ${PKG_DIR}/lib/libcimbar_dll.so
strip ${PKG_DIR}/kanchuan
strip ${PKG_DIR}/lib/libcimbar_dll.so

echo "--- ldd kanchuan (应仅依赖 glibc 2.12 / libX11 / libcimbar_dll.so) ---"
ldd ${PKG_DIR}/kanchuan || true

echo "--- ldd libcimbar_dll.so (应仅依赖 glibc 2.12 / libv4l 等系统库) ---"
ldd ${PKG_DIR}/lib/libcimbar_dll.so || true

echo "--- GLIBC 符号版本检查（最大应为 GLIBC_2.12）---"
echo "[kanchuan]"
objdump -T ${PKG_DIR}/kanchuan 2>/dev/null | grep -oE 'GLIBC_[0-9.]+' | sort -V -u | tail -n 5
echo "[libcimbar_dll.so]"
objdump -T ${PKG_DIR}/lib/libcimbar_dll.so 2>/dev/null | grep -oE 'GLIBC_[0-9.]+' | sort -V -u | tail -n 5

# 复制启动脚本和说明
cp ${KANCHUAN_ROOT}/linux/build-linux/run.sh ${PKG_DIR}/
cp ${KANCHUAN_ROOT}/linux/build-linux/README-linux.txt ${PKG_DIR}/
# 拷贝图标（若有）
if [ -f ${KANCHUAN_ROOT}/res/icon.ico ]; then
    cp ${KANCHUAN_ROOT}/res/icon.ico ${PKG_DIR}/icon.ico
fi

# 生成 tar.gz
cd ${OUT_DIR}
tar czf kanchuan-linux-x86_64-v${KANCHUAN_VERSION}.tar.gz kanchuan-linux-x86_64-v${KANCHUAN_VERSION}/
echo "===== 构建完成 ====="
echo "产物: ${OUT_DIR}/kanchuan-linux-x86_64-v${KANCHUAN_VERSION}.tar.gz"
echo "解压后运行: tar xzf kanchuan-linux-x86_64-v${KANCHUAN_VERSION}.tar.gz && cd kanchuan-linux-x86_64-v${KANCHUAN_VERSION} && ./run.sh"
ls -lh ${OUT_DIR}/kanchuan-linux-x86_64-v${KANCHUAN_VERSION}.tar.gz

# 可选：复制到 Windows 侧便于取用（OUT_DIR 已在项目内，此步可省）
echo ""
echo "产物已在项目内: ${OUT_DIR}/kanchuan-linux-x86_64-v${KANCHUAN_VERSION}.tar.gz"
echo "Windows 侧可直接访问: C:\\Projects\\kanchuan\\linux\\dist\\kanchuan-linux-x86_64-v${KANCHUAN_VERSION}.tar.gz"
