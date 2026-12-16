# geobim_view：VTK 地圖視圖與圖層。依賴 core、Qt Widgets/OpenGL、VTK
add_library(geobim_view STATIC
    MapStyle.h
    MapLayer.h
    SurfaceLayer.h
    SurfaceLayer.cpp
    ContourLayer.h
    ContourLayer.cpp
    ScalarBarLayer.h
    ScalarBarLayer.cpp
    GridGeometry.h
    GridGeometry.cpp
    MapView.h
    MapView.cpp
)

target_link_libraries(geobim_view PUBLIC
    geobim_core
    Qt6::Widgets
    Qt6::OpenGLWidgets
    ${VTK_LIBRARIES}
)

# VTK 的渲染、互動等模組需要在執行時註冊，否則畫面會是空的
vtk_module_autoinit(TARGETS geobim_view MODULES ${VTK_LIBRARIES})
