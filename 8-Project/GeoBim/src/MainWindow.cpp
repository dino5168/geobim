#include "MainWindow.h"

#include "MapView.h"

#include <QAction>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QStandardItemModel>
#include <QStatusBar>
#include <QTableView>
#include <QTreeView>

#include "SARibbonBar.h"
#include "SARibbonCategory.h"
#include "SARibbonPanel.h"
#include "SARibbonQuickAccessBar.h"

#include <DockAreaWidget.h>
#include <DockManager.h>
#include <DockWidget.h>

namespace
{
// 物件樹每個項目的屬性存在 item data，格式為 [名稱1, 值1, 名稱2, 值2, ...]
constexpr int kPropertiesRole = Qt::UserRole + 1;
}  // namespace

MainWindow::MainWindow(QWidget* parent)
    : SARibbonMainWindow(parent)
{
    setWindowTitle(QStringLiteral("GeoBim"));

    setupDocks();
    setupRibbon();
    setupStatusBar();
}

MainWindow::~MainWindow() = default;

// ---- 停靠面板 -------------------------------------------------------------

void MainWindow::setupDocks()
{
    // 設定必須在建立 CDockManager 之前
    ads::CDockManager::setConfigFlag(ads::CDockManager::OpaqueSplitterResize, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::DockAreaHasUndockButton, false);

    // 傳入 QMainWindow 時，CDockManager 會自動成為主視窗的 central widget
    m_dockManager = new ads::CDockManager(this);

    // 中央：VTK 地圖視圖（不能被關閉、移動或浮動）
    m_mapView  = new MapView;
    m_viewDock = new ads::CDockWidget(m_dockManager, QStringLiteral("地圖視圖"));
    m_viewDock->setWidget(m_mapView, ads::CDockWidget::ForceNoScrollArea);  // OpenGL 視圖不能包在捲動區裡
    m_viewDock->setFeature(ads::CDockWidget::DockWidgetClosable, false);
    m_viewDock->setFeature(ads::CDockWidget::DockWidgetMovable, false);
    m_viewDock->setFeature(ads::CDockWidget::DockWidgetFloatable, false);
    ads::CDockAreaWidget* centralArea = m_dockManager->setCentralWidget(m_viewDock);

    // 屬性表要先建立：物件樹建好時會選取根節點，並立刻把屬性填進屬性表
    QWidget* propertyTable = createPropertyTable();
    QWidget* objectTree    = createObjectTree();

    // 左：物件樹
    m_treeDock = new ads::CDockWidget(m_dockManager, QStringLiteral("物件樹"));
    m_treeDock->setWidget(objectTree);
    m_dockManager->addDockWidget(ads::LeftDockWidgetArea, m_treeDock);

    // 右：屬性
    m_propertyDock = new ads::CDockWidget(m_dockManager, QStringLiteral("屬性"));
    m_propertyDock->setWidget(propertyTable);
    m_dockManager->addDockWidget(ads::RightDockWidgetArea, m_propertyDock);

    // 左、中、右的初始寬度比例
    m_dockManager->setSplitterSizes(centralArea, { 260, 1000, 300 });
}

