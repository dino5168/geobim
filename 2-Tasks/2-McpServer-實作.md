# MCP Server 實作計畫 v1

依據：`2-McpServer.md`（加入 HTTP MCP server，用 Lua 當腳本語言，不要用 JSON）

## 已確認的決定（2026-12-17 與使用者討論）

| 項目 | 決定 |
|---|---|
| JSON 的範圍 | MCP 規定傳輸層用 JSON-RPC 2.0，這一層照規定用 JSON，但**只在一個檔案（`McpServer.cpp`）裡用 Qt 內建的 `QJsonDocument` 處理**。對外的工具**只有** `run_lua(script)`，AI 送 Lua 腳本來操作 GeoBim，回傳值也用 Lua 寫法（例如 `{ visible = true }`），不需要為每個功能寫 JSON Schema |
| 用途 | 1. 自動化測試：Claude 透過 MCP 觸發命令、讀取狀態、截圖，取代無法自動點擊的 SARibbon 人工測試<br>2. AI 操作 GeoBim：用自然語言請 Claude 操作軟體<br>3. 使用者腳本：Ribbon 提供「執行腳本」按鈕，MCP 和使用者腳本共用同一套 Lua API |
| HTTP | **Qt HttpServer**：用 Qt Maintenance Tool 為 6.8.3 msvc2022_64 加裝（使用者手動）。在 Qt 事件迴圈（UI 執行緒）裡處理請求，可以直接呼叫 UI 和 VTK，不需要跨執行緒 |
| 時程 | **R4 完成後**再做。這樣 Lua API 可以直接操作 `Project`、`Dataset`、`Grid`、`Layer`，不用改兩次 |

## 建議的技術選擇（實作 M0 時確認版本）

| 項目 | 建議 | 原因 |
|---|---|---|
| Lua | Lua 5.4（官方原始碼，用 FetchContent 下載，在 GeoBim 的 CMake 裡編成靜態函式庫） | MIT 授權、約 30 個 C 檔，自己編譯最單純 |
| C++ 綁定 | sol2 v3（MIT，只有標頭檔，FetchContent） | 用 C++ 寫綁定比直接寫 Lua C API 簡潔很多；M0 要先確認新版能在 MSVC 14.52 + C++20 編譯，不行就改用 Lua C API |
| MCP 傳輸 | Streamable HTTP，單一端點 `POST /mcp`，回應 `application/json`（不用 SSE） | 只有一次請求、一次回應，不需要伺服器主動推送 |
| 監聽位址 | 只綁 `127.0.0.1`，預設 port `8765`；檢查 `Origin` 標頭 | 只允許本機連線，避免 DNS rebinding 攻擊 |

---

## 架構

依賴方向：`app → mcp → script`、`app → ui → view → core`

| 目錄 / 函式庫 | 內容 | 依賴 |
|---|---|---|
| `src/script/` → `geobim_script` | `LuaEngine`：建立 Lua 環境、沙箱、攔截 `print`、執行逾時、把 Lua 值轉成 Lua 文字 | Qt Core、Lua、sol2 |
| `src/mcp/` → `geobim_mcp` | `McpServer`：Qt HttpServer、JSON-RPC 解析、MCP 方法（`initialize`、`tools/list`、`tools/call`、`ping`） | Qt Core、Qt HttpServer、`geobim_script` |
| `src/app/ScriptBindings.cpp` | 把 `ActionManager`、`MapView`、資料模型註冊成 Lua 的 `geobim` 模組 | 全部（只有 app 認識所有物件） |
| `scripts/` | `api.lua`（API 說明，會放進 `run_lua` 的工具說明）、`tests/*.lua`（自動化測試腳本） | — |

`geobim_script`、`geobim_mcp` 都不依賴 UI，可以直接寫 Qt Test。

### MCP 流程

```
Claude Code ──POST /mcp (JSON-RPC)──▶ McpServer
                                        │ tools/call run_lua { script = "..." }
                                        ▼
                                     LuaEngine.run(script)   ← UI 執行緒，直接呼叫綁定
                                        │ 收集 print 輸出 + 回傳值（轉成 Lua 文字）
                                        ▼
Claude Code ◀──JSON-RPC result（content: text）── McpServer
```

### 工具清單

| 工具 | 參數 | 說明 |
|---|---|---|
| `run_lua` | `script`（字串） | 執行 Lua 腳本，回傳 `print` 的輸出和最後的 `return` 值（Lua 寫法）。錯誤時 `isError = true`，附上錯誤訊息和 traceback |
| `screenshot` | 無 | 回傳 GeoBim 主視窗的 PNG（MCP image content）。用 `QWidget::grab()` 從程式內部擷取，不會拍到其他視窗 |

只有兩個工具；之後新增功能只要擴充 Lua API，不需要新增 MCP 工具。

### Lua API 草案（`geobim` 模組）

