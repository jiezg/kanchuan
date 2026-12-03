cmake_minimum_required(VERSION 3.10)

if(DEFINED CMAKE_TOOLCHAIN_FILE AND CMAKE_VERSION VERSION_GREATER_EQUAL "3.14")
	set(X_VCPKG_APPLOCAL_DEPS_INSTALL ON CACHE BOOL "Install vcpkg runtime dependencies with executables")
endif()

project ( libcimbar )
enable_testing()

set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
	set(CMAKE_INSTALL_PREFIX "${libcimbar_SOURCE_DIR}/dist" CACHE PATH "..." FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
add_definitions("-DLIBCIMBAR_PROJECT_ROOT=\"${libcimbar_SOURCE_DIR}\"")

# reproducible build, hopefully
if(NOT MSVC)
	add_compile_options(
		-ffile-prefix-map=${CMAKE_SOURCE_DIR}=.
		-ffile-prefix-map=${CMAKE_BINARY_DIR}=.
	)
endif()

if("${CMAKE_BUILD_TYPE}" STREQUAL "")
	set(CMAKE_BUILD_TYPE "RelWithDebInfo")
	set(CMAKE_C_FLAGS "${CFLAGS} -Wall -std=c99 -Os -fPIC")
	set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-Wall -Wextra -Wpedantic -Wdeprecated -g -O2 -fPIC")
endif()

if(DEFINED USE_WASM)  # wasm build needs OPENCV_DIR defined
	set(DISABLE_TESTS true)
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DGF256_TARGET_MOBILE")
	set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-Os")

	file( GLOB OPENCV_LIBS "${OPENCV_DIR}/opencv-build-wasm/build_wasm/lib/*.a" )
	file( GLOB opencv_include_modules "${OPENCV_DIR}/modules/*/include" )
	include_directories(
		${OPENCV_DIR}/include/
		${OPENCV_DIR}/opencv-build-wasm/build_wasm/
		${opencv_include_modules}
	)
elseif(DEFINED OPENCV_DIR)
	# === kanchuan 扩展：MinGW32 等无预编译 OpenCV 包的环境，手动指定路径 ===
	set(OpenCV_INCLUDE_DIRS "${OPENCV_DIR}/include")
	if(OPENCV_STATIC)
		file(GLOB OPENCV_LIBS "${OPENCV_DIR}/x64/mingw/staticlib/libopencv_*.a"
		                      "${OPENCV_DIR}/x64/mingw/staticlib/liblib*.a"
		                      "${OPENCV_DIR}/x64/mingw/staticlib/libIlmImf.a"
		                      "${OPENCV_DIR}/x64/mingw/staticlib/libzlib.a")
	else()
		file(GLOB OPENCV_LIBS "${OPENCV_DIR}/x64/mingw/bin/*.dll" "${OPENCV_DIR}/x64/mingw/lib/*.dll.a")
	endif()
	include_directories(${OpenCV_INCLUDE_DIRS})
else()  # if not wasm, go find opencv. 3 or 4 should both work
	find_package(OpenCV REQUIRED)
	include_directories(${OpenCV_INCLUDE_DIRS})
endif()

if(MSVC)
	find_package(glfw3 CONFIG REQUIRED)
	find_package(unofficial-angle CONFIG REQUIRED)
	set(PLATFORM_GL unofficial::angle::libGLESv2 unofficial::angle::libEGL)
	get_target_property(ANGLE_EGL_RELEASE_DLL unofficial::angle::libEGL IMPORTED_LOCATION_RELEASE)
	get_target_property(ANGLE_EGL_DEBUG_DLL unofficial::angle::libEGL IMPORTED_LOCATION_DEBUG)
else()
	set(PLATFORM_GL GL)
endif()

if(DEFINED BUILD_PORTABLE_LINUX)
	find_package(PkgConfig REQUIRED)
	pkg_check_modules(OPENCV4 REQUIRED opencv4)
	link_directories(${OPENCV4_STATIC_LIBRARY_DIRS})

	# statically link c++/gcc (not libc!!)
	set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO} -static-libstdc++ -static-libgcc")
endif()

# === kanchuan 扩展：Windows DLL 构建 flags（静态链接 C++ 运行时以减少依赖） ===
if(DEFINED BUILD_DLL AND MINGW)
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -static-libstdc++ -static-libgcc")
	set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static-libstdc++ -static-libgcc")
endif()

