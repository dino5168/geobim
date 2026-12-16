#include "ui/RibbonBuilder.h"

#include "ui/ActionIds.h"
#include "ui/ActionManager.h"

#include "SARibbonBar.h"
#include "SARibbonCategory.h"
#include "SARibbonPanel.h"
#include "SARibbonQuickAccessBar.h"

RibbonBuilder::RibbonBuilder(SARibbonBar* ribbon, const ActionManager& actions)
    : m_ribbon(ribbon)
    , m_actions(actions)
{
}

void RibbonBuilder::build()
{
    buildHomePage();
    buildDataPage();
    buildGriddingPage();
    buildMapPage();
    buildToolsPage();
    buildQuickAccessBar();
}

void RibbonBuilder::buildHomePage()
{
    SARibbonCategory* page = m_ribbon->addCategoryPage(QStringLiteral("首頁"));

    SARibbonPanel* file = page->addPanel(QStringLiteral("檔案"));
    file->addLargeAction(m_actions.action(ActionId::FileNew));
    file->addLargeAction(m_actions.action(ActionId::FileOpen));
    file->addLargeAction(m_actions.action(ActionId::FileSave));

    SARibbonPanel* view = page->addPanel(QStringLiteral("檢視"));
    view->addLargeAction(m_actions.action(ActionId::ViewReset));
    view->addSmallAction(m_actions.action(ActionId::ViewTop));
    view->addSmallAction(m_actions.action(ActionId::ViewFront));
    view->addSmallAction(m_actions.action(ActionId::ViewSide));
    // 關閉的面板可以從這裡重新開啟
    view->addMediumAction(m_actions.action(ActionId::PanelObjectTree));
    view->addMediumAction(m_actions.action(ActionId::PanelProperty));
}

void RibbonBuilder::buildDataPage()
{
    SARibbonCategory* page = m_ribbon->addCategoryPage(QStringLiteral("資料"));

    SARibbonPanel* importPanel = page->addPanel(QStringLiteral("匯入"));
    importPanel->addLargeAction(m_actions.action(ActionId::DataImportPoints));
    importPanel->addLargeAction(m_actions.action(ActionId::DataImportIfc));
}

void RibbonBuilder::buildGriddingPage()
{
    SARibbonCategory* page = m_ribbon->addCategoryPage(QStringLiteral("網格化"));

    SARibbonPanel* grid = page->addPanel(QStringLiteral("網格化"));
    grid->addLargeAction(m_actions.action(ActionId::GridCreate));
    grid->addLargeAction(m_actions.action(ActionId::GridSettings));
}

void RibbonBuilder::buildMapPage()
{
    SARibbonCategory* page = m_ribbon->addCategoryPage(QStringLiteral("地圖"));

    SARibbonPanel* layers = page->addPanel(QStringLiteral("圖層"));
    layers->addLargeAction(m_actions.action(ActionId::LayerSurface));
    layers->addLargeAction(m_actions.action(ActionId::LayerContour));
    layers->addLargeAction(m_actions.action(ActionId::LayerScalarBar));
}

void RibbonBuilder::buildToolsPage()
{
    SARibbonCategory* page = m_ribbon->addCategoryPage(QStringLiteral("工具"));

    SARibbonPanel* script = page->addPanel(QStringLiteral("腳本"));
    script->addLargeAction(m_actions.action(ActionId::ScriptRun));
    script->addMediumAction(m_actions.action(ActionId::PanelScriptOutput));

    SARibbonPanel* mcp = page->addPanel(QStringLiteral("AI 連線"));
    mcp->addLargeAction(m_actions.action(ActionId::McpServer));
}

void RibbonBuilder::buildQuickAccessBar()
{
    // 標題列左側
    SARibbonQuickAccessBar* bar = m_ribbon->quickAccessBar();
    bar->addAction(m_actions.action(ActionId::FileSave));
    bar->addAction(m_actions.action(ActionId::EditUndo));
    bar->addAction(m_actions.action(ActionId::EditRedo));
}
