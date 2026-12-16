# 腳本相關的第三方套件：Lua 5.4（MIT）與 sol2（MIT，只有標頭檔）
# Lua 官方原始碼沒有 CMakeLists.txt，這裡自己編成靜態函式庫 lua::lua
include(FetchContent)

# ---- Lua 5.4 ---------------------------------------------------------------
FetchContent_Declare(Lua
    URL      https://www.lua.org/ftp/lua-5.4.8.tar.gz
    URL_HASH SHA256=4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

# ---- sol2（C++ 綁定）-------------------------------------------------------
set(SOL2_BUILD_LUA OFF CACHE BOOL "" FORCE)   # Lua 由上面自己編譯
FetchContent_Declare(sol2
    GIT_REPOSITORY https://github.com/ThePhD/sol2.git
    GIT_TAG        v3.5.0
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(Lua sol2)

# Lua 的 src/ 目錄：除了 lua.c（直譯器）與 luac.c（編譯器）的 main，全部編進函式庫
file(GLOB GEOBIM_LUA_SOURCES "${lua_SOURCE_DIR}/src/*.c")
list(REMOVE_ITEM GEOBIM_LUA_SOURCES
    "${lua_SOURCE_DIR}/src/lua.c"
    "${lua_SOURCE_DIR}/src/luac.c"
)

add_library(geobim_lua STATIC ${GEOBIM_LUA_SOURCES})
add_library(lua::lua ALIAS geobim_lua)
set_target_properties(geobim_lua PROPERTIES LINKER_LANGUAGE C)
target_include_directories(geobim_lua SYSTEM PUBLIC "${lua_SOURCE_DIR}/src")
if(MSVC)
    # Lua 原始碼使用標準 C 函式（strcpy 等），關閉 MSVC 的安全性警告
    target_compile_definitions(geobim_lua PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
