-- GeoBim 設定檔範例：複製到 GeoBim.exe 同一個目錄，改名為 geobim.lua。
-- 用 Lua 寫（沙箱環境，不能讀寫檔案）；沒有這個檔案時全部用預設值。
-- 啟動參數優先：--mcp 會開啟 MCP 伺服器，--mcp-port <n> 會覆蓋 port。

mcp = {
  port = 8765,         -- MCP 伺服器的 port（只監聽 127.0.0.1）
  autostart = false,   -- true：啟動 GeoBim 時自動開啟 MCP 伺服器
}
