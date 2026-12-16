#include "MainWindow.h"

#include "ScriptBindings.h"
#include "core/AppInfo.h"
#include "core/Project.h"
#include "core/SampleProject.h"
#include "mcp/McpServer.h"
#include "mcp/McpTools.h"
#include "script/LuaEngine.h"
#include "ui/ActionIds.h"
#include "ui/ActionManager.h"
#include "ui/ObjectTreePanel.h"
#include "ui/PropertyPanel.h"
#include "ui/RibbonBuilder.h"
#include "ui/ScriptOutputPanel.h"
#include "view/ContourLayer.h"
#include "view/GridGeometry.h"
#include "view/MapView.h"
#include "view/ScalarBarLayer.h"
#include "view/SurfaceLayer.h"

#include <QAction>
#include <QApplication>
#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHash>
#include <QLabel>
#include <QPixmap>
#include <QSignalBlocker>
#include <QStatusBar>

#include <DockAreaWidget.h>
#include <DockManager.h>
#include <DockWidget.h>

MainWindow::MainWindow(QWidget* parent)
    : SARibbonMainWindow(parent)
{
    setWindowTitle(AppInfo::name());

    // 尚未有開啟 / 匯入功能前，使用範例專案
    m_project = geobim::SampleProject::create();

    setupDocks();
    setupActions();
    RibbonBuilder(ribbonBar(), *m_actions).build();
    setupStatusBar();
    setupScripting();
}

MainWindow::~MainWindow() = default;

// ---- 地圖圖層 -------------------------------------------------------------

void MainWindow::setupMapLayers()
{
    // 每個網格只轉換一次 VTK 資料，多個圖層共用（同一網格的曲面、等值線、圖例用同一個色階）
    struct GridVtk
    {
        vtkSmartPointer<vtkPolyData> surface;
        vtkSmartPointer<vtkLookupTable> lut;
        geobim::Range z;
    };
    QHash<QString, GridVtk> cache;
    const auto vtkOf = [&](const geobim::Grid& grid) -> const GridVtk& {
        auto it = cache.find(grid.name());
        if (it == cache.end()) {
            const geobim::Range z = grid.zRange();
            it = cache.insert(grid.name(), { GridGeometry::toPolyData(grid), GridGeometry::elevationLut(z.min, z.max), z });
        }
        return *it;
    };

    // 依專案的圖層描述建立 VTK 圖層（依專案中的順序繪製）
    for (int i = 0; i < m_project->layerCount(); ++i) {
        const geobim::Layer& layer = m_project->layer(i);
        const geobim::Grid* grid   = m_project->findGrid(layer.gridName());
        if (!grid) {
            qWarning("圖層 %s 的網格 %s 不存在", qUtf8Printable(layer.id()), qUtf8Printable(layer.gridName()));
            continue;
        }
        const GridVtk& data = vtkOf(*grid);

        std::unique_ptr<MapLayer> mapLayer;
        switch (layer.kind()) {
        case geobim::LayerKind::Surface:
            mapLayer = std::make_unique<SurfaceLayer>(layer.id(), data.surface, data.lut, data.z.min, data.z.max);
            break;
        case geobim::LayerKind::Contour:
            mapLayer = std::make_unique<ContourLayer>(layer.id(), data.surface, data.z.min, data.z.max,
                                                      layer.contourIntervals());
            break;
        case geobim::LayerKind::ScalarBar:
            mapLayer = std::make_unique<ScalarBarLayer>(layer.id(), data.lut, "Z");
            break;
        }
        mapLayer->setVisible(layer.isVisible());
        m_mapView->addLayer(std::move(mapLayer));
    }

    // 專案的圖層顯示改變時（來自 Ribbon 開關或之後的其他來源），同步到地圖
    connect(m_project.get(), &geobim::Project::layerVisibilityChanged, m_mapView, &MapView::setLayerVisible);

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
    m_objectTree    = new ObjectTreePanel(*m_project);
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

    // 地圖下方：腳本輸出（一開始關閉，執行腳本時自動開啟）。要在設定左右寬度之後加入，
    // 否則 centralArea 會先被放進上下分割，setSplitterSizes 會套到錯的分割器
    m_scriptOutput = new ScriptOutputPanel;
    m_scriptDock   = new ads::CDockWidget(m_dockManager, QStringLiteral("腳本輸出"));
    m_scriptDock->setWidget(m_scriptOutput);
    ads::CDockAreaWidget* scriptArea = m_dockManager->addDockWidget(ads::BottomDockWidgetArea, m_scriptDock, centralArea);
    m_dockManager->setSplitterSizes(scriptArea, { 600, 220 });
    m_scriptDock->toggleView(false);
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

    // 地圖：圖層開關。開關改的是專案的圖層狀態，地圖與屬性表透過 layerVisibilityChanged 同步
    const auto addLayerToggle = [this](const char* actionId, const QString& layerId, QStyle::StandardPixmap icon) {
        const geobim::Layer* layer = m_project->findLayer(layerId);
        Q_ASSERT(layer);
        QAction* action = m_actions->addToggle(actionId, layer->name(), icon, layer->isVisible(),
                                               [this, layerId](bool on) { m_project->setLayerVisible(layerId, on); });
        // 圖層狀態從其他地方改變時，開關也要跟著（setChecked 狀態相同時不會再觸發）
        connect(m_project.get(), &geobim::Project::layerVisibilityChanged, action,
                [action, layerId](const QString& id, bool visible) {
                    if (id == layerId) {
                        action->setChecked(visible);
                    }
                });
    };
    addLayerToggle(ActionId::LayerSurface, geobim::SampleProject::kSurfaceLayerId, QStyle::SP_DesktopIcon);
    addLayerToggle(ActionId::LayerContour, geobim::SampleProject::kContourLayerId, QStyle::SP_FileDialogListView);
    addLayerToggle(ActionId::LayerScalarBar, geobim::SampleProject::kScalarBarLayerId, QStyle::SP_FileDialogDetailedView);

    // 工具：腳本
    m_actions->add(ActionId::ScriptRun, QStringLiteral("執行腳本"), QStyle::SP_MediaPlay, [this] { chooseAndRunScript(); });
    m_actions->addExisting(ActionId::PanelScriptOutput, m_scriptDock->toggleViewAction(), QStyle::SP_FileDialogInfoView);

    // 工具：MCP 伺服器（讓 Claude Code 等 AI 工具透過 Lua 操作 GeoBim）
    m_actions->addToggle(ActionId::McpServer, QStringLiteral("MCP 伺服器"), QStyle::SP_DriveNetIcon, false,
                         [this](bool on) { onMcpToggled(on); });
}

