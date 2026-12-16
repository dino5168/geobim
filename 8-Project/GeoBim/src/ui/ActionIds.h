#pragma once

// 所有命令（按鈕）的 ID。ActionManager 用它註冊與查詢 QAction，RibbonBuilder 用它排版。
// 命名規則：<分類>.<動作>
namespace ActionId
{
// 檔案
inline constexpr char FileNew[]  = "file.new";
inline constexpr char FileOpen[] = "file.open";
inline constexpr char FileSave[] = "file.save";

// 編輯
inline constexpr char EditUndo[] = "edit.undo";
inline constexpr char EditRedo[] = "edit.redo";

// 檢視：相機
inline constexpr char ViewReset[] = "view.reset";
inline constexpr char ViewTop[]   = "view.top";
inline constexpr char ViewFront[] = "view.front";
inline constexpr char ViewSide[]  = "view.side";

// 檢視：面板開關
inline constexpr char PanelObjectTree[] = "panel.objectTree";
inline constexpr char PanelProperty[]   = "panel.property";
inline constexpr char PanelScriptOutput[] = "panel.scriptOutput";

// 工具：腳本、MCP 伺服器
inline constexpr char ScriptRun[] = "script.run";
inline constexpr char McpServer[] = "mcp.server";

// 資料
inline constexpr char DataImportPoints[] = "data.importPoints";
inline constexpr char DataImportIfc[]    = "data.importIfc";

// 網格化
inline constexpr char GridCreate[]   = "grid.create";
inline constexpr char GridSettings[] = "grid.settings";

// 地圖：圖層開關
inline constexpr char LayerSurface[]   = "layer.surface";
inline constexpr char LayerContour[]   = "layer.contour";
inline constexpr char LayerScalarBar[] = "layer.scalarBar";
}  // namespace ActionId
