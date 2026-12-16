# GeoBim 執行檔：main 與 MainWindow，只負責把各層組裝起來
add_executable(GeoBim WIN32
    main.cpp
    MainWindow.h
    MainWindow.cpp
    ScriptBindings.h
    ScriptBindings.cpp
    AppConfig.h
    AppConfig.cpp
    "${PROJECT_SOURCE_DIR}/resources/resources.qrc"
)

target_link_libraries(GeoBim PRIVATE geobim_ui geobim_script geobim_mcp)

# main.cpp 會用到 VTK 的標頭（QVTKOpenGLNativeWidget），同樣需要模組註冊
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
