# 單元測試：每個 tst_*.cpp 編成一個測試執行檔，用 ctest 執行
#   cmake --build --preset relwithdebinfo
#   ctest --preset relwithdebinfo

# 建立一個 Qt Test 測試：geobim_add_test(<名稱> <要連結的函式庫>...)
function(geobim_add_test name)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE ${ARGN} Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
    # 測試執行檔與 Qt DLL 不在同一個目錄，執行時把 Qt 的 bin 加到 PATH
    set_tests_properties(${name} PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    )
endfunction()

add_subdirectory(core)
add_subdirectory(ui)
add_subdirectory(script)
add_subdirectory(deps)
