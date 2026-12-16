#pragma once

#include "SARibbonMainWindow.h"

#include <QStyle>

class QAction;
class QLabel;
class MapView;
class ObjectTreePanel;
class PropertyPanel;

namespace ads
{
class CDockManager;
class CDockWidget;
}  // namespace ads

class MainWindow : public SARibbonMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private:
    void setupMapLayers();
    void setupDocks();
    void setupRibbon();
    void setupStatusBar();

    QAction* createAction(const QString& text, QStyle::StandardPixmap icon);
    // 尚未實作的功能：按下時只在狀態列顯示訊息
    QAction* createPlaceholderAction(const QString& text, QStyle::StandardPixmap icon);

    ads::CDockManager* m_dockManager = nullptr;
    ads::CDockWidget* m_viewDock     = nullptr;
    ads::CDockWidget* m_treeDock     = nullptr;
    ads::CDockWidget* m_propertyDock = nullptr;

    MapView* m_mapView                = nullptr;
    ObjectTreePanel* m_objectTree     = nullptr;
    PropertyPanel* m_propertyPanel    = nullptr;
    QLabel* m_coordLabel              = nullptr;
    QAction* m_saveAction             = nullptr;
};
