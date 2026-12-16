#include "MainWindow.h"

#include "core/AppInfo.h"
#include "ui/ActionIds.h"
#include "ui/ActionManager.h"
#include "ui/ObjectTreePanel.h"
#include "ui/PropertyPanel.h"
#include "ui/RibbonBuilder.h"
#include "view/ContourLayer.h"
#include "view/MapView.h"
#include "view/ScalarBarLayer.h"
#include "view/SurfaceLayer.h"
#include "view/TestSurface.h"

#include <QAction>
#include <QLabel>
#include <QStatusBar>

#include <DockAreaWidget.h>
#include <DockManager.h>
#include <DockWidget.h>

namespace
{
// 地圖圖層 ID（「地圖 → 圖層」的開關命令用）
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
    setupActions();
    RibbonBuilder(ribbonBar(), *m_actions).build();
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

// ---- 命令 ----------------------------------------------------------------
// 所有命令集中在這裡註冊；排版（放在哪個分頁、哪個面板）由 RibbonBuilder 負責

void MainWindow::setupActions()
{
    m_actions = new ActionManager(this);
    connect(m_actions, &ActionManager::placeholderTriggered, this,
            [this](const QString& text) { statusBar()->showMessage(QStringLiteral("「%1」尚未實作").arg(text), 3000); });

    // 檔案、編輯（尚未實作）
    m_actions->addPlaceholder(ActionId::FileNew, QStringLiteral("新增"), QStyle::SP_FileIcon);
    m_actions->addPlaceholder(ActionId::FileOpen, QStringLiteral("開啟"), QStyle::SP_DialogOpenButton);
    m_actions->addPlaceholder(ActionId::FileSave, QStringLiteral("儲存"), QStyle::SP_DialogSaveButton);
    m_actions->addPlaceholder(ActionId::EditUndo, QStringLiteral("復原"), QStyle::SP_ArrowBack);
    m_actions->addPlaceholder(ActionId::EditRedo, QStringLiteral("重做"), QStyle::SP_ArrowForward);

    // 檢視：相機
    m_actions->add(ActionId::ViewReset, QStringLiteral("重設視角"), QStyle::SP_BrowserReload,
                   [this] { m_mapView->resetCamera(); });
    m_actions->add(ActionId::ViewTop, QStringLiteral("上視圖"), QStyle::SP_ArrowDown,
                   [this] { m_mapView->setViewPreset(MapView::ViewPreset::Top); });
    m_actions->add(ActionId::ViewFront, QStringLiteral("前視圖"), QStyle::SP_ArrowUp,
                   [this] { m_mapView->setViewPreset(MapView::ViewPreset::Front); });
    m_actions->add(ActionId::ViewSide, QStringLiteral("側視圖"), QStyle::SP_ArrowLeft,
                   [this] { m_mapView->setViewPreset(MapView::ViewPreset::Side); });

    // 檢視：面板開關（QAction 由 Qt ADS 提供，文字為面板標題）
    m_actions->addExisting(ActionId::PanelObjectTree, m_treeDock->toggleViewAction(), QStyle::SP_FileDialogDetailedView);
    m_actions->addExisting(ActionId::PanelProperty, m_propertyDock->toggleViewAction(), QStyle::SP_FileDialogInfoView);

    // 資料、網格化（尚未實作）
    m_actions->addPlaceholder(ActionId::DataImportPoints, QStringLiteral("匯入點資料"), QStyle::SP_FileDialogDetailedView);
    m_actions->addPlaceholder(ActionId::DataImportIfc, QStringLiteral("匯入 IFC"), QStyle::SP_DirOpenIcon);
    m_actions->addPlaceholder(ActionId::GridCreate, QStringLiteral("建立網格"), QStyle::SP_FileDialogContentsView);
    m_actions->addPlaceholder(ActionId::GridSettings, QStringLiteral("網格設定"), QStyle::SP_FileDialogInfoView);

    // 地圖：圖層開關
    const auto layerToggle = [this](const QString& layerId) {
        return [this, layerId](bool on) { m_mapView->setLayerVisible(layerId, on); };
    };
    m_actions->addToggle(ActionId::LayerSurface, QStringLiteral("色彩填色"), QStyle::SP_DesktopIcon, true,
                         layerToggle(kSurfaceLayerId));
    m_actions->addToggle(ActionId::LayerContour, QStringLiteral("等值線"), QStyle::SP_FileDialogListView, true,
                         layerToggle(kContourLayerId));
    m_actions->addToggle(ActionId::LayerScalarBar, QStringLiteral("色階圖例"), QStyle::SP_FileDialogDetailedView, true,
                         layerToggle(kScalarBarLayerId));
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
