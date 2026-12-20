cmake_minimum_required(VERSION 3.26)
project(PathfinderShortestRoute CXX RC)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 源码保持 UTF-8，执行字符集转为 GBK，配合 ANSI 版 EasyX 正确显示中文
add_compile_options(-fexec-charset=GBK)

# Dev-C++ 自带的 windres 在默认预处理路径含空格时会调用失败，改为使用 PATH 中的 gcc
set(CMAKE_RC_FLAGS "${CMAKE_RC_FLAGS} --preprocessor=\"gcc -E -x c\"")

set(PROJECT_SRC
	src/main.cpp
	src/map.cpp
	src/render.cpp
	src/input.cpp
	resources/app.rc
)

add_executable(Pathfinder ${PROJECT_SRC})

target_include_directories(Pathfinder PRIVATE include resources)

# EasyX 与它依赖的 Windows 系统库，GCC 不识别 EasyX 头文件里的自动链接指令，必须显式给出
target_link_libraries(Pathfinder PRIVATE
	easyx
	gdi32
	gdiplus
	ole32
	oleaut32
	uuid
	winmm
	msimg32
	imm32
)

# 桌面图形程序，不弹出控制台窗口
target_link_options(Pathfinder PRIVATE -mwindows)

# 每次构建都把地图资源同步到可执行文件旁边的 maps 目录
add_custom_target(SyncMaps ALL
	COMMAND ${CMAKE_COMMAND} -E copy_directory
		${CMAKE_CURRENT_SOURCE_DIR}/maps
		$<TARGET_FILE_DIR:Pathfinder>/maps
	COMMENT "同步地图资源到构建输出目录"
)
add_dependencies(SyncMaps Pathfinder)