QWidget* MainWindow::createObjectTree()
{
    m_treeModel = new QStandardItemModel(this);
    QStandardItem* root = m_treeModel->invisibleRootItem();

    // 假資料：之後由實際的專案資料取代
    QStandardItem* project = addTreeItem(root, QStringLiteral("GeoBim 範例專案"), QStyle::SP_DirHomeIcon,
        { QStringLiteral("名稱"), QStringLiteral("GeoBim 範例專案"),
          QStringLiteral("座標系統"), QStringLiteral("TWD97 / TM2（假資料）"),
          QStringLiteral("長度單位"), QStringLiteral("公尺") });

    QStandardItem* data = addTreeItem(project, QStringLiteral("資料"), QStyle::SP_DirIcon,
        { QStringLiteral("類型"), QStringLiteral("資料夾"), QStringLiteral("項目數"), QStringLiteral("1") });
    addTreeItem(data, QStringLiteral("鑽孔點.csv"), QStyle::SP_FileIcon,
        { QStringLiteral("類型"), QStringLiteral("點資料（假資料）"),
          QStringLiteral("點數"), QStringLiteral("128"),
          QStringLiteral("欄位"), QStringLiteral("X, Y, Z") });

    QStandardItem* grids = addTreeItem(project, QStringLiteral("網格"), QStyle::SP_DirIcon,
        { QStringLiteral("類型"), QStringLiteral("資料夾"), QStringLiteral("項目數"), QStringLiteral("1") });
    addTreeItem(grids, QStringLiteral("測試曲面"), QStyle::SP_FileDialogContentsView,
        { QStringLiteral("類型"), QStringLiteral("規則網格"),
          QStringLiteral("網格大小"), QStringLiteral("121 × 121"),
          QStringLiteral("X 範圍"), QStringLiteral("-6 ~ 6"),
          QStringLiteral("Y 範圍"), QStringLiteral("-6 ~ 6"),
          QStringLiteral("Z 範圍"), QStringLiteral("-1.2 ~ 1.2"),
          QStringLiteral("公式"), QStringLiteral("z = 1.2 · sin(x) · cos(y)") });

    QStandardItem* layers = addTreeItem(project, QStringLiteral("圖層"), QStyle::SP_DirIcon,
        { QStringLiteral("類型"), QStringLiteral("資料夾"), QStringLiteral("項目數"), QStringLiteral("3") });
    for (const QString& name : { QStringLiteral("色彩填色"), QStringLiteral("等值線"), QStringLiteral("色階圖例") }) {
        addTreeItem(layers, name, QStyle::SP_FileDialogListView,
            { QStringLiteral("類型"), QStringLiteral("圖層"),
              QStringLiteral("來源"), QStringLiteral("測試曲面"),
              QStringLiteral("顯示切換"), QStringLiteral("Ribbon「地圖」分頁") });
    }

    auto* tree = new QTreeView;
    tree->setModel(m_treeModel);
    tree->setHeaderHidden(true);
    tree->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tree->expandAll();

    connect(tree->selectionModel(), &QItemSelectionModel::currentChanged, this,
            [this](const QModelIndex& current) { showProperties(current); });
    tree->setCurrentIndex(project->index());

    return tree;
}

QStandardItem* MainWindow::addTreeItem(QStandardItem* parent, const QString& text, QStyle::StandardPixmap icon,
                                       const QStringList& properties)
{
    auto* item = new QStandardItem(style()->standardIcon(icon), text);
    item->setData(properties, kPropertiesRole);
    parent->appendRow(item);
    return item;
}

QWidget* MainWindow::createPropertyTable()
{
    m_propertyModel = new QStandardItemModel(0, 2, this);
    m_propertyModel->setHorizontalHeaderLabels({ QStringLiteral("屬性"), QStringLiteral("值") });

    auto* table = new QTableView;
    table->setModel(m_propertyModel);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setStretchLastSection(true);
    return table;
}

void MainWindow::showProperties(const QModelIndex& index)
{
    m_propertyModel->removeRows(0, m_propertyModel->rowCount());

    const QStringList properties = index.data(kPropertiesRole).toStringList();
    for (qsizetype i = 0; i + 1 < properties.size(); i += 2) {
        m_propertyModel->appendRow({ new QStandardItem(properties[i]), new QStandardItem(properties[i + 1]) });
    }
}

// ---- Ribbon --------------------------------------------------------------

QAction* MainWindow::createAction(const QString& text, QStyle::StandardPixmap icon)
{
    return new QAction(style()->standardIcon(icon), text, this);
}

QAction* MainWindow::createPlaceholderAction(const QString& text, QStyle::StandardPixmap icon)
{
    QAction* action = createAction(text, icon);
    connect(action, &QAction::triggered, this,
            [this, text] { statusBar()->showMessage(QStringLiteral("「%1」尚未實作").arg(text), 3000); });
    return action;
}

