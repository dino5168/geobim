#pragma once

#include <QString>

// 設定檔 geobim.lua（與 GeoBim.exe 同目錄）。用沙箱 Lua 環境執行，讀取全域變數，例如：
//   mcp = { port = 8765, autostart = false }
// 檔案不存在時全部用預設值；有錯誤時 error 說明原因，讀到一半的值仍然有效
struct AppConfig
{
    quint16 mcpPort   = 8765;
    bool mcpAutostart = false;
    QString error;

    static AppConfig load(const QString& path);
};
