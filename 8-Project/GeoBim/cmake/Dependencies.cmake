# 第三方 UI 套件：用 FetchContent 下載原始碼，與 GeoBim 一起建置
include(FetchContent)

# ---- SARibbon（MIT）-------------------------------------------------------
set(SARIBBON_BUILD_EXAMPLES        OFF CACHE BOOL "" FORCE)
set(SARIBBON_BUILD_STATIC_LIBS     OFF CACHE BOOL "" FORCE)
set(SARIBBON_USE_FRAMELESS_LIB     OFF CACHE BOOL "" FORCE)  # 先用 SARibbon 內建的無邊框處理，不用 QWindowKit
set(SARIBBON_INSTALL_IN_CURRENT_DIR OFF CACHE BOOL "" FORCE)

FetchContent_Declare(SARibbon
    GIT_REPOSITORY https://github.com/czyt1988/SARibbon.git
    GIT_TAG        v2.11.0
    GIT_SHALLOW    TRUE
)

# ---- Qt Advanced Docking System（LGPL 2.1）--------------------------------
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_STATIC   OFF CACHE BOOL "" FORCE)

FetchContent_Declare(QtADS
    GIT_REPOSITORY https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System.git
    GIT_TAG        v5.1.1
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(SARibbon QtADS)
