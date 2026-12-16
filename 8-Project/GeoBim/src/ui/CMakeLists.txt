# geobim_ui：Qt Widgets 面板（物件樹、屬性表；之後加入 RibbonBuilder 等）。依賴 view、SARibbon、Qt ADS
add_library(geobim_ui STATIC
    ObjectTreePanel.h
    ObjectTreePanel.cpp
    PropertyPanel.h
    PropertyPanel.cpp
)

target_link_libraries(geobim_ui PUBLIC
    geobim_view
    Qt6::Widgets
    SARibbonBar::SARibbonBar
    ads::qtadvanceddocking-qt6
)
