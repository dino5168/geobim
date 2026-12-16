# MCP Server 實作計畫 v1

依據：`2-McpServer.md`（加入 HTTP MCP server，用 Lua 當腳本語言，不要用 JSON）

## 已確認的決定（2026-12-17 與使用者討論）

| 項目 | 決定 |
|---|---|
| JSON 的範圍 | MCP 規定傳輸層用 JSON-RPC 2.0，這一層照規定用 JSON，但**只在一個檔案（`McpServer.cpp`）裡用 Qt 內建的 `QJsonDocument` 處理**。對外的工具**只有** `run_lua(script)`，AI 送 Lua 腳本來操作 GeoBim，回傳值也用 Lua 寫法（例如 `{ visible = true }`），不需要為每個功能寫 JSON Schema |
| 用途 | 1. 自動化測試：Claude 透過 MCP 觸發命令、讀取狀態、截圖，取代無法自動點擊的 SARibbon 人工測試<br>2. AI 操作 GeoBim：用自然語言請 Claude 操作軟體<br>3. 使用者腳本：Ribbon 提供「執行腳本」按鈕，MCP 和使用者腳本共用同一套 Lua API |
| HTTP | **Qt HttpServer**：用 aqtinstall 為 6.8.3 msvc2022_64 加裝（本機 Qt 沒有 Maintenance Tool，見 M0）。在 Qt 事件迴圈（UI 執行緒）裡處理請求，可以直接呼叫 UI 和 VTK，不需要跨執行緒 |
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

### Lua API（`geobim` 模組）

M2 已實作，完整說明在 `8-Project/GeoBim/scripts/api.lua`（編進執行檔資源，`geobim.help()` 回傳同一份內容）。分成 `action`、`view`、`layer`、`project`、`ui` 五組，另有 `version`、`help()`、`reset()`。和草案的差異：相機欄位叫 `focalPoint`；網格資訊改成 `geobim.project.grids()`；多了 `action.info`、`layer.get`、`ui.panels`、`ui.setPanelVisible`、`ui.coordinateText`、`ui.treeItems`、`ui.currentTreeItem`。`selectTreeItem` 接受完整路徑或結尾的幾段（例如 `"圖層/等值線"`），符合多個時報錯。

### 安全與限制

- 沙箱：MCP 執行的腳本移除 `os.execute`、`io`、`loadfile`、`dofile`、`require`；使用者從 Ribbon 執行的腳本**不套用沙箱**（可以讀寫檔案）。
- 逾時：用 `lua_sethook` 計算執行的指令數，超過時間（預設 5 秒）就中止，避免無窮迴圈卡住 UI。
- MCP 的 `run_lua` **共用同一個 Lua 環境**（保留上一次的變數）；`geobim.reset()` 清空環境。MCP 的環境與使用者腳本的環境分開（一個有沙箱、一個沒有）。
- MCP server 預設關閉；從 Ribbon 開關開啟，或用啟動參數 `--mcp` 直接開啟（自動化測試用）。Port 預設 `8765`，可用 `geobim.lua` 或 `--mcp-port <n>` 修改（啟動參數優先）。狀態列顯示「MCP：127.0.0.1:8765」。
- 設定檔：`geobim.lua`（與執行檔同目錄），用沙箱環境讀取，例如 `mcp = { port = 8765, autostart = false }`。檔案不存在就用預設值。

---

## 實作步驟

每一步完成後都要：建置 RelWithDebInfo 與 Release、執行並截圖、`ctest` 全部通過。

