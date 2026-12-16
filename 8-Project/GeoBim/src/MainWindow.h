#pragma once

#include "SARibbonMainWindow.h"

#include <QStyle>

class QAction;
class QLabel;
class QModelIndex;
class QStandardItem;
class QStandardItemModel;
class MapView;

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
    void setupDocks();
    void setupRibbon();
    void setupStatusBar();

    QWidget* createObjectTree();
    QWidget* createPropertyTable();
    QStandardItem* addTreeItem(QStandardItem* parent, const QString& text, QStyle::StandardPixmap icon,
                               const QStringList& properties);
    void showProperties(const QModelIndex& index);

    QAction* createAction(const QString& text, QStyle::StandardPixmap icon);
    // 尚未實作的功能：按下時只在狀態列顯示訊息
    QAction* createPlaceholderAction(const QString& text, QStyle::StandardPixmap icon);

    ads::CDockManager* m_dockManager = nullptr;
    ads::CDockWidget* m_viewDock     = nullptr;
    ads::CDockWidget* m_treeDock     = nullptr;
    ads::CDockWidget* m_propertyDock = nullptr;

    MapView* m_mapView                  = nullptr;
    QStandardItemModel* m_treeModel     = nullptr;
    QStandardItemModel* m_propertyModel = nullptr;
    QLabel* m_coordLabel                = nullptr;
    QAction* m_saveAction               = nullptr;
};
