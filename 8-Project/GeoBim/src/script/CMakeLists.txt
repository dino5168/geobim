# geobim_script：Lua 執行環境（沙箱、print 攔截、逾時、記憶體上限、Lua 值轉文字）。
# 只依賴 Qt Core、Lua、sol2，不依賴 UI
add_library(geobim_script STATIC
    LuaEngine.h
    LuaEngine.cpp
    LuaFormat.h
    LuaFormat.cpp
)

target_include_directories(geobim_script PUBLIC "${PROJECT_SOURCE_DIR}/src")
# 所有用到 sol2 的程式都要用同一組設定（否則違反 ODR），所以設成 PUBLIC
# SOL_PRINT_ERRORS=0：C++ 例外已經轉成 Lua 錯誤回傳，不要再印到 stderr
target_compile_definitions(geobim_script PUBLIC SOL_ALL_SAFETIES_ON=1 SOL_PRINT_ERRORS=0)
target_link_libraries(geobim_script PUBLIC Qt6::Core lua::lua sol2::sol2)
