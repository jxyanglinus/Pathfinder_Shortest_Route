cmake_minimum_required(VERSION 3.26)
project(PathfinderShortestRoute CXX RC)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Raylib 工具链目录（w64devkit + raylib）；可通过 -DRAYLIB_DIR=... 覆盖
set(RAYLIB_DIR "D:/Program Files/raylib-w64devkit" CACHE PATH "raylib-w64devkit root directory")

# 源码与运行时字符串统一使用 UTF-8，raylib 文本接口按 UTF-8 处理中文
# windres 默认预处理路径在含空格时可能调用失败，显式指定预处理命令
set(CMAKE_RC_FLAGS "${CMAKE_RC_FLAGS} --preprocessor=\"gcc -E -x c\"")

set(PROJECT_SRC
	src/main.cpp
	src/map.cpp
	src/render.cpp
	src/input.cpp
	src/platform.cpp
	src/timebase.cpp
	src/audio.cpp
	resources/app.rc
)

add_executable(Pathfinder ${PROJECT_SRC})

target_include_directories(Pathfinder PRIVATE
	include
	resources
)

# raylib 头文件仅传给 C++ 编译；资源编译（windres）不需要，也避免含空格路径传给 RC 预处理命令
target_compile_options(Pathfinder PRIVATE
	$<$<COMPILE_LANGUAGE:CXX>:-idirafter>
	$<$<COMPILE_LANGUAGE:CXX>:${RAYLIB_DIR}/include>
)

target_link_directories(Pathfinder PRIVATE "${RAYLIB_DIR}/lib")

target_link_libraries(Pathfinder PRIVATE
	raylib
	opengl32
	gdi32
	winmm
	shell32
	user32
	imm32
)

# 桌面图形程序，不弹出控制台窗口
target_link_options(Pathfinder PRIVATE -mwindows)

# 窗口图标同步到可执行文件旁，供 raylib SetWindowIcon 加载
add_custom_command(TARGET Pathfinder POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_if_different
		${CMAKE_CURRENT_SOURCE_DIR}/resources/app_icon.png
		$<TARGET_FILE_DIR:Pathfinder>/app_icon.png
	COMMENT "同步窗口图标到构建输出目录"
)

# 每次构建都把地图资源同步到可执行文件旁边的 maps 目录
add_custom_target(SyncMaps ALL
	COMMAND ${CMAKE_COMMAND} -E copy_directory
		${CMAKE_CURRENT_SOURCE_DIR}/maps
		$<TARGET_FILE_DIR:Pathfinder>/maps
	COMMENT "同步地图资源到构建输出目录"
)
add_dependencies(SyncMaps Pathfinder)

# 每次构建都把字体资源同步到可执行文件旁边的 fonts 目录
add_custom_target(SyncFonts ALL
	COMMAND ${CMAKE_COMMAND} -E copy_directory
		${CMAKE_CURRENT_SOURCE_DIR}/resources/fonts
		$<TARGET_FILE_DIR:Pathfinder>/fonts
	COMMENT "同步字体资源到构建输出目录"
)
add_dependencies(SyncFonts Pathfinder)

# 每次构建都把音频资源同步到可执行文件旁边的 audio 目录
add_custom_target(SyncAudio ALL
	COMMAND ${CMAKE_COMMAND} -E copy_directory
		${CMAKE_CURRENT_SOURCE_DIR}/resources/audio
		$<TARGET_FILE_DIR:Pathfinder>/audio
	COMMENT "同步音频资源到构建输出目录"
)
add_dependencies(SyncAudio Pathfinder)
