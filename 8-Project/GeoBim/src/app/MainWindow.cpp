#include "MainWindow.h"

#include "core/AppInfo.h"
#include "ui/ObjectTreePanel.h"
#include "ui/PropertyPanel.h"
#include "view/ContourLayer.h"
#include "view/MapView.h"
#include "view/ScalarBarLayer.h"
#include "view/SurfaceLayer.h"
#include "view/TestSurface.h"

#include <QAction>
#include <QLabel>
#include <QStatusBar>

#include "SARibbonBar.h"
#include "SARibbonCategory.h"
#include "SARibbonPanel.h"
#include "SARibbonQuickAccessBar.h"

#include <DockAreaWidget.h>
#include <DockManager.h>
#include <DockWidget.h>

namespace
{
// 地圖圖層 ID（Ribbon「地圖 → 圖層」的開關用）
const QString kSurfaceLayerId   = QStringLiteral("surface");
const QString kContourLayerId   = QStringLiteral("contour");
const QString kScalarBarLayerId = QStringLiteral("scalarBar");

constexpr int kContourIntervals = 12;
}  // namespace

MainWindow::MainWindow(QWidget* parent)
    : SARibbonMainWindow(parent)
{
    setWindowTitle(AppInfo::name());

    setupDocks();
    setupRibbon();
    setupStatusBar();
}

MainWindow::~MainWindow() = default;

// ---- 地圖圖層 -------------------------------------------------------------

void MainWindow::setupMapLayers()
{
    // 目前用測試曲面；R4 之後改由資料模型提供
    const TestSurface data = buildTestSurface();
    m_mapView->addLayer(std::make_unique<SurfaceLayer>(kSurfaceLayerId, data.surface, data.lut, data.zMin, data.zMax));
    m_mapView->addLayer(std::make_unique<ContourLayer>(kContourLayerId, data.surface, data.zMin, data.zMax, kContourIntervals));
    m_mapView->addLayer(std::make_unique<ScalarBarLayer>(kScalarBarLayerId, data.lut, "Z"));
    m_mapView->resetCamera();
}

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
    setupMapLayers();
    m_viewDock = new ads::CDockWidget(m_dockManager, QStringLiteral("地圖視圖"));
    m_viewDock->setWidget(m_mapView, ads::CDockWidget::ForceNoScrollArea);  // OpenGL 視圖不能包在捲動區裡
    m_viewDock->setFeature(ads::CDockWidget::DockWidgetClosable, false);
    m_viewDock->setFeature(ads::CDockWidget::DockWidgetMovable, false);
    m_viewDock->setFeature(ads::CDockWidget::DockWidgetFloatable, false);
    ads::CDockAreaWidget* centralArea = m_dockManager->setCentralWidget(m_viewDock);

    // 物件樹選取改變時，屬性表顯示該項目的屬性；連接之後才選取根節點，屬性表才有初始內容
    m_objectTree    = new ObjectTreePanel;
    m_propertyPanel = new PropertyPanel;
    connect(m_objectTree, &ObjectTreePanel::currentPropertiesChanged, m_propertyPanel, &PropertyPanel::setProperties);
    m_objectTree->selectRoot();

    // 左：物件樹
    m_treeDock = new ads::CDockWidget(m_dockManager, QStringLiteral("物件樹"));
    m_treeDock->setWidget(m_objectTree);
    m_dockManager->addDockWidget(ads::LeftDockWidgetArea, m_treeDock);

    // 右：屬性
    m_propertyDock = new ads::CDockWidget(m_dockManager, QStringLiteral("屬性"));
    m_propertyDock->setWidget(m_propertyPanel);
    m_dockManager->addDockWidget(ads::RightDockWidgetArea, m_propertyDock);

    // 左、中、右的初始寬度比例
    m_dockManager->setSplitterSizes(centralArea, { 260, 1000, 300 });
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
        QString layerId;
    } layers[] = {
        { QStringLiteral("色彩填色"), QStyle::SP_DesktopIcon, kSurfaceLayerId },
        { QStringLiteral("等值線"), QStyle::SP_FileDialogListView, kContourLayerId },
        { QStringLiteral("色階圖例"), QStyle::SP_FileDialogDetailedView, kScalarBarLayerId },
    };
    for (const auto& layer : layers) {
        QAction* action = createAction(layer.text, layer.icon);
        action->setCheckable(true);
        action->setChecked(true);
        const QString layerId = layer.layerId;
        connect(action, &QAction::toggled, m_mapView, [this, layerId](bool on) { m_mapView->setLayerVisible(layerId, on); });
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