// ---- 腳本 ----------------------------------------------------------------

void MainWindow::setupScripting()
{
    ScriptContext context;
    context.project       = m_project.get();
    context.actions       = m_actions;
    context.mapView       = m_mapView;
    context.objectTree    = m_objectTree;
    context.propertyPanel = m_propertyPanel;
    context.statusBar     = statusBar();
    context.coordLabel    = m_coordLabel;
    context.panels        = {
        { QString::fromLatin1(ActionId::PanelObjectTree), m_treeDock },
        { QString::fromLatin1(ActionId::PanelProperty), m_propertyDock },
        { QString::fromLatin1(ActionId::PanelScriptOutput), m_scriptDock },
    };

    // 使用者自己的腳本：不套用沙箱（可以讀寫檔案），執行時間上限放寬到 30 秒
    m_scriptEngine = std::make_unique<geobim::script::LuaEngine>(geobim::script::LuaEngine::Mode::Trusted);
    m_scriptEngine->setTimeout(30000);
    ScriptBindings::install(*m_scriptEngine, context);

    m_lastScriptDir = QCoreApplication::applicationDirPath();

    // MCP：AI 送來的腳本在另一個沙箱環境執行（不能讀寫檔案），和使用者腳本的變數互不影響
    m_mcpEngine = std::make_unique<geobim::script::LuaEngine>(geobim::script::LuaEngine::Mode::Sandboxed);
    ScriptBindings::install(*m_mcpEngine, context);

    m_mcp = std::make_unique<geobim::mcp::McpServer>(QStringLiteral("geobim"), AppInfo::version());
    m_mcp->setInstructions(QStringLiteral(
        "GeoBim 是地質 / BIM 資料的 3D 檢視與網格化程式。用 run_lua 執行 Lua 腳本操作程式"
        "（geobim.help() 回傳完整 API），用 screenshot 取得畫面確認結果。"));
    m_mcp->addTool(geobim::mcp::makeRunLuaTool(*m_mcpEngine, ScriptBindings::apiReference()));

    geobim::mcp::McpTool screenshot;
    screenshot.name        = QStringLiteral("screenshot");
    screenshot.description = QStringLiteral(
        "擷取 GeoBim 的畫面，回傳 PNG。從程式內部擷取（QWidget::grab），不會拍到其他視窗，視窗被遮住也可以。"
        "target = \"window\"（預設，整個主視窗）或 \"map\"（只有 3D 地圖視圖）。");
    screenshot.params  = { { QStringLiteral("target"), QStringLiteral("\"window\" 或 \"map\"，預設 \"window\""), false } };
    screenshot.handler = [this](const QVariantMap& arguments) {
        const QString target = arguments.value(QStringLiteral("target"), QStringLiteral("window")).toString();
        QWidget* widget      = nullptr;
        if (target == QLatin1String("window")) {
            widget = this;
        } else if (target == QLatin1String("map")) {
            widget = m_mapView;
        } else {
            return geobim::mcp::McpToolResult{
                { geobim::mcp::McpContent::fromText(QStringLiteral("未知的 target「%1」，可用 window 或 map").arg(target)) },
                true };
        }
        const QPixmap pixmap = widget->grab();
        QByteArray png;
        QBuffer buffer(&png);
        buffer.open(QIODevice::WriteOnly);
        pixmap.save(&buffer, "PNG");
        return geobim::mcp::McpToolResult{
            { geobim::mcp::McpContent::fromImage(png, QStringLiteral("image/png")),
              geobim::mcp::McpContent::fromText(QStringLiteral("%1 × %2 像素").arg(pixmap.width()).arg(pixmap.height())) } };
    };
    m_mcp->addTool(screenshot);

    // 狀態列右側顯示 MCP 位址（只在開啟時）
    m_mcpLabel = new QLabel;
    m_mcpLabel->setVisible(false);
    statusBar()->insertPermanentWidget(0, m_mcpLabel);
    connect(m_mcp.get(), &geobim::mcp::McpServer::runningChanged, this, [this](bool running) {
        m_mcpLabel->setText(QStringLiteral("MCP：127.0.0.1:%1").arg(m_mcp->port()));
        m_mcpLabel->setToolTip(m_mcp->url());
        m_mcpLabel->setVisible(running);
    });
}

