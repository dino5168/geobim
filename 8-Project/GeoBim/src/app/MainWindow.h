#pragma once

#include "SARibbonMainWindow.h"

class QLabel;
class ActionManager;
class MapView;
class ObjectTreePanel;
class PropertyPanel;

namespace ads
{
class CDockManager;
class CDockWidget;
}  // namespace ads

// 主視窗：只負責把各層組裝起來（面板、圖層、命令、Ribbon、狀態列）
class MainWindow : public SARibbonMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private:
    void setupMapLayers();
    void setupDocks();
    void setupActions();
    void setupStatusBar();

    ads::CDockManager* m_dockManager = nullptr;
    ads::CDockWidget* m_viewDock     = nullptr;
    ads::CDockWidget* m_treeDock     = nullptr;
    ads::CDockWidget* m_propertyDock = nullptr;

    ActionManager* m_actions          = nullptr;
    MapView* m_mapView                = nullptr;
    ObjectTreePanel* m_objectTree     = nullptr;
    PropertyPanel* m_propertyPanel    = nullptr;
    QLabel* m_coordLabel              = nullptr;
};
