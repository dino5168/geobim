cmake_minimum_required(VERSION 3.25)

project(GeoBim VERSION 0.1.0 LANGUAGES C CXX)   # C：Lua 原始碼

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

if(MSVC)
    # 原始碼（含第三方套件）一律以 UTF-8 解讀
    add_compile_options(/utf-8)
endif()

# 執行檔與 DLL 放在同一個目錄，方便直接執行
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# ---- 相依套件 -------------------------------------------------------------

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Widgets OpenGLWidgets Svg Network HttpServer Test)

find_package(VTK 9.7 REQUIRED COMPONENTS
    CommonCore
    CommonColor
    CommonDataModel
    FiltersCore
    FiltersSources
    GUISupportQt
    InteractionStyle
    RenderingAnnotation
    RenderingCore
    RenderingFreeType
    RenderingOpenGL2
)

include(cmake/Dependencies.cmake)   # SARibbon、Qt Advanced Docking System
include(cmake/Scripting.cmake)      # Lua 5.4、sol2

# ---- 各層（依賴方向：app → ui → view → core）------------------------------

add_subdirectory(src/core)
add_subdirectory(src/script)
add_subdirectory(src/mcp)
add_subdirectory(src/view)
add_subdirectory(src/ui)
add_subdirectory(src/app)

# ---- 單元測試（Qt Test，用 ctest 執行）-------------------------------------

enable_testing()
add_subdirectory(tests)

set_property(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" PROPERTY VS_STARTUP_PROJECT GeoBim)
