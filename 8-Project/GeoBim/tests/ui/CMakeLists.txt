# ui 面板的測試：直接編入面板原始碼，只依賴 core 與 Qt Widgets（不連結 VTK、SARibbon、Qt ADS），
# 用 offscreen 平台執行，不會開出視窗
set(GEOBIM_UI_DIR "${PROJECT_SOURCE_DIR}/src/ui")

geobim_add_test(tst_objecttree geobim_core Qt6::Widgets)
target_sources(tst_objecttree PRIVATE
    "${GEOBIM_UI_DIR}/ObjectTreePanel.h"
    "${GEOBIM_UI_DIR}/ObjectTreePanel.cpp"
    "${GEOBIM_UI_DIR}/PropertyPanel.h"
    "${GEOBIM_UI_DIR}/PropertyPanel.cpp"
)
# 輸出目錄的 platforms/ 是 windeployqt 為 GeoBim 部署的，只有 qwindows；offscreen 外掛要從 Qt 安裝目錄載入
set_property(TEST tst_objecttree APPEND PROPERTY ENVIRONMENT
    "QT_QPA_PLATFORM=offscreen"
    "QT_PLUGIN_PATH=$<TARGET_FILE_DIR:Qt6::Core>/../plugins"
)
set_property(TEST tst_objecttree PROPERTY TIMEOUT 60)