void MainWindow::setMcpPort(quint16 port)
{
    m_mcpPort = port;
}

bool MainWindow::setMcpEnabled(bool enabled)
{
    m_actions->action(ActionId::McpServer)->setChecked(enabled);   // 透過開關，Ribbon 狀態才會一致
    return m_mcp->isRunning() == enabled;
}

void MainWindow::onMcpToggled(bool on)
{
    if (!on) {
        // 只停止接受請求，不刪除伺服器：關閉的命令可能正是透過 MCP 送來的
        m_mcp->stop();
        statusBar()->showMessage(QStringLiteral("MCP 伺服器已關閉"), 3000);
        return;
    }
    if (!m_mcp->start(m_mcpPort)) {
        statusBar()->showMessage(
            QStringLiteral("MCP 伺服器無法啟動（127.0.0.1:%1）：%2").arg(m_mcpPort).arg(m_mcp->errorString()), 10000);
        QAction* action = m_actions->action(ActionId::McpServer);
        const QSignalBlocker blocker(action);
        action->setChecked(false);
        return;
    }
    statusBar()->showMessage(QStringLiteral("MCP 伺服器已開啟：%1").arg(m_mcp->url()), 5000);
}

void MainWindow::chooseAndRunScript()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("執行腳本"), m_lastScriptDir,
                                                      QStringLiteral("Lua 腳本 (*.lua);;所有檔案 (*)"));
    if (path.isEmpty()) {
        return;
    }
    m_lastScriptDir = QFileInfo(path).absolutePath();
    runScriptFile(path);
}

void MainWindow::runScriptFile(const QString& path)
{
    const QString name = QFileInfo(path).fileName();
    m_scriptDock->toggleView(true);

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        m_scriptOutput->appendRun(name, {}, {}, QStringLiteral("無法開啟檔案：%1").arg(QDir::toNativeSeparators(path)));
        statusBar()->showMessage(QStringLiteral("無法開啟腳本「%1」").arg(name), 5000);
        return;
    }
    QString code = QString::fromUtf8(file.readAll());
    if (code.startsWith(QChar(0xFEFF))) {
        code.remove(0, 1);   // UTF-8 BOM
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);
    const auto result = m_scriptEngine->run(code, name);
    QApplication::restoreOverrideCursor();

    m_scriptOutput->appendRun(name, result.output, result.values, result.error);
    statusBar()->showMessage(result.ok ? QStringLiteral("腳本「%1」執行完成").arg(name)
                                       : QStringLiteral("腳本「%1」執行失敗").arg(name),
                             5000);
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