# === kanchuan 扩展：Linux .so 构建 flags + Qt5 前缀 ===
if(DEFINED BUILD_LINUX_SO)
	find_package(PkgConfig REQUIRED)
	pkg_check_modules(OPENCV4 REQUIRED opencv4)
	link_directories(${OPENCV4_STATIC_LIBRARY_DIRS})
	# OpenCV 4.x 头文件路径：pkg-config 返回 -I/opt/opencv/include/opencv4
	# 代码用 #include <opencv2/opencv.hpp>，需要此包含路径
	include_directories(${OPENCV4_INCLUDE_DIRS})
	# 强制设置 OPENCV_LIBS：覆盖 OPENCV_DIR 分支可能设置的空值
	set(OPENCV_LIBS ${OPENCV4_LIBRARIES} ${OPENCV4_STATIC_LIBRARIES})
	# .so 内部静态链接 libstdc++/libgcc，仅动态依赖 glibc
	set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO} -static-libstdc++ -static-libgcc")
	# 启用位置无关代码（.so 必须）
	set(CMAKE_POSITION_INDEPENDENT_CODE ON)
	# Qt5 安装前缀（构建环境 /opt/qt5），可通过命令行覆盖
	if(NOT DEFINED CMAKE_PREFIX_PATH)
		set(CMAKE_PREFIX_PATH "/opt/qt5" CACHE PATH "Qt5 install prefix")
	endif()
endif()

if(NOT DEFINED OPENCV_LIBS)
	set(OPENCV_LIBS "opencv_calib3d" "opencv_imgcodecs" "opencv_imgproc" "opencv_photo" "opencv_core" ${OPENCV4_STATIC_LIBRARIES})
endif()

if(NOT DEFINED CPPFILESYSTEM)
	set(CPPFILESYSTEM "stdc++fs")
endif()

# special snowflake MSVC section
if(MSVC)
	add_compile_options(/FI "iso646.h" /utf-8)

	set(CPPFILESYSTEM "")
endif()

set (PROJECTS
	src/lib/bit_file
	src/lib/chromatic_adaptation
	src/lib/cimb_translator
	src/lib/cimbar_js
	src/lib/compression
	src/lib/encoder
	src/lib/extractor
	src/lib/fountain
	src/lib/gui
	src/lib/image_hash
	src/lib/serialize
	src/lib/util

	src/third_party_lib/base91
	src/third_party_lib/cxxopts
	src/third_party_lib/intx
	src/third_party_lib/libcorrect
	src/third_party_lib/libpopcnt
	src/third_party_lib/wirehair
	src/third_party_lib/zstd
)

# === kanchuan 扩展：移植构建跳过 cimbar_js（依赖 emscripten/GLFW，移植环境无此库） ===
# gui 是 INTERFACE 库（仅头文件），无副作用，保留不影响
if(DEFINED KANCHUAN_BUILD)
	list(REMOVE_ITEM PROJECTS src/lib/cimbar_js)
endif()

if(NOT DEFINED USE_WASM AND NOT DEFINED KANCHUAN_BUILD)
set(PROJECTS
	${PROJECTS}

	src/exe/cimbar
	src/exe/cimbar_extract
	src/exe/cimbar_recv
	src/exe/cimbar_recv2
	src/exe/cimbar_send
	src/exe/build_image_assets
)
endif()

include_directories(
	${libcimbar_SOURCE_DIR}/src/lib
	${libcimbar_SOURCE_DIR}/src/third_party_lib
)

foreach(proj ${PROJECTS})
	add_subdirectory(${proj} build/${proj})
endforeach()

if(MSVC)
	install(FILES "${ANGLE_EGL_RELEASE_DLL}" DESTINATION bin CONFIGURATIONS Release RelWithDebInfo MinSizeRel)
	install(FILES "${ANGLE_EGL_DEBUG_DLL}" DESTINATION bin CONFIGURATIONS Debug)
endif()

# === kanchuan 扩展点：添加外部的 cimbar_dll / gui_qt ===
# 此扩展点在原项目 lib target 创建之后，cimbar_dll 可正常链接 cimb_translator 等
# 用法：cmake -DKANCHUAN_BUILD=ON -DKANCHUAN_EXT_FILE=/path/to/kanchuan_ext.cmake ...
if(DEFINED KANCHUAN_EXT_FILE)
	include(${KANCHUAN_EXT_FILE})
endif()


