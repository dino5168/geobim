# C:\3-CPlusPlus 工作區

## 開始作業時

1. 讀 `Progress.md`：目前進度、下一步、待決定事項。
2. 需要技術細節時查 `0-知識庫/`（HTML，需用 `0-知識庫/serve.ps1` 開本地伺服器閱讀）。
3. 過去的決定與原因在 `History/YYYY-MM.md`。

## 目錄

| 目錄 | 內容 |
|---|---|
| `1-System/` | 系統規劃：`1-系統重構.md`（需求）、`1-系統重構-實作.md`（討論結果與重構步驟 R0～R4） |
| `2-Tasks/` | 任務計畫：`1-UI實作計畫.md`（任務 1～3） |
| `3-Tech/` | 技術選型：`1-技術框架v1.md` |
| `8-Project/GeoBim/` | GeoBim 程式碼（C++20、Qt 6 + SARibbon + Qt ADS + VTK） |
| `0-知識庫/` | 系統運作說明（HTML + CSS3，anime.js / three.js / LogicFlow） |
| `History/` | 依月份記錄完成的事 |

## 環境重點

- Windows 11、PowerShell 7；只有 Visual Studio Community 2026（MSVC 14.52），VS 2022 已移除。
- Qt 6.8.3：`C:\Qt\6.8.3\msvc2022_64`（已加裝 HttpServer、WebSockets）；VTK 9.7.2（只有 Release，含 Qt 模組）：`C:\dev\vtk-9.7.2`。
- Qt 沒有 Maintenance Tool，加裝模組用 aqtinstall：`uvx --from aqtinstall aqt install-qt windows desktop 6.8.3 win64_msvc2022_64 --noarchives -m <模組> --outputdir C:\Qt`。
- GeoBim 建置：`cmake --preset vs2026` → `cmake --build --preset relwithdebinfo`（不提供 Debug，因為 VTK 只有 Release 版）。
- GeoBim 測試：`ctest --preset relwithdebinfo`（或 `release`），測試在 `8-Project/GeoBim/tests/`（Qt Test）。
- GeoBim 整合測試：`GeoBim.exe --script <檔案.lua>`；或 `GeoBim.exe --mcp` 後用 MCP 工具 `run_lua` / `screenshot`（`.mcp.json` 的 `geobim`，127.0.0.1:8765）。Lua API 見 `8-Project/GeoBim/scripts/api.lua`，煙霧測試 `scripts/tests/smoke.lua`。
- 產生器用 `Visual Studio 18 2026`，不用 PATH 上 MinGW 的 Ninja。
- 版本控制：整個工作區一個 git repo（`C:\3-CPlusPlus`，分支 `main`）；提交前先請使用者確認。
- 遠端 `origin`：https://github.com/dino5168/geobim（push 會上傳整個工作區，含文件與筆記）。
- Windows PowerShell 5.1 執行含中文的 `.ps1` 時，檔案要存成含 BOM 的 UTF-8。

## 規則

- 以繁體中文回答與撰寫文件。
- 滾動式開發：有問題先與使用者討論；需要重複使用的做法，建議使用者建立 Rule 或 Skill。
- 修改 GeoBim 後：建置 RelWithDebInfo 與 Release、執行並截圖確認；SARibbon 按鈕不支援 UI Automation，無法自動點擊的項目要請使用者人工測試。
- 截圖用 `PrintWindow` 擷取 GeoBim 自己的視窗，不要用螢幕擷取（會拍到使用者的其他視窗）。
- **收尾規則**：告一段落時用 `wrap-up` Skill（更新 `Progress.md` → 完成的項目移到 `History/` → 程式結構有變時更新知識庫 → 提醒使用者執行 `/clear`）。
- 建立或更新知識庫頁面時用 `kb-page` Skill。
- Skill 位置：`.claude/skills/`。
- `CLAUDE.md`、`Progress.md` 各保持約 100 行內。
