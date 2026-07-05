# kanchuan 移植扩展配置
# 由 libcimbar-0.6.5/CMakeLists.txt 末尾的扩展点 include 引入
# 此文件在原项目 lib target 创建之后执行，cimbar_dll 可安全链接 cimb_translator 等
#
# 用法：cmake -DKANCHUAN_BUILD=ON -DKANCHUAN_EXT_FILE=/path/to/kanchuan_ext.cmake ...

# 推断 kanchuan 根目录（本文件所在目录）
get_filename_component(KANCHUAN_ROOT "${CMAKE_CURRENT_LIST_FILE}" DIRECTORY)

# 添加跨平台 C ABI 封装层（从 libcimbar-0.6.5/src/lib/cimbar_dll/ 外移到 kanchuan/cimbar_dll/）
# cimbar_dll 是跨平台共享库：Windows 构建 cimbar_dll.dll（供 aardio 加载），Linux 构建 libcimbar_dll.so（供 Qt GUI 动态链接）
add_subdirectory(${KANCHUAN_ROOT}/cimbar_dll build/cimbar_dll)

# Linux .so 构建：添加 Qt5 GUI（位于 linux/gui_qt/）
if(DEFINED BUILD_LINUX_SO)
	if(NOT DEFINED GUI_QT_DIR)
		set(GUI_QT_DIR "${KANCHUAN_ROOT}/linux/gui_qt")
	endif()
	add_subdirectory(${GUI_QT_DIR} build/gui_qt)
endif()
