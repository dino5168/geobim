#pragma once

#include "SARibbonMainWindow.h"

#include <memory>

class QLabel;
class ActionManager;
class MapView;
class ObjectTreePanel;
class PropertyPanel;
class ScriptOutputPanel;

namespace geobim
{
class Project;
namespace script
{
class LuaEngine;
}
}  // namespace geobim

namespace ads
{
class CDockManager;
class CDockWidget;
}  // namespace ads

// 主視窗：只負責把各層組裝起來（專案、面板、圖層、命令、Ribbon、狀態列）
class MainWindow : public SARibbonMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    // 執行 Lua 腳本檔（不套用沙箱），結果顯示在「腳本輸出」面板
    void runScriptFile(const QString& path);

private:
    void setupMapLayers();
    void setupDocks();
    void setupActions();
    void setupStatusBar();
    void setupScripting();
    void chooseAndRunScript();

    // 注意：成員會在 QWidget 刪除子元件（面板）之前解構，參照專案的面板要能處理專案已不存在
    std::unique_ptr<geobim::Project> m_project;
    // 使用者腳本的 Lua 環境（Trusted）。宣告在專案之後：先解構，綁定不會留下指向已刪除物件的指標
    std::unique_ptr<geobim::script::LuaEngine> m_scriptEngine;
    QString m_lastScriptDir;

    ads::CDockManager* m_dockManager = nullptr;
    ads::CDockWidget* m_viewDock     = nullptr;
    ads::CDockWidget* m_treeDock     = nullptr;
    ads::CDockWidget* m_propertyDock = nullptr;
    ads::CDockWidget* m_scriptDock   = nullptr;

    ActionManager* m_actions          = nullptr;
    MapView* m_mapView                = nullptr;
    ObjectTreePanel* m_objectTree     = nullptr;
    PropertyPanel* m_propertyPanel    = nullptr;
    ScriptOutputPanel* m_scriptOutput = nullptr;
    QLabel* m_coordLabel              = nullptr;
};
