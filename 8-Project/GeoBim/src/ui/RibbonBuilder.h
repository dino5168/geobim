#pragma once

class ActionManager;
class SARibbonBar;

// 只負責 Ribbon 與快速存取工具列的排版：分頁、面板、按鈕大小與順序。
// 按鈕本身（文字、圖示、處理函式）都由 ActionManager 提供。
class RibbonBuilder
{
public:
    RibbonBuilder(SARibbonBar* ribbon, const ActionManager& actions);

    void build();

private:
    void buildHomePage();
    void buildDataPage();
    void buildGriddingPage();
    void buildMapPage();
    void buildToolsPage();
    void buildQuickAccessBar();

    SARibbonBar* m_ribbon;
    const ActionManager& m_actions;
};
