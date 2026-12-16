# Progress

最後更新：2026-12-17

## 目前階段

MCP Server（`2-Tasks/2-McpServer-實作.md`）M0～M3 完成並提交，正在 M4（Claude Code 連線）；之後 UI 任務 3（深色主題）。

## 下一步

M0 `97a584f`、M1 `b4a98a1`、M2 `f85f6e1`、M3 `2afdde0` 已提交，**尚未 push**（`origin` 停在 `d0eb0ca`）。

1. **M4：讓 Claude Code 的 `geobim` MCP 工具可用**
   - 已執行 `claude mcp add --transport http --scope project geobim http://127.0.0.1:8765/mcp`，產生 `C:\3-CPlusPlus\.mcp.json`（未提交）。
   - 使用者在 `/mcp` 核准後，`claude mcp get geobim` 仍顯示「Pending approval」，本次對話也沒有載入 `mcp__geobim__*` 工具；`~/.claude.json` 的 `enabledMcpjsonServers` 是空的。**先重新啟動 Claude Code**，啟動時核准 `geobim`，再用 `claude mcp get geobim` 確認狀態。
   - 連上後的完成條件：GeoBim 用 `--mcp` 啟動 → 呼叫 `run_lua` 執行 `scripts/tests/smoke.lua` 的內容（49/0）→ 呼叫 `screenshot` 確認畫面。
   - 之後：檢查 `Progress.md`「待人工測試」還有哪些能寫成 `scripts/tests/*.lua`；`.mcp.json` 請使用者確認後提交。
2. **人工測試**（見下方）。
3. **知識庫**：`0-知識庫` 仍是空的。建立骨架與第一批頁面（架構、資料模型、VTK 管線、建置與測試、Lua 腳本與 MCP），用 `kb-page` Skill。M4 的「知識庫頁面」併入這一項。

## 待使用者決定

- `geobim.lua` 只有部分寫錯時（例如 port 寫錯但 `autostart = true`），目前讀得到的值照用、會用預設 8765 開啟；是否改成「有錯就不自動開啟」。
- `1-System/1-系統重構.md`（使用者需求原文）仍寫「01-知識庫」，是否要統一。
- 截圖腳本（`PrintWindow`，需用 Windows PowerShell 5.1 執行）目前只在暫存資料夾，是否做成 Skill 或放進專案（MCP 的 `screenshot` 可取代大部分用途）。

## 待人工測試

- M2：「工具 → 執行腳本」開檔對話框，選 `8-Project/GeoBim/scripts/tests/smoke.lua`，「腳本輸出」面板顯示通過 49、失敗 0；「腳本輸出」按鈕能開關面板；面板右鍵「清除」。
- M3：「工具 → AI 連線 → MCP 伺服器」開啟後狀態列出現「MCP：127.0.0.1:8765」已確認（12-17）；**關閉後文字消失**尚未確認。
- 仍需人工（`smoke.lua` 無法涵蓋）：Ribbon 按鈕外觀與實際點擊；Dock 拖曳、浮動，拖曳時 VTK 視圖是否變黑或閃爍；VTK 滑鼠旋轉、平移、縮放；物件樹實際滑鼠點選。
- R3 / R4 的命令、「尚未實作」訊息、視角、圖層開關、屬性表連動、面板開關已由 `smoke.lua` 自動檢查（12-17 在 RelWithDebInfo / Release 與 MCP 都 49/0）。

## 測試方式

- 單元測試：`cmake --build --preset relwithdebinfo` → `ctest --preset relwithdebinfo`（7 個：core 3 個、`tst_objecttree`、`tst_luaengine`、`tst_luaformat`、`tst_mcpserver`）。
- 畫面與整合：`GeoBim.exe --script <檔案.lua>`（不套用沙箱）；或 `GeoBim.exe --mcp [--mcp-port n]` 後送 MCP 請求（`run_lua`、`screenshot`）。
- `PrintWindow` 截圖仍可用；Dock 拖曳、VTK 滑鼠操作仍靠人工。

## 已知問題

- 透過 MCP 觸發會開對話框的命令（`script.run`）會卡住該請求，直到使用者關閉對話框。
- 圖示暫用 Qt 內建 `QStyle` 標準圖示。
- VTK 色階圖例標題用英文「Z」（VTK 預設字型沒有中文）。
- R2 驗證時 RelWithDebInfo 曾一次啟動後自行結束（結束代碼 0），之後無法重現。
- UI Automation 在 Qt 樹狀清單上選取項目會選錯，不能用來自動測試物件樹（改用 Qt Test 與 Lua `geobim.ui.selectTreeItem`）。
- moc 無法解析含 `\"` 的 raw string（`R"(...)"`），Qt Test 檔案裡改用一般字串，否則 moc 輸出為空、連結失敗。
