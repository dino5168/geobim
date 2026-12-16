-- GeoBim Lua API（geobim 模組）
-- geobim.help() 回傳這份說明；MCP 的 run_lua 工具說明也會附上。
--
-- 執行環境
--   * 每次執行共用同一個環境，全域變數會保留；geobim.reset() 清空（這次執行結束後生效）
--   * print() 的輸出與 return 的值會回傳（回傳值用 Lua 寫法表示）
--   * 執行時間與記憶體有上限；MCP 的腳本在沙箱中執行（沒有 io、require、os.execute 等）
--   * 錯誤（例如 ID 不存在）會中止腳本，附上 stack traceback
--
-- 命令（Ribbon 上的按鈕都是命令；ID 規則 <分類>.<動作>）
geobim.action.list()                       --> { "edit.redo", "file.new", ... }（排序過）
geobim.action.info("view.top")             --> { id, text = "上視圖", enabled = true, checkable = false, checked = false }
geobim.action.trigger("view.top")          -- 等同按下按鈕；開關命令會切換狀態
geobim.action.checked("layer.contour")     --> true（只限開關命令）
geobim.action.setChecked("layer.contour", false)   -- 狀態不同時才按一下，等同使用者操作

-- 地圖視圖
geobim.view.preset("top")                  -- "top" | "front" | "side" | "iso"
geobim.view.reset()                        -- 回到預設視角（iso）
geobim.view.camera()                       --> { position = { x, y, z }, focalPoint = { x, y, z }, viewUp = { x, y, z } }

-- 圖層（id：surface、contour、scalarBar）
geobim.layer.list()                        --> { { id = "surface", name = "色彩填色", kind = "surface", grid = "測試曲面", visible = true }, ... }
geobim.layer.get("contour")                --> 同上的一筆
geobim.layer.setVisible("contour", false)  -- Ribbon 開關、地圖、屬性表會跟著改變

-- 專案資料
geobim.project.info()                      --> { name, coordinateSystem, lengthUnit, datasets = 1, grids = 1, layers = 3 }
geobim.project.datasets()                  --> { { name, source, points = 128, x = { min, max }, y = {...}, z = {...} }, ... }
geobim.project.grids()                     --> { { name, description, nx = 121, ny = 121, x = { min, max }, y = {...}, z = {...} }, ... }

-- 介面狀態（自動化測試用）
geobim.ui.panels()                         --> { "panel.objectTree", "panel.property", "panel.scriptOutput" }
geobim.ui.panelVisible("panel.property")   --> true
geobim.ui.setPanelVisible("panel.property", false)
geobim.ui.statusText()                     --> 狀態列左側的訊息，例如 "「新增」尚未實作"
geobim.ui.coordinateText()                 --> 狀態列右側的座標，例如 "X: —   Y: —   Z: —"
geobim.ui.treeItems()                      --> 物件樹所有項目的完整路徑，例如 "GeoBim 範例專案/圖層/等值線"
geobim.ui.selectTreeItem("等值線")          -- 選取物件樹項目；可用完整路徑或結尾的幾段（"圖層/等值線"），回傳完整路徑
geobim.ui.currentTreeItem()                --> 目前選取的完整路徑，沒有選取時為 nil
geobim.ui.propertyRows()                   --> 屬性表內容：{ { name = "名稱", value = "等值線" }, ... }

-- 其他
geobim.version                             --> "0.1.0"
geobim.help()                              --> 這份說明
geobim.reset()                             -- 清空 Lua 環境（全域變數）
