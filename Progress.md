# Progress

最後更新：2026-12-16

## 目前階段

GeoBim 重構（R0～R4），完成後再做 UI 任務 3（深色主題）。詳見 `1-System/1-系統重構-實作.md` 第二節。

## 下一步

R0、R1 已完成（R1 commit 見 `History/2026-12.md`）。分層：`src/core`（`geobim_core`）、`src/view`（`geobim_view`）、`src/ui`（`geobim_ui`）、`src/app`（`GeoBim.exe`）。

1. **R2**：圖層抽象化。在 `src/view/` 定義 `MapLayer` 介面與 `SurfaceLayer`、`ContourLayer`、`ScalarBarLayer`；`MapView` 只管理圖層清單與相機。完成條件：地圖分頁的三個圖層開關正常，畫面與 R1 一致。
2. **R3**：`ActionManager` + `RibbonBuilder`（放 `src/ui/`）。
3. **R4**：資料模型（`src/core/`）+ Qt Test。
4. 知識庫骨架（資料夾 `0-知識庫`，目前是空的，可與重構並行）；內容頁等 R4 完成後再寫。

## 待使用者決定

- `1-System/1-系統重構.md`（使用者需求原文）仍寫「01-知識庫」，是否要統一。
- 截圖腳本（`PrintWindow`）目前只在暫存資料夾，是否做成 Skill 或放進專案（見 History 2026-12-16 R1）。

## 待人工測試（UI 任務 2）

- Ribbon 按鈕：分頁切換、圖層開關、上 / 前 / 側視圖、重設視角
- Dock 面板：拖曳、浮動、關閉後從「首頁 → 檢視」重開；拖曳時 VTK 視圖是否變黑或閃爍
- VTK 視圖：滑鼠旋轉、平移、縮放
- （R1）點物件樹不同項目，屬性表要跟著更新（改由 `ObjectTreePanel` → `PropertyPanel` 訊號連接）

## 已知問題

- 圖示暫用 Qt 內建 `QStyle` 標準圖示。
- VTK 色階圖例標題用英文「Z」（VTK 預設字型沒有中文）。