void MainWindow::setupRibbon()
{
    SARibbonBar* ribbon = ribbonBar();

    // ---- 首頁 ----
    SARibbonCategory* home = ribbon->addCategoryPage(QStringLiteral("首頁"));

    SARibbonPanel* filePanel = home->addPanel(QStringLiteral("檔案"));
    filePanel->addLargeAction(createPlaceholderAction(QStringLiteral("新增"), QStyle::SP_FileIcon));
    filePanel->addLargeAction(createPlaceholderAction(QStringLiteral("開啟"), QStyle::SP_DialogOpenButton));
    m_saveAction = createPlaceholderAction(QStringLiteral("儲存"), QStyle::SP_DialogSaveButton);
    filePanel->addLargeAction(m_saveAction);

    SARibbonPanel* viewPanel = home->addPanel(QStringLiteral("檢視"));
    QAction* resetView = createAction(QStringLiteral("重設視角"), QStyle::SP_BrowserReload);
    connect(resetView, &QAction::triggered, m_mapView, &MapView::resetCamera);
    viewPanel->addLargeAction(resetView);

    const struct
    {
        QString text;
        QStyle::StandardPixmap icon;
        MapView::ViewPreset preset;
    } presets[] = {
        { QStringLiteral("上視圖"), QStyle::SP_ArrowDown, MapView::ViewPreset::Top },
        { QStringLiteral("前視圖"), QStyle::SP_ArrowUp, MapView::ViewPreset::Front },
        { QStringLiteral("側視圖"), QStyle::SP_ArrowLeft, MapView::ViewPreset::Side },
    };
    for (const auto& p : presets) {
        QAction* action = createAction(p.text, p.icon);
        const MapView::ViewPreset preset = p.preset;
        connect(action, &QAction::triggered, m_mapView, [this, preset] { m_mapView->setViewPreset(preset); });
        viewPanel->addSmallAction(action);
    }

    // 關閉的面板可以從這裡重新開啟
    QAction* toggleTree = m_treeDock->toggleViewAction();
    toggleTree->setIcon(style()->standardIcon(QStyle::SP_FileDialogDetailedView));
    viewPanel->addMediumAction(toggleTree);
    QAction* toggleProperty = m_propertyDock->toggleViewAction();
    toggleProperty->setIcon(style()->standardIcon(QStyle::SP_FileDialogInfoView));
    viewPanel->addMediumAction(toggleProperty);

    // ---- 資料 ----
    SARibbonCategory* data = ribbon->addCategoryPage(QStringLiteral("資料"));
    SARibbonPanel* importPanel = data->addPanel(QStringLiteral("匯入"));
    importPanel->addLargeAction(createPlaceholderAction(QStringLiteral("匯入點資料"), QStyle::SP_FileDialogDetailedView));
    importPanel->addLargeAction(createPlaceholderAction(QStringLiteral("匯入 IFC"), QStyle::SP_DirOpenIcon));

    // ---- 網格化 ----
    SARibbonCategory* gridding = ribbon->addCategoryPage(QStringLiteral("網格化"));
    SARibbonPanel* gridPanel = gridding->addPanel(QStringLiteral("網格化"));
    gridPanel->addLargeAction(createPlaceholderAction(QStringLiteral("建立網格"), QStyle::SP_FileDialogContentsView));
    gridPanel->addLargeAction(createPlaceholderAction(QStringLiteral("網格設定"), QStyle::SP_FileDialogInfoView));

    // ---- 地圖 ----
    SARibbonCategory* map = ribbon->addCategoryPage(QStringLiteral("地圖"));
    SARibbonPanel* layerPanel = map->addPanel(QStringLiteral("圖層"));

    const struct
    {
        QString text;
        QStyle::StandardPixmap icon;
        void (MapView::*setter)(bool);
    } layers[] = {
        { QStringLiteral("色彩填色"), QStyle::SP_DesktopIcon, &MapView::setColorFillVisible },
        { QStringLiteral("等值線"), QStyle::SP_FileDialogListView, &MapView::setContoursVisible },
        { QStringLiteral("色階圖例"), QStyle::SP_FileDialogDetailedView, &MapView::setScalarBarVisible },
    };
    for (const auto& layer : layers) {
        QAction* action = createAction(layer.text, layer.icon);
        action->setCheckable(true);
        action->setChecked(true);
        connect(action, &QAction::toggled, m_mapView, layer.setter);
        layerPanel->addLargeAction(action);
    }

    // ---- 快速存取工具列（標題列左側）----
    SARibbonQuickAccessBar* quickAccess = ribbon->quickAccessBar();
    quickAccess->addAction(m_saveAction);
    quickAccess->addAction(createPlaceholderAction(QStringLiteral("復原"), QStyle::SP_ArrowBack));
    quickAccess->addAction(createPlaceholderAction(QStringLiteral("重做"), QStyle::SP_ArrowForward));
}

// ---- 狀態列 --------------------------------------------------------------

void MainWindow::setupStatusBar()
{
    m_coordLabel = new QLabel(QStringLiteral("X: —   Y: —   Z: —"));
    m_coordLabel->setMinimumWidth(320);
    statusBar()->addPermanentWidget(m_coordLabel);
    statusBar()->showMessage(QStringLiteral("就緒"));

    connect(m_mapView, &MapView::cursorWorldPositionChanged, this, [this](double x, double y, double z) {
        m_coordLabel->setText(QStringLiteral("X: %1   Y: %2   Z: %3")
                                  .arg(x, 0, 'f', 3)
                                  .arg(y, 0, 'f', 3)
                                  .arg(z, 0, 'f', 3));
    });
    connect(m_mapView, &MapView::cursorLeftSurface, this,
            [this] { m_coordLabel->setText(QStringLiteral("X: —   Y: —   Z: —")); });
}
