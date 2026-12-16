#pragma once

#include <QHash>
#include <QString>

class ActionManager;
class MapView;
class ObjectTreePanel;
class PropertyPanel;
class QLabel;
class QStatusBar;

namespace ads
{
class CDockWidget;
}

namespace geobim
{
class Project;
namespace script
{
class LuaEngine;
}
}  // namespace geobim

// 腳本可以操作的物件。指標由 MainWindow 擁有，必須比 LuaEngine 活得久
struct ScriptContext
{
    geobim::Project* project       = nullptr;
    ActionManager* actions         = nullptr;
    MapView* mapView               = nullptr;
    ObjectTreePanel* objectTree    = nullptr;
    PropertyPanel* propertyPanel   = nullptr;
    QStatusBar* statusBar          = nullptr;
    QLabel* coordLabel             = nullptr;
    QHash<QString, ads::CDockWidget*> panels;   // 面板 ID（與 ActionId 相同，例如 "panel.property"）→ Dock
};

// 把 GeoBim 的功能註冊成 Lua 的 geobim 模組。API 說明見 scripts/api.lua
namespace ScriptBindings
{
// 註冊到 engine；engine reset 後會自動重新註冊
void install(geobim::script::LuaEngine& engine, const ScriptContext& context);

// API 說明文字（scripts/api.lua，編進執行檔的資源）
QString apiReference();
}  // namespace ScriptBindings
