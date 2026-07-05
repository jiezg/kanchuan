#!/bin/bash
# Qt 最小测试程序：判断是 Qt 本身还是 cimbar_gui 的问题
source /opt/rh/devtoolset-8/enable
export DISPLAY=:0
export QT_XKB_CONFIG_ROOT=/usr/share/X11/xkb
export XKB_CONFIG_ROOT=/usr/share/X11/xkb
export QT_XCB_FORCE_SOFTWARE_OPENGL=1
export LIBGL_ALWAYS_SOFTWARE=1
export CMAKE_PREFIX_PATH=/opt/qt5

# 创建测试目录
mkdir -p /tmp/qt-test && cd /tmp/qt-test

# 写最小 Qt 程序
cat > main.cpp <<'EOF'
#include <QApplication>
#include <QLabel>
#include <QPushButton>
int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setQuitOnLastWindowClosed(false);
    QWidget w;
    w.setWindowTitle("Qt Test Window");
    w.resize(400, 300);
    QVBoxLayout* layout = new QVBoxLayout(&w);
    QLabel* label = new QLabel("Hello from Qt on WSLg!");
    QPushButton* btn = new QPushButton("Click me");
    layout->addWidget(label);
    layout->addWidget(btn);
    w.show();
    w.raise();
    w.activateWindow();
    qDebug("Qt test: entering event loop...");
    int ret = app.exec();
    qDebug("Qt test: exited with %d", ret);
    return ret;
}
EOF

cat > CMakeLists.txt <<'EOF'
cmake_minimum_required(VERSION 3.10)
project(qttest)
set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
find_package(Qt5 COMPONENTS Widgets REQUIRED)
add_executable(qttest main.cpp)
target_link_libraries(qttest Qt5::Widgets)
EOF

cmake . -DCMAKE_PREFIX_PATH=/opt/qt5 2>&1 | tail -5
make -j$(nproc) 2>&1 | tail -5

echo "=== 运行 Qt 测试 (8秒后退出) ==="
timeout 8 ./qttest 2>&1
echo "exit: $?"
