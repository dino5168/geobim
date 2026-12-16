cmake_minimum_required(VERSION 3.25)

project(GeoBim VERSION 0.1.0 LANGUAGES CXX)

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

find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets OpenGLWidgets Svg)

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

# ---- 執行檔 ---------------------------------------------------------------

add_executable(GeoBim WIN32
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/MapView.h
    src/MapView.cpp
    resources/resources.qrc
)

target_link_libraries(GeoBim PRIVATE
    Qt6::Widgets
    Qt6::OpenGLWidgets
    SARibbonBar::SARibbonBar
    ads::qtadvanceddocking-qt6
    ${VTK_LIBRARIES}
)

# VTK 的渲染、互動等模組需要在執行時註冊，否則畫面會是空的
vtk_module_autoinit(TARGETS GeoBim MODULES ${VTK_LIBRARIES})

# ---- 部署：把執行需要的 DLL 複製到輸出目錄 ---------------------------------

find_program(GEOBIM_WINDEPLOYQT windeployqt
    HINTS "${Qt6_DIR}/../../../bin"
    REQUIRED
)

add_custom_command(TARGET GeoBim POST_BUILD
    # VTK、SARibbon、Qt ADS 等連結到的 DLL
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_RUNTIME_DLLS:GeoBim> $<TARGET_FILE_DIR:GeoBim>
    # Qt 的 DLL 與 plugins（platforms、styles 等）
    COMMAND "${GEOBIM_WINDEPLOYQT}"
        $<IF:$<CONFIG:Debug>,--debug,--release>
        --no-translations
        --no-system-d3d-compiler
        --no-opengl-sw
        --no-compiler-runtime
        --verbose 0
        "$<TARGET_FILE:GeoBim>"
    COMMAND_EXPAND_LISTS
    COMMENT "部署 GeoBim 執行所需的 DLL"
)

set_property(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" PROPERTY VS_STARTUP_PROJECT GeoBim)
