# Progress

最後更新：2026-12-16

## 目前階段

GeoBim 重構（R0～R4），完成後再做 UI 任務 3（深色主題）。詳見 `1-System/1-系統重構-實作.md` 第二節。

## 下一步

R0、R1、R2 已提交；R3 程式完成、建置與截圖通過，**尚未提交**（細節見 `History/2026-12.md`）。

1. **R3 收尾**：使用者人工測試（見下方）通過後，提交 R3（`src/ui/ActionIds.h`、`ActionManager`、`RibbonBuilder`、`src/app/MainWindow`）。
2. **R4**：資料模型 `Project`、`Dataset`、`Grid`、`Layer`（放 `src/core/`，只依賴 Qt Core，命名空間 `geobim::`）取代假資料；物件樹、屬性表改用資料模型；`TestSurface` 改由 core 的 `Grid` 提供；`core` 加入 Qt Test。完成條件：`ctest` 全部通過，物件樹與屬性表顯示資料模型內容。
3. **MCP Server**（R4 之後）：HTTP MCP + Lua 腳本，計畫在 `2-Tasks/2-McpServer-實作.md`（步驟 M0～M4，有 5 項待確認）。M0 前請使用者用 Qt Maintenance Tool 加裝 Qt HttpServer。
4. 知識庫骨架（`0-知識庫` 目前是空的，可與重構並行）；內容頁等 R4 完成後再寫。

## 待使用者決定

- `1-System/1-系統重構.md`（使用者需求原文）仍寫「01-知識庫」，是否要統一。
- 截圖腳本（`PrintWindow`，需用 Windows PowerShell 5.1 執行）目前只在暫存資料夾，是否做成 Skill 或放進專案。

## 待人工測試

- Ribbon 按鈕（R3 改由 ActionManager 提供）：四個分頁的按鈕位置、文字、圖示與 R2 相同；「新增」「匯入 IFC」「復原」等顯示「尚未實作」；上 / 前 / 側視圖、重設視角
- 地圖分頁的三個圖層開關（R2）：能關閉再開啟；關閉「色彩填色」時狀態列座標停在「—」
- Dock 面板：拖曳、浮動、關閉後從「首頁 → 檢視」重開；拖曳時 VTK 視圖是否變黑或閃爍
- VTK 視圖：滑鼠旋轉、平移、縮放
- （R1）點物件樹不同項目，屬性表要跟著更新

## 已知問題

- 圖示暫用 Qt 內建 `QStyle` 標準圖示。
- VTK 色階圖例標題用英文「Z」（VTK 預設字型沒有中文）。
- R2 驗證時 RelWithDebInfo 曾一次啟動後自行結束（結束代碼 0），之後無法重現。
