-- 煙霧測試：檢查 geobim 模組與畫面狀態是否一致。
-- 執行方式：Ribbon「工具 → 執行腳本」，或 GeoBim.exe --script scripts/tests/smoke.lua
-- 結束時會把畫面還原成初始狀態（iso 視角、三個圖層顯示、面板開啟、選取專案）。

local passed, failed = 0, 0

local function check(name, ok, detail)
  if ok then
    passed = passed + 1
    print("OK    " .. name)
  else
    failed = failed + 1
    print("FAIL  " .. name .. (detail ~= nil and ("：" .. tostring(detail)) or ""))
  end
end

local function contains(list, value)
  for _, v in ipairs(list) do
    if v == value then return true end
  end
  return false
end

local function property(name)
  for _, row in ipairs(geobim.ui.propertyRows()) do
    if row.name == name then return row.value end
  end
  return nil
end

local function near(a, b) return math.abs(a - b) < 1e-6 end

-- ---- 命令 ------------------------------------------------------------------
local ids = geobim.action.list()
for _, id in ipairs({ "file.new", "file.open", "file.save", "edit.undo", "edit.redo",
                      "view.reset", "view.top", "view.front", "view.side",
                      "panel.objectTree", "panel.property", "panel.scriptOutput",
                      "data.importPoints", "data.importIfc", "grid.create", "grid.settings",
                      "layer.surface", "layer.contour", "layer.scalarBar", "script.run", "mcp.server" }) do
  check("命令存在 " .. id, contains(ids, id))
end
check("命令數量", #ids == 21, #ids)
check("命令文字", geobim.action.info("view.top").text == "上視圖", geobim.action.info("view.top").text)

-- 尚未實作的命令：狀態列顯示「尚未實作」
for id, text in pairs({ ["file.new"] = "新增", ["data.importIfc"] = "匯入 IFC", ["edit.undo"] = "復原" }) do
  geobim.action.trigger(id)
  check("尚未實作 " .. id, geobim.ui.statusText() == "「" .. text .. "」尚未實作", geobim.ui.statusText())
end

-- ---- 視角 ------------------------------------------------------------------
local function direction()
  local c = geobim.view.camera()
  return c.position[1] - c.focalPoint[1], c.position[2] - c.focalPoint[2], c.position[3] - c.focalPoint[3]
end

geobim.action.trigger("view.top")
local x, y, z = direction()
check("上視圖：從 +Z 往下看", near(x, 0) and near(y, 0) and z > 0)

geobim.action.trigger("view.front")
x, y, z = direction()
check("前視圖：從 -Y 看", near(x, 0) and y < 0 and near(z, 0))

geobim.action.trigger("view.side")
x, y, z = direction()
check("側視圖：從 +X 看", x > 0 and near(y, 0) and near(z, 0))

geobim.view.preset("top")
x, y, z = direction()
check("view.preset('top')", near(x, 0) and near(y, 0) and z > 0)

geobim.action.trigger("view.reset")
x, y, z = direction()
check("重設視角：iso", x > 0 and y < 0 and z > 0)

-- ---- 圖層 ------------------------------------------------------------------
check("三個圖層", #geobim.layer.list() == 3)

geobim.ui.selectTreeItem("圖層/等值線")
check("選取等值線後屬性表顯示等值線", property("名稱") == "等值線", property("名稱"))
check("等值線初始顯示", property("顯示") == "是")

geobim.action.setChecked("layer.contour", false)
check("Ribbon 關閉等值線 → 資料模型", geobim.layer.get("contour").visible == false)
check("Ribbon 關閉等值線 → 屬性表", property("顯示") == "否", property("顯示"))

geobim.layer.setVisible("contour", true)
check("資料模型開啟等值線 → Ribbon 開關", geobim.action.checked("layer.contour") == true)
check("資料模型開啟等值線 → 屬性表", property("顯示") == "是", property("顯示"))

for _, id in ipairs({ "surface", "contour", "scalarBar" }) do
  local action = "layer." .. id
  geobim.action.setChecked(action, false)
  local off = geobim.layer.get(id).visible == false
  geobim.action.setChecked(action, true)
  check("圖層開關可關閉再開啟 " .. id, off and geobim.layer.get(id).visible)
end

-- ---- 物件樹與屬性表 ----------------------------------------------------------
geobim.ui.selectTreeItem("測試曲面")
check("測試曲面屬性", property("網格大小") == "121 × 121", property("網格大小"))
geobim.ui.selectTreeItem("鑽孔點")
check("鑽孔點屬性", property("點數") == "128", property("點數"))

local okAmbiguous, err = pcall(geobim.ui.selectTreeItem, "不存在的項目")
check("選取不存在的項目會報錯", not okAmbiguous and tostring(err):find("物件樹沒有") ~= nil, err)

-- ---- 面板 ------------------------------------------------------------------
for _, id in ipairs({ "panel.objectTree", "panel.property" }) do
  geobim.ui.setPanelVisible(id, false)
  local hidden = not geobim.ui.panelVisible(id) and geobim.action.checked(id) == false
  geobim.action.trigger(id)   -- 從 Ribbon 重新開啟
  check("面板可關閉再從 Ribbon 開啟 " .. id, hidden and geobim.ui.panelVisible(id))
end

-- ---- 專案資料 --------------------------------------------------------------
local info = geobim.project.info()
check("專案資訊", info.datasets == 1 and info.grids == 1 and info.layers == 3)
local grid = geobim.project.grids()[1]
check("網格大小", grid.nx == 121 and grid.ny == 121)
check("網格範圍", grid.x.min == -6 and grid.x.max == 6)

-- ---- 還原 ------------------------------------------------------------------
geobim.ui.selectTreeItem(geobim.ui.treeItems()[1])
geobim.view.reset()

print(string.format("\n通過 %d，失敗 %d", passed, failed))
return { passed = passed, failed = failed }
