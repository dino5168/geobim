#include "ScriptBindings.h"

#include "core/AppInfo.h"
#include "core/Project.h"
#include "script/LuaEngine.h"
#include "ui/ActionManager.h"
#include "ui/ObjectTreePanel.h"
#include "ui/PropertyPanel.h"
#include "view/MapView.h"

#include <sol/sol.hpp>

#include <QAction>
#include <QFile>
#include <QLabel>
#include <QStatusBar>

#include <DockWidget.h>

#include <stdexcept>
#include <string>

namespace
{
using geobim::script::LuaEngine;

// Qt 6 的 toStdString / fromStdString 都是 UTF-8
std::string str(const QString& s)
{
    return s.toStdString();
}

QString qstr(const std::string& s)
{
    return QString::fromStdString(s);
}

// 丟出 C++ 例外，sol2 會轉成 Lua 錯誤
[[noreturn]] void fail(const QString& message)
{
    throw std::runtime_error(message.toStdString());
}

sol::table vec3(sol::state_view& lua, const std::array<double, 3>& v)
{
    return lua.create_table_with(1, v[0], 2, v[1], 3, v[2]);
}

sol::table range(sol::state_view& lua, geobim::Range r)
{
    return lua.create_table_with("min", r.min, "max", r.max);
}

template <typename List>
sol::table array(sol::state_view& lua, const List& items)
{
    sol::table t = lua.create_table(static_cast<int>(items.size()), 0);
    int i = 1;
    for (const auto& item : items) {
        t[i++] = str(item);
    }
    return t;
}

QString layerKindId(geobim::LayerKind kind)
{
    switch (kind) {
    case geobim::LayerKind::Surface:   return QStringLiteral("surface");
    case geobim::LayerKind::Contour:   return QStringLiteral("contour");
    case geobim::LayerKind::ScalarBar: return QStringLiteral("scalarBar");
    }
    return {};
}

sol::table layerTable(sol::state_view& lua, const geobim::Layer& layer)
{
    return lua.create_table_with("id", str(layer.id()), "name", str(layer.name()), "kind",
                                 str(layerKindId(layer.kind())), "grid", str(layer.gridName()), "visible",
                                 layer.isVisible());
}

QAction* requireAction(const ScriptContext& c, const std::string& id)
{
    QAction* action = c.actions->find(qstr(id));
    if (!action) {
        fail(QStringLiteral("找不到命令「%1」，可用 geobim.action.list() 查詢").arg(qstr(id)));
    }
    return action;
}

QAction* requireToggle(const ScriptContext& c, const std::string& id)
{
    QAction* action = requireAction(c, id);
    if (!action->isCheckable()) {
        fail(QStringLiteral("命令「%1」不是開關").arg(qstr(id)));
    }
    return action;
}

ads::CDockWidget* requirePanel(const ScriptContext& c, const std::string& id)
{
    ads::CDockWidget* dock = c.panels.value(qstr(id));
    if (!dock) {
        fail(QStringLiteral("找不到面板「%1」，可用 geobim.ui.panels() 查詢").arg(qstr(id)));
    }
    return dock;
}

const geobim::Layer& requireLayer(const ScriptContext& c, const std::string& id)
{
    const geobim::Layer* layer = c.project->findLayer(qstr(id));
    if (!layer) {
        fail(QStringLiteral("找不到圖層「%1」，可用 geobim.layer.list() 查詢").arg(qstr(id)));
    }
    return *layer;
}

// ---- geobim.action --------------------------------------------------------

sol::table bindAction(sol::state& lua, const ScriptContext& c)
{
    sol::table t = lua.create_table();
    t.set_function("list", [c](sol::this_state s) {
        sol::state_view lua(s);
        return array(lua, c.actions->ids());
    });
    t.set_function("info", [c](const std::string& id, sol::this_state s) {
        sol::state_view lua(s);
        QAction* a = requireAction(c, id);
        return lua.create_table_with("id", id, "text", str(a->text()), "enabled", a->isEnabled(), "checkable",
                                     a->isCheckable(), "checked", a->isChecked());
    });
    t.set_function("trigger", [c](const std::string& id) {
        QAction* a = requireAction(c, id);
        if (!a->isEnabled()) {
            fail(QStringLiteral("命令「%1」目前無法使用").arg(qstr(id)));
        }
        a->trigger();
    });
    t.set_function("checked", [c](const std::string& id) { return requireToggle(c, id)->isChecked(); });
    t.set_function("setChecked", [c](const std::string& id, bool on) {
        QAction* a = requireToggle(c, id);
        // 用 trigger 而不是 setChecked：等同使用者按一下（Dock 的 toggleViewAction 只監聽 triggered）
        if (a->isChecked() != on) {
            a->trigger();
        }
    });
    return t;
}

// ---- geobim.view ----------------------------------------------------------

sol::table bindView(sol::state& lua, const ScriptContext& c)
{
    sol::table t = lua.create_table();
    t.set_function("preset", [c](const std::string& name) {
        static const QHash<QString, MapView::ViewPreset> presets = {
            { QStringLiteral("top"), MapView::ViewPreset::Top },
            { QStringLiteral("front"), MapView::ViewPreset::Front },
            { QStringLiteral("side"), MapView::ViewPreset::Side },
            { QStringLiteral("iso"), MapView::ViewPreset::Iso },
        };
        const auto it = presets.find(qstr(name));
        if (it == presets.end()) {
            fail(QStringLiteral("未知的視角「%1」，可用 top、front、side、iso").arg(qstr(name)));
        }
        c.mapView->setViewPreset(*it);
    });
    t.set_function("reset", [c] { c.mapView->resetCamera(); });
    t.set_function("camera", [c](sol::this_state s) {
        sol::state_view lua(s);
        const MapView::CameraState cam = c.mapView->cameraState();
        return lua.create_table_with("position", vec3(lua, cam.position), "focalPoint", vec3(lua, cam.focalPoint),
                                     "viewUp", vec3(lua, cam.viewUp));
    });
    return t;
}

// ---- geobim.layer ---------------------------------------------------------

sol::table bindLayer(sol::state& lua, const ScriptContext& c)
{
    sol::table t = lua.create_table();
    t.set_function("list", [c](sol::this_state s) {
        sol::state_view lua(s);
        sol::table list = lua.create_table();
        for (int i = 0; i < c.project->layerCount(); ++i) {
            list[i + 1] = layerTable(lua, c.project->layer(i));
        }
        return list;
    });
    t.set_function("get", [c](const std::string& id, sol::this_state s) {
        sol::state_view lua(s);
        return layerTable(lua, requireLayer(c, id));
    });
    t.set_function("setVisible", [c](const std::string& id, bool visible) {
        requireLayer(c, id);
        c.project->setLayerVisible(qstr(id), visible);
    });
    return t;
}

// ---- geobim.project -------------------------------------------------------

sol::table bindProject(sol::state& lua, const ScriptContext& c)
{
    sol::table t = lua.create_table();
    t.set_function("info", [c](sol::this_state s) {
        sol::state_view lua(s);
        const geobim::Project& p = *c.project;
        return lua.create_table_with("name", str(p.name()), "coordinateSystem", str(p.coordinateSystem()),
                                     "lengthUnit", str(p.lengthUnit()), "datasets", p.datasetCount(), "grids",
                                     p.gridCount(), "layers", p.layerCount());
    });
    t.set_function("datasets", [c](sol::this_state s) {
        sol::state_view lua(s);
        sol::table list = lua.create_table();
        for (int i = 0; i < c.project->datasetCount(); ++i) {
            const geobim::Dataset& d = c.project->dataset(i);
            list[i + 1] = lua.create_table_with("name", str(d.name()), "source", str(d.source()), "points",
                                                d.pointCount(), "x", range(lua, d.xRange()), "y",
                                                range(lua, d.yRange()), "z", range(lua, d.zRange()));
        }
        return list;
    });
    t.set_function("grids", [c](sol::this_state s) {
        sol::state_view lua(s);
        sol::table list = lua.create_table();
        for (int i = 0; i < c.project->gridCount(); ++i) {
            const geobim::Grid& g = c.project->grid(i);
            list[i + 1] = lua.create_table_with("name", str(g.name()), "description", str(g.description()), "nx",
                                                g.nx(), "ny", g.ny(), "x", range(lua, g.xRange()), "y",
                                                range(lua, g.yRange()), "z", range(lua, g.zRange()));
        }
        return list;
    });
    return t;
}

// ---- geobim.ui ------------------------------------------------------------

sol::table bindUi(sol::state& lua, const ScriptContext& c)
{
    sol::table t = lua.create_table();
    t.set_function("panels", [c](sol::this_state s) {
        sol::state_view lua(s);
        QStringList ids = c.panels.keys();
        ids.sort();
        return array(lua, ids);
    });
    t.set_function("panelVisible", [c](const std::string& id) { return !requirePanel(c, id)->isClosed(); });
    t.set_function("setPanelVisible",
                   [c](const std::string& id, bool visible) { requirePanel(c, id)->toggleView(visible); });
    t.set_function("statusText", [c] { return str(c.statusBar->currentMessage()); });
    t.set_function("coordinateText", [c] { return str(c.coordLabel->text()); });
    t.set_function("treeItems", [c](sol::this_state s) {
        sol::state_view lua(s);
        return array(lua, c.objectTree->itemPaths());
    });
    t.set_function("selectTreeItem", [c](const std::string& path) {
        const QStringList matches = c.objectTree->findPaths(qstr(path));
        if (matches.isEmpty()) {
            fail(QStringLiteral("物件樹沒有「%1」，可用 geobim.ui.treeItems() 查詢").arg(qstr(path)));
        }
        if (matches.size() > 1) {
            fail(QStringLiteral("「%1」符合多個項目，請用較完整的路徑：%2")
                     .arg(qstr(path), matches.join(QStringLiteral("、"))));
        }
        c.objectTree->selectPath(matches.first());
        return str(matches.first());
    });
    t.set_function("currentTreeItem", [c](sol::this_state s) -> sol::object {
        const QString path = c.objectTree->currentPath();
        if (path.isEmpty()) {
            return sol::make_object(s, sol::lua_nil);
        }
        return sol::make_object(s, str(path));
    });
    t.set_function("propertyRows", [c](sol::this_state s) {
        sol::state_view lua(s);
        sol::table rows = lua.create_table();
        int i = 1;
        for (const geobim::Property& p : c.propertyPanel->properties()) {
            rows[i++] = lua.create_table_with("name", str(p.name), "value", str(p.value));
        }
        return rows;
    });
    return t;
}

void bind(sol::state& lua, LuaEngine& engine, const ScriptContext& c)
{
    sol::table g = lua.create_named_table("geobim");
    g["version"] = str(AppInfo::version());
    g.set_function("help", [] { return str(ScriptBindings::apiReference()); });
    g.set_function("reset", [&engine] { engine.reset(); });
    g["action"]  = bindAction(lua, c);
    g["view"]    = bindView(lua, c);
    g["layer"]   = bindLayer(lua, c);
    g["project"] = bindProject(lua, c);
    g["ui"]      = bindUi(lua, c);
}
}  // namespace

void ScriptBindings::install(LuaEngine& engine, const ScriptContext& context)
{
    engine.setInitializer([&engine, context](sol::state& lua) { bind(lua, engine, context); });
}

QString ScriptBindings::apiReference()
{
    QFile file(QStringLiteral(":/scripts/api.lua"));
    if (!file.open(QIODevice::ReadOnly)) {
        return QStringLiteral("（找不到 API 說明）");
    }
    return QString::fromUtf8(file.readAll());
}
