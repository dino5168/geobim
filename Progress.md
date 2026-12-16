# Progress

最後更新：2026-12-17

## 目前階段

GeoBim 重構 R0～R4 完成並提交；接著是 MCP Server（`2-Tasks/2-McpServer-實作.md`），之後 UI 任務 3（深色主題）。

## 下一步

R0～R4 已提交並 push 到 `origin`（https://github.com/dino5168/geobim）；R4 `ac58a50`，`ctest` 4/4 通過（細節見 `History/2026-12.md`）。

1. **人工測試 R3 + R4**（見下方）。
2. **MCP Server**：計畫在 `2-Tasks/2-McpServer-實作.md`（步驟 M0～M4，5 項待確認已於 12-17 決定）。M0 `97a584f`、M1 `b4a98a1`、M2 `f85f6e1` 已提交；**M3 完成**（MCP 伺服器 `run_lua` + `screenshot`、Ribbon 開關、`--mcp` / `--mcp-port`、設定檔 `geobim.lua`；端到端 smoke 49/0，尚未提交）；下一步 M4：Claude Code 連線（`claude mcp add --transport http geobim http://127.0.0.1:8765/mcp`）。
3. 知識庫骨架（`0-知識庫` 目前是空的）與第一批內容頁（架構、資料模型、VTK 管線、建置與測試）。

## 待使用者決定

- `1-System/1-系統重構.md`（使用者需求原文）仍寫「01-知識庫」，是否要統一。
- 截圖腳本（`PrintWindow`，需用 Windows PowerShell 5.1 執行）目前只在暫存資料夾，是否做成 Skill 或放進專案。

## 待人工測試

- M2：「工具」分頁 →「執行腳本」開檔對話框，選 `8-Project/GeoBim/scripts/tests/smoke.lua` 執行後，「腳本輸出」面板顯示通過 48、失敗 0；「腳本輸出」按鈕能開關面板；面板右鍵「清除」
- M3：「工具 → AI 連線 → MCP 伺服器」開關：開啟後狀態列右側出現「MCP：127.0.0.1:8765」，關閉後消失
- 下列 R3 / R4 項目大多已由 `smoke.lua` 涵蓋（命令、尚未實作訊息、視角、圖層開關、屬性表連動、面板開關）；仍需人工的是按鈕外觀與實際點擊、Dock 拖曳、VTK 滑鼠操作

- Ribbon 按鈕（R3 改由 ActionManager 提供）：四個分頁的按鈕位置、文字、圖示與 R2 相同；「新增」「匯入 IFC」「復原」等顯示「尚未實作」；上 / 前 / 側視圖、重設視角
- 地圖分頁的三個圖層開關（R4 改經過資料模型）：能關閉再開啟；關閉「色彩填色」時狀態列座標停在「—」；選取物件樹的「等值線」後切換開關，屬性表的「顯示」跟著變
- Dock 面板：拖曳、浮動、關閉後從「首頁 → 檢視」重開；拖曳時 VTK 視圖是否變黑或閃爍
- VTK 視圖：滑鼠旋轉、平移、縮放
- 物件樹點選與屬性表連動已由 `tst_objecttree` 自動測試；實際滑鼠點選仍請確認一次

## 測試方式

- 單元測試：`cmake --build --preset relwithdebinfo` → `ctest --preset relwithdebinfo`（core：Grid / Dataset / Project；ui：物件樹 + 屬性表，offscreen）。
- 畫面：`PrintWindow` 截圖；Ribbon、Dock、VTK 滑鼠操作仍靠人工測試（MCP + Lua 完成後可自動化大部分）。

## 已知問題

- `geobim.lua` 有部分錯誤時，讀得到的值照用（例如 port 寫錯但 `autostart = true`，會用預設 8765 開啟）。
- 透過 MCP 觸發會開對話框的命令（`script.run`）會卡住該請求，直到使用者關閉對話框。

- 圖示暫用 Qt 內建 `QStyle` 標準圖示。
- VTK 色階圖例標題用英文「Z」（VTK 預設字型沒有中文）。
- R2 驗證時 RelWithDebInfo 曾一次啟動後自行結束（結束代碼 0），之後無法重現。
- UI Automation 在 Qt 樹狀清單上選取項目會選錯，不能用來自動測試物件樹。
