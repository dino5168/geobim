# geobim_core：資料模型與共用邏輯。只依賴 Qt Core（不依賴 Qt Widgets 與 VTK）
add_library(geobim_core STATIC
    AppInfo.h
    AppInfo.cpp
    Property.h
    Property.cpp
    Grid.h
    Grid.cpp
    Dataset.h
    Dataset.cpp
    Layer.h
    Layer.cpp
    Project.h
    Project.cpp
    SampleProject.h
    SampleProject.cpp
)

# 各層一律用「層名/檔名」引用標頭，例如 #include "core/AppInfo.h"
target_include_directories(geobim_core PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(geobim_core PRIVATE GEOBIM_VERSION="${PROJECT_VERSION}")
target_link_libraries(geobim_core PUBLIC Qt6::Core)
