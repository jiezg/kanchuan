cmake_minimum_required(VERSION 3.10)

# Qt5 静态构建（由顶层 CMAKE_PREFIX_PATH 指向 /opt/qt5）
find_package(Qt5 COMPONENTS Widgets REQUIRED)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(GUI_SOURCES
    main.cpp
    MainWindow.cpp
    CanvasWidget.cpp
    SettingsDialog.cpp
)

set(GUI_HEADERS
    MainWindow.h
    CanvasWidget.h
    SettingsDialog.h
    cimbar_api.h
)

# Qt 资源文件（嵌入窗口图标等，绿色部署无需外部文件）
set(GUI_RESOURCES
    resources.qrc
)

add_executable(cimbar_gui ${GUI_SOURCES} ${GUI_HEADERS} ${GUI_RESOURCES})

# 包含 cimbar_dll 头文件目录（cimbar_api.h 用 #include "cimbar_dll.h"）
# cimbar_dll.h 位于 kanchuan/cimbar_dll/（跨平台共享代码，从原项目 src/lib/ 外移）
# gui_qt 位于 <root>/linux/gui_qt/，相对路径推算 kanchuan 根目录
get_filename_component(KANCHUAN_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
target_include_directories(cimbar_gui PRIVATE
    ${KANCHUAN_ROOT}/cimbar_dll
)

# 链接：cimbar_gui 仅链接 cimbar_dll(动态 .so) + Qt5 + 系统库
# libcimbar 子库已静态编入 .so，无需重复链接
# Qt5 静态库的内置依赖（来自 .prl 文件）：qtpcre2/qtlibpng/qtharfbuzz + librt(clock_gettime)
# 用 find_library 查找 Qt5 内置第三方库（link_directories 在某些情况下不生效）
find_library(QT_PCRE2_LIB qtpcre2 PATHS ${CMAKE_PREFIX_PATH}/lib /opt/qt5/lib NO_DEFAULT_PATH)
find_library(QT_LIBPNG_LIB qtlibpng PATHS ${CMAKE_PREFIX_PATH}/lib /opt/qt5/lib NO_DEFAULT_PATH)
find_library(QT_HARFBUZZ_LIB qtharfbuzz PATHS ${CMAKE_PREFIX_PATH}/lib /opt/qt5/lib NO_DEFAULT_PATH)

# 静态 Qt5 平台插件（main.cpp 中通过 Q_IMPORT_PLUGIN 导入）
# 插件库在 /opt/qt5/plugins/platforms/，依赖 Qt5XcbQpa/Qt5ServiceSupport 等支持库
# 链接顺序：插件库在前，支持库在中，Qt5::Widgets 在后（静态链接依赖解析）
find_library(QT_QXCB_PLUGIN qxcb PATHS ${CMAKE_PREFIX_PATH}/plugins/platforms /opt/qt5/plugins/platforms NO_DEFAULT_PATH)
find_library(QT_QOFFSCREEN_PLUGIN qoffscreen PATHS ${CMAKE_PREFIX_PATH}/plugins/platforms /opt/qt5/plugins/platforms NO_DEFAULT_PATH)
# 图片格式插件：解码 .ico 图标资源（main.cpp 中通过 Q_IMPORT_PLUGIN 导入）
find_library(QT_QICO_PLUGIN qico PATHS ${CMAKE_PREFIX_PATH}/plugins/imageformats /opt/qt5/plugins/imageformats NO_DEFAULT_PATH)
find_library(QT_XCBQPA_LIB Qt5XcbQpa PATHS ${CMAKE_PREFIX_PATH}/lib /opt/qt5/lib NO_DEFAULT_PATH)
find_library(QT_SERVICE_SUPPORT_LIB Qt5ServiceSupport PATHS ${CMAKE_PREFIX_PATH}/lib /opt/qt5/lib NO_DEFAULT_PATH)
find_library(QT_THEME_SUPPORT_LIB Qt5ThemeSupport PATHS ${CMAKE_PREFIX_PATH}/lib /opt/qt5/lib NO_DEFAULT_PATH)
find_library(QT_EVENT_DISPATCHER_SUPPORT_LIB Qt5EventDispatcherSupport PATHS ${CMAKE_PREFIX_PATH}/lib /opt/qt5/lib NO_DEFAULT_PATH)
find_library(QT_FONT_DATABASE_SUPPORT_LIB Qt5FontDatabaseSupport PATHS ${CMAKE_PREFIX_PATH}/lib /opt/qt5/lib NO_DEFAULT_PATH)
find_library(XCB_STATIC_LIB xcb-static PATHS ${CMAKE_PREFIX_PATH}/lib /opt/qt5/lib NO_DEFAULT_PATH)

target_link_libraries(cimbar_gui
    ${QT_QXCB_PLUGIN}
    ${QT_QOFFSCREEN_PLUGIN}
    ${QT_QICO_PLUGIN}
    ${QT_XCBQPA_LIB}
    ${QT_SERVICE_SUPPORT_LIB}
    ${QT_THEME_SUPPORT_LIB}
    ${QT_EVENT_DISPATCHER_SUPPORT_LIB}
    ${QT_FONT_DATABASE_SUPPORT_LIB}
    Qt5::Widgets
    cimbar_dll
    ${QT_PCRE2_LIB} ${QT_LIBPNG_LIB} ${QT_HARFBUZZ_LIB}
    ${XCB_STATIC_LIB}
    -lX11-xcb -lxcb
    -lX11 -lXext -lXrender -lXcursor -lXinerama -lXi -lXrandr -lXfixes
    -lfontconfig -lfreetype -lpthread -ldl -lrt -lm
)
# 设置 .so 运行时搜索路径（相对路径 $ORIGIN/lib，绿色部署）
set_target_properties(cimbar_gui PROPERTIES
    BUILD_RPATH "\$ORIGIN/lib"
    INSTALL_RPATH "\$ORIGIN/lib"
)

# 静态链接 libstdc++/libgcc，仅动态依赖 glibc 2.12
target_link_options(cimbar_gui PRIVATE
    -static-libstdc++
    -static-libgcc
)

# 安装到 dist（BUILD_LINUX_SO 时同时安装 bin + lib）
install(TARGETS cimbar_gui RUNTIME DESTINATION bin)