```lua
-- 命令（ActionManager）
geobim.action.list()                 --> { "file.new", "view.top", ... }
geobim.action.trigger("view.top")
geobim.action.checked("layer.contour")          --> true
geobim.action.setChecked("layer.contour", false)

-- 視圖（MapView）
geobim.view.preset("top")            -- "top" | "front" | "side" | "iso"
geobim.view.reset()
geobim.view.camera()                 --> { position = {x,y,z}, focal = {x,y,z} }

-- 圖層
geobim.layer.list()                  --> { { id = "surface", visible = true }, ... }
geobim.layer.setVisible("contour", false)

-- 資料模型（R4 完成後依實際類別調整）
geobim.project.datasets()
geobim.grid.info()                   --> { nx = 50, ny = 50, zmin = ..., zmax = ... }

-- 介面狀態（給自動化測試用）
geobim.ui.panelVisible("panel.objectTree")
geobim.ui.statusText()
geobim.ui.selectTreeItem("...")      -- 模擬點選物件樹
geobim.ui.propertyRows()             --> 屬性表內容

geobim.help()                        --> API 說明文字
```

### 安全與限制

- 沙箱：MCP 執行的腳本移除 `os.execute`、`io`、`loadfile`、`dofile`、`require`；使用者從 Ribbon 執行的腳本是否也要限制，見「待確認」。
- 逾時：用 `lua_sethook` 計算執行的指令數，超過時間（預設 5 秒）就中止，避免無窮迴圈卡住 UI。
- 每次 `run_lua` 用新的 Lua 環境，或用同一個環境（可以保留變數），見「待確認」。
- MCP server 預設關閉，從 Ribbon 開啟；狀態列顯示「MCP：127.0.0.1:8765」。

---

## 實作步驟

每一步完成後都要：建置 RelWithDebInfo 與 Release、執行並截圖、`ctest` 全部通過。

| 步驟 | 內容 | 完成條件 |
|---|---|---|
| M0 | 使用者用 Qt Maintenance Tool 加裝 Qt HttpServer；CMake 用 FetchContent 加入 Lua、sol2；`find_package(Qt6 ... HttpServer)` | 建置成功，`windeployqt` 會複製 `Qt6HttpServer.dll` |
| M1 | `geobim_script`：`LuaEngine`（沙箱、攔截 `print`、逾時、Lua 值轉文字、錯誤 traceback）；Qt Test | `ctest` 通過：正常執行、語法錯誤、執行錯誤、無窮迴圈逾時、沙箱擋下 `os.execute` |
| M2 | `ScriptBindings`：`geobim.action`、`view`、`layer`、`project`、`ui`；Ribbon 新增「工具」分頁：「執行腳本」（選 `.lua` 檔）、輸出顯示在新的「腳本輸出」Dock 面板 | 從 Ribbon 執行 `scripts/tests/smoke.lua`，輸出正確，畫面跟著改變 |
| M3 | `geobim_mcp`：`McpServer`（`initialize`、`notifications/initialized`、`tools/list`、`tools/call`、`ping`、檢查 `Origin`）；`run_lua`、`screenshot`；Ribbon「MCP 伺服器」開關；Qt Test 用 `QNetworkAccessManager` 送請求 | `ctest` 通過：初始化、列工具、執行腳本、錯誤的 JSON、不允許的 `Origin` |
| M4 | Claude Code 連線：`claude mcp add --transport http geobim http://127.0.0.1:8765/mcp`；把 `Progress.md`「待人工測試」能自動化的項目寫成 `scripts/tests/*.lua`；知識庫頁面 | Claude Code 能列出工具、執行 `smoke.lua`、取得截圖；人工測試清單只剩真正需要滑鼠的項目（拖曳 Dock、VTK 滑鼠操作） |

### 自動化測試能取代的人工測試

| 現在的人工測試 | 用 Lua 自動化 |
|---|---|
| Ribbon 按鈕都存在、文字正確 | `geobim.action.list()` 比對 `ActionIds.h` |
| 尚未實作的按鈕顯示「尚未實作」 | `trigger` 後檢查 `geobim.ui.statusText()` |
| 上 / 前 / 側視圖、重設視角 | `trigger` 後檢查 `geobim.view.camera()` + 截圖 |
| 三個圖層開關 | `setChecked` 後檢查 `geobim.layer.list()` |
| 點物件樹，屬性表跟著更新 | `selectTreeItem` 後檢查 `propertyRows()` |
| Dock 拖曳、VTK 滑鼠操作 | **仍需人工測試** |

注意：用 `trigger` 觸發的是 `QAction`，不是真的點擊 SARibbon 按鈕；按鈕本身有沒有接上 `QAction`，仍要靠截圖或人工確認一次。

---

## 待確認（實作前再討論）

1. Port 固定 `8765`，還是可以在設定檔（`geobim.lua`）修改？
2. MCP server 預設關閉、從 Ribbon 開啟，還是啟動參數 `--mcp` 開啟（自動化測試比較方便）？
3. 使用者從 Ribbon 執行的腳本，是否也套用沙箱（不能讀寫檔案）？
4. 每次 `run_lua` 用新的 Lua 環境，還是保留上一次的變數？
5. 設定檔是否也改用 Lua（`geobim.lua`），不用 JSON / INI？
