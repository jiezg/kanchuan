cmake_minimum_required(VERSION 3.10)
project(cimbar_dll VERSION 1.0.0)

set(SOURCES
	cimbar_dll.h
	cimbar_dll.cpp
)

# 构建模式：
#   Windows (BUILD_DLL + WIN32): 构建为 SHARED DLL（供 aardio 加载）
#   Linux   (BUILD_LINUX_SO)   : 构建为 SHARED .so（供 Qt GUI 动态链接）
# 两种模式均为 SHARED 库，统一对外暴露 CIMBAR_DLL_API 符号。
if(WIN32)
    add_library(cimbar_dll SHARED ${SOURCES})
    target_compile_definitions(cimbar_dll PRIVATE CIMBAR_DLL_EXPORTS)
elseif(DEFINED BUILD_LINUX_SO)
    # Linux .so 共享库：SHARED，对外仅暴露 CIMBAR_DLL_API 符号
    add_library(cimbar_dll SHARED ${SOURCES})
    target_compile_definitions(cimbar_dll PRIVATE CIMBAR_DLL_EXPORTS)
    # 隐藏非导出符号，仅 CIMBAR_DLL_API 标记的函数对外可见
    target_compile_options(cimbar_dll PRIVATE -fvisibility=hidden -fvisibility-inlines-hidden)
    # 禁用 LTO：原项目全局启用了 INTERPROCEDURAL_OPTIMIZATION，会导致 SO 内部未被调用的
    # 导出函数（如 cimbar_get_version）在链接时被优化移除，动态符号表中找不到
    set_target_properties(cimbar_dll PROPERTIES INTERPROCEDURAL_OPTIMIZATION OFF)
    target_compile_options(cimbar_dll PRIVATE -fno-lto)
    target_link_options(cimbar_dll PRIVATE -fno-lto)
else()
    message(FATAL_ERROR "cimbar_dll requires either WIN32 (BUILD_DLL) or BUILD_LINUX_SO. "
                        "Static library build (BUILD_LINUX_QT) has been removed.")
endif()

if(WIN32)
    # Windows: 链接 Media Foundation + GDI + 系统库
    if(OPENCV_STATIC)
        target_link_libraries(cimbar_dll
            cimb_translator
            extractor
            correct_static
            wirehair
            zstd
            ${OPENCV_LIBS}
            -lws2_32 -liphlpapi -lsetupapi -lole32 -luuid -lcomctl32
            -lmfplat -lmf -lmfreadwrite -lmfuuid -loleaut32
        )
    else()
        target_link_libraries(cimbar_dll
            cimb_translator
            extractor
            correct_static
            wirehair
            zstd
            ${OPENCV_LIBS}
            -lmfplat -lmf -lmfreadwrite -lmfuuid -lole32 -loleaut32
        )
    endif()
elseif(DEFINED BUILD_LINUX_SO)
    # Linux .so: 内部静态链接所有依赖，对外仅暴露 CIMBAR_DLL_API 符号
    # OpenCV 通过顶层 BUILD_LINUX_SO 的 pkg-config 提供（静态库）
    # ${CPPFILESYSTEM}: GCC 8 的 std::filesystem 在独立的 libstdc++fs.a 中，需单独链接
    target_link_libraries(cimbar_dll
        cimb_translator
        extractor
        correct_static
        wirehair
        zstd
        ${OPENCV_LIBS}
        ${CPPFILESYSTEM}
        -lv4l2
        -lpthread
        -ldl
    )
    # 安装 .so 到 dist/lib
    install(TARGETS cimbar_dll LIBRARY DESTINATION lib)
endif()
