# geobim_mcp：MCP 伺服器（Qt HttpServer、JSON-RPC）與 run_lua 工具。不依賴 UI。
# JSON 只在 McpServer.cpp 處理；工具收到 QVariantMap、回傳 McpToolResult
add_library(geobim_mcp STATIC
    McpServer.h
    McpServer.cpp
    McpTools.h
    McpTools.cpp
)

target_include_directories(geobim_mcp PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(geobim_mcp
    PUBLIC  Qt6::Core geobim_script
    PRIVATE Qt6::Network Qt6::HttpServer
)