| 步驟 | 內容 | 完成條件 |
|---|---|---|
| M0 ✅ | 用 aqtinstall 加裝 Qt HttpServer、WebSockets（本機 Qt 沒有 Maintenance Tool）；`cmake/Scripting.cmake` 加入 Lua 5.4.8（`lua::lua`）、sol2 v3.5.0；`find_package(Qt6 ... Network HttpServer)`；煙霧測試 `tests/deps/` | 建置成功；`tst_lua_smoke`、`tst_httpserver_smoke` 通過。`windeployqt` 複製 `Qt6HttpServer.dll` 改到 M3 確認（GeoBim 要到 M3 才連結 HttpServer） |
| M1 ✅ | `geobim_script`（命名空間 `geobim::script`）：`LuaEngine`（Sandboxed / Trusted 兩種模式、攔截 `print`（上限 1 MB）、逾時（預設 5 秒，pcall / xpcall / coroutine 擋不住）、記憶體上限（預設 256 MB）、錯誤 traceback、`reset()` 在執行中呼叫會延後、`setInitializer` 給綁定用）；`LuaFormat`（Lua 值轉文字，只用 raw 存取，有循環 / 深度 / 項目數限制）；Qt Test `tst_luaengine`、`tst_luaformat` | `ctest` 7/7 通過（67 個測試項目）。煙霧測試 `tst_lua_smoke` 已移除 |
| M2 ✅ | `app/ScriptBindings`：`geobim.action`、`view`、`layer`、`project`、`ui`（說明 `scripts/api.lua`）；Ribbon「工具」分頁：「執行腳本」（Trusted、逾時 30 秒）、「腳本輸出」面板開關；`ScriptOutputPanel`（地圖下方，執行時自動開啟）；啟動參數 `--script <檔案>`；`ActionManager::find/ids`、`MapView::cameraState`、物件樹路徑選取、`PropertyPanel::properties`；`scripts/tests/smoke.lua`（48 項檢查）；修正屬性表關閉再開啟後第一欄寬度不更新 | `--script smoke.lua` 在 RelWithDebInfo / Release 都 48/0；`ctest` 7/7。Ribbon 按鈕需人工測試 |
| M3 ✅ | 已完成，見下一行的原計畫；實際內容：`geobim_mcp`（`McpServer` 通用工具註冊、參數用 QVariantMap，JSON 只在 `McpServer.cpp`；`McpTools`：`makeRunLuaTool`、`formatRunResult`）；協定版本 2025-06-18 / 2025-03-26 / 2024-11-05，支援批次；GET / DELETE 回 405；停止時只關閉監聽（透過 MCP 關閉也安全）、之後的請求回 503；`screenshot` 有選用參數 `target`（window / map）；MCP 用獨立的 Sandboxed `LuaEngine`；Ribbon「工具 → AI 連線 → MCP 伺服器」；狀態列顯示「MCP：127.0.0.1:port」；`app/AppConfig` 讀 `geobim.lua`（範例 `scripts/geobim.example.lua`）；`tst_mcpserver`（33 項）取代 M0 煙霧測試 | `ctest` 7/7；端到端（`--mcp --mcp-port`，PowerShell 送請求）：initialize、tools/list、`run_lua` 跑 smoke.lua 49/0、兩種截圖、透過 MCP 關閉伺服器；設定檔 autostart / port、參數優先、設定錯誤與 port 被占用都在狀態列顯示原因 |
| M3（原計畫） | `geobim_mcp`：`McpServer`（`initialize`、`notifications/initialized`、`tools/list`、`tools/call`、`ping`、檢查 `Origin`）；`run_lua`、`screenshot`；Ribbon「MCP 伺服器」開關、啟動參數 `--mcp` / `--mcp-port`、讀取 `geobim.lua`；Qt Test 用 `QNetworkAccessManager` 送請求 | `ctest` 通過：初始化、列工具、執行腳本、錯誤的 JSON、不允許的 `Origin` |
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

## 待確認項目的決定（2026-12-17）

| # | 問題 | 決定 |
|---|---|---|
| 1 | Port | 預設 `8765`，可用 `geobim.lua` 或 `--mcp-port` 修改 |
| 2 | 開啟方式 | 預設關閉；Ribbon 開關與啟動參數 `--mcp` 都可以 |
| 3 | 使用者腳本沙箱 | 不套用；只有 MCP 收到的腳本套用沙箱 |
| 4 | Lua 環境 | `run_lua` 保留變數，`geobim.reset()` 清空 |
| 5 | 設定檔格式 | Lua（`geobim.lua`） |
