# Progress

最後更新：2026-12-16

## 目前階段

GeoBim 重構（R0～R4），完成後再做 UI 任務 3（深色主題）。詳見 `1-System/1-系統重構-實作.md` 第二節。

## 下一步

1. **R0**：在 `C:\3-CPlusPlus` 建立 git 與 `.gitignore`，提交重構前的基準版本（提交前先請使用者確認）。
2. **R1**：分層目錄（core / view / ui / app）+ CMake 拆成 `geobim_core`、`geobim_view`、`geobim_ui`。
3. **R2**：圖層抽象化（`MapLayer`）。
4. **R3**：`ActionManager` + `RibbonBuilder`。
5. **R4**：資料模型 + Qt Test。
6. 知識庫骨架（可與重構並行）；內容頁等 R4 完成後再寫。

## 待人工測試（UI 任務 2）

- Ribbon 按鈕：分頁切換、圖層開關、上 / 前 / 側視圖、重設視角
- Dock 面板：拖曳、浮動、關閉後從「首頁 → 檢視」重開；拖曳時 VTK 視圖是否變黑或閃爍
- VTK 視圖：滑鼠旋轉、平移、縮放

## 已知問題

- 圖示暫用 Qt 內建 `QStyle` 標準圖示。
- VTK 色階圖例標題用英文「Z」（VTK 預設字型沒有中文）。
