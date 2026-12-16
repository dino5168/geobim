# geobim_ui：Qt Widgets 面板、命令管理與 Ribbon 排版。依賴 view、SARibbon、Qt ADS
add_library(geobim_ui STATIC
    ActionIds.h
    ActionManager.h
    ActionManager.cpp
    RibbonBuilder.h
    RibbonBuilder.cpp
    ObjectTreePanel.h
    ObjectTreePanel.cpp
    PropertyPanel.h
    PropertyPanel.cpp
    ScriptOutputPanel.h
    ScriptOutputPanel.cpp
)

target_link_libraries(geobim_ui PUBLIC
    geobim_view
    Qt6::Widgets
    SARibbonBar::SARibbonBar
    ads::qtadvanceddocking-qt6
)
